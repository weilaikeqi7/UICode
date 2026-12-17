/*
 * 【传输层｜Linux SysV 实现】非 Windows（Linux / Hi3519 ARM）编译，双消息队列模型：
 *   send 队列：UI 线程业务请求 -> 组帧 -> msgsnd -> 固件；
 *   recv 队列：固件通知/响应 -> rx 线程 msgrcv -> 事件队列 -> UI 线程派发。
 * 队列由固件侧创建（key 由启动参数传入），UI 只 msgget 附着，不 IPC_CREAT。
 * 线程分工：open/unregister 在主线程（启动/退出流程），sysv_tx_send 在
 * UI 线程（业务发送路径），receiver_thread 是独立 rx 线程。
 */
#include "ui/ipc/transport/transport.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/transport/event_queue.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>

/* 把原始字节流格式化为十六进制预览，超出 max_bytes 时附带 "..." 提示。 */
static void format_hex_preview(const ROE_U8 * bytes, ROE_SIZE len,
                               ROE_SIZE max_bytes, char * out, size_t out_size)
{
    if(out == NULL || out_size == 0U) return;
    out[0] = '\0';
    if(bytes == NULL || len == 0U) return;

    ROE_SIZE limit = len < max_bytes ? len : max_bytes;
    size_t pos = 0U;
    for(ROE_SIZE i = 0; i < limit; i++) {
        int written = snprintf(out + pos, out_size - pos,
                               i == 0U ? "%02x" : " %02x",
                               (unsigned)bytes[i]);
        if(written < 0 || (size_t)written >= out_size - pos) {
            pos = out_size - 1U;
            break;
        }
        pos += (size_t)written;
    }
    if(len > limit && pos + 4U < out_size) {
        (void)snprintf(out + pos, out_size - pos, " ...");
    }
}

/* tx 实现（UI 线程同步调用）：UiIpcMessageBuffer 布局即 SysV msgbuf
 * （首成员 msgType 为 mtype），message_bytes 只算 mtext。
 * IPC_NOWAIT：send 队列满时立即失败记日志，绝不阻塞 UI 线程——
 * 宁可丢一条请求（业务可重发），也不能冻结界面。 */
static ROE_S32 sysv_tx_send(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes, void * ctx)
{
    const ui_runtime_ctx_t * runtime = (const ui_runtime_ctx_t *)ctx;
    if(runtime == NULL || runtime->send_msg_queue_id < 0 || msg == NULL) {
        UI_LOG_ERROR("[IPC][SEND] invalid SysV runtime or send queue");
        return ROE_FAILURE;
    }

    if(msgsnd(runtime->send_msg_queue_id, msg, (size_t)message_bytes, IPC_NOWAIT) != 0) {
        UI_LOG_ERROR("[IPC][SEND] msgsnd failed type:%ld bytes:%u errno:%d",
                     msg->msgType, (unsigned)message_bytes, errno);
        return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

/*
 * 打开 SysV 通道（主线程，启动流程，先于任何线程创建）。
 * msgget 权限 0666 且不带 IPC_CREAT：队列必须由固件先建好，
 * 打开失败即视为固件未就绪，整个启动流程失败退出。
 * 成功后绑定 tx 并立即发 register(1)——固件只对已注册 UI 推送通知；
 * 注册帧发送失败只记日志不致命（固件可能稍后才处理）。
 * ipc_ready 原子标志供其他线程/产品钩子查询通道状态。
 */
ROE_S32 ui_ipc_sysv_open(ui_runtime_ctx_t * runtime, int send_key, int recv_key)
{
    if(runtime == NULL) return ROE_FAILURE;

    atomic_store(&runtime->ipc_ready, 0);
    runtime->send_msg_queue_id = msgget((key_t)send_key, 0666);
    if(runtime->send_msg_queue_id < 0) {
        UI_LOG_ERROR("[IPC][INIT] open send queue failed key:%d errno:%d", send_key, errno);
        return ROE_FAILURE;
    }

    runtime->recv_msg_queue_id = msgget((key_t)recv_key, 0666);
    if(runtime->recv_msg_queue_id < 0) {
        UI_LOG_ERROR("[IPC][INIT] open recv queue failed key:%d errno:%d", recv_key, errno);
        runtime->send_msg_queue_id = -1;
        return ROE_FAILURE;
    }

    ui_ipc_transport_set_tx(sysv_tx_send, runtime);

    const UiRequestRegister reg_req = {.reg = 1U};
    if(ui_ipc_send_register(&reg_req) != ROE_SUCCESS) {
        UI_LOG_ERROR("[IPC][INIT] register(1) request failed");
    }

    atomic_store(&runtime->ipc_ready, 1);
    UI_LOG_USER("[IPC][INIT] SysV ready sendKey:%d(q:%d) recvKey:%d(q:%d)",
                send_key, runtime->send_msg_queue_id,
                recv_key, runtime->recv_msg_queue_id);
    return ROE_SUCCESS;
}

/* 退出注销（主线程，退出流程）：发 register(0) 让固件停止推送。
 * 不 msgctl 删除队列：SysV 队列是内核持久对象，生命周期归固件所有，
 * UI 重启后还要附着同一对队列。 */
void ui_ipc_sysv_unregister(ui_runtime_ctx_t * runtime)
{
    if(runtime == NULL || runtime->send_msg_queue_id < 0) return;
    const UiRequestRegister unreg_req = {.reg = 0U};
    if(ui_ipc_send_register(&unreg_req) != ROE_SUCCESS) {
        UI_LOG_ERROR("[IPC][EXIT] unregister(0) request failed");
    }
    atomic_store(&runtime->ipc_ready, 0);
}

/*
 * rx 线程主循环（pthread 入口，唯一生产者）。
 *
 * msgrcv 参数详解：
 *   msgsz  = sizeof(msgData)：mtext 上限 640B；
 *   msgtyp = -MSG_4_REQ_RES_BUTT：负值语义为"接收 mtype ≤ |msgtyp| 的
 *            最小 mtype 消息"，即放行全部协议消息（0x02 通知与 0x03 响应
 *            都小于 BUTT）；注意：队列堆积时会优先出队较小 mtype
 *            （0x02 通知优先于 0x03 响应），非严格 FIFO；
 *   MSG_NOERROR：超长帧截断收取而非报错（截断帧随后被长度校验丢弃）；
 *   IPC_NOWAIT：非阻塞。WHY 不用阻塞 msgrcv：阻塞中的 msgrcv 无法被
 *            runtime->quit 标志打断（只能靠信号或删队列唤醒），会拖死
 *            退出流程；非阻塞 + ENOMSG 时 usleep(10ms) 轮询，保证退出
 *            标志最迟 ~10ms 内被观察到，代价是空转时每秒 100 次轻量系统调用。
 *
 * 退出路径：quit 置位（信号线程）-> 循环条件不满足自然退出；
 *           msgrcv 硬错误 -> 主动置 quit + event_queue_stop 联动唤醒 UI 线程；
 *           push 失败（队列已 stop）-> 直接 break。
 * message 为栈缓冲区，事件按值拷贝入队后即可复用。
 */
/* 高频周期/连续上报通知：避免串口/控制台刷屏及 fflush(stdout) 锁竞争 */
static int is_high_freq_notify(ROE_SL msg_type)
{
    switch(msg_type) {
    case MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO:
    case MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO:
    case MSG_4_NOTIFY_COMPASS_DATA:
    case MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE:
    case MSG_4_NOTIFY_GNSS_DATA:
    case MSG_4_NOTIFY_RANGE_DATA:
    case MSG_4_NOTIFY_RANGE_COUNT_DOWN:
    case MSG_4_NOTIFY_RECORD_STATUS:
    case MSG_4_NOTIFY_PANTILT_HORIZONTAL_ANGLE:
    case MSG_4_NOTIFY_PANTILT_VERTICAL_ANGLE:
    case MSG_4_NOTIFY_RETICLE_INFO_UPDATING:
        return 1;
    default:
        return 0;
    }
}

void * ui_ipc_sysv_receiver_thread(void * arg)
{
    ui_runtime_ctx_t * runtime = (ui_runtime_ctx_t *)arg;
    if(runtime == NULL) return NULL;

    UiIpcMessageBuffer message;
    while(!atomic_load(&runtime->quit)) {
        ssize_t received = msgrcv(runtime->recv_msg_queue_id,
                                  &message,
                                  sizeof(message.msgData),
                                  -MSG_4_REQ_RES_BUTT,
                                  MSG_NOERROR | IPC_NOWAIT);
        if(received < 0) {
            if(errno == ENOMSG) {
                usleep(10000); /* 队列空：小睡 10ms 再轮询，兼顾退出响应与 CPU 占用 */
                continue;
            }
            if(errno == EINTR) continue; /* 被信号打断：立即重试，不算错误 */

            /* 其余 errno（队列被删/EIDRM 等）视为通道损坏：联动全局退出 */
            UI_LOG_ERROR("[IPC][RECV] msgrcv failed queue:%d errno:%d",
                         runtime->recv_msg_queue_id, errno);
            atomic_store(&runtime->quit, 1);
            ui_ipc_event_queue_stop();
            break;
        }

        /* 粗过滤：mtext 至少含 4B dataLength、至多 sizeof(UiIpcRawData)；
         * 细粒度校验（版本/类型/逐消息长度）留给 UI 线程的 validator。 */
        if((ROE_SIZE)received < sizeof(ROE_S32) || (ROE_SIZE)received > sizeof(UiIpcRawData)) {
            char hex_buf[128];
            format_hex_preview(message.msgData, (ROE_SIZE)received, 32U, hex_buf, sizeof(hex_buf));
            UI_LOG_WARN("[IPC][DROP] raw frame out of bounds type:0x%lx(%ld) bytes:%ld raw:[%s]",
                        (unsigned long)message.msgType, (long)message.msgType, (long)received,
                        hex_buf);
            continue;
        }

        ui_ipc_event_t event;
        event.msg_type = message.msgType;
        event.received_bytes = (ROE_SIZE)received;
        memcpy(&event.raw_data, message.msgData, (ROE_SIZE)received);

        if(!is_high_freq_notify(event.msg_type)) {
            ROE_SIZE data_bytes = event.received_bytes - sizeof(ROE_S32);
            if(event.msg_type == MSG_4_REQ_RES_GET_WIFI_INFO) {
                if(data_bytes >= sizeof(UiIpcMessageHeader)) {
                    const UiIpcMessageHeader * hdr = (const UiIpcMessageHeader *)event.raw_data.data;
                    UI_LOG_INFO("[IPC][RX_RAW] type:0x%lx bytes:%u dataLen:%d ver:%u concrete:0x%02x data:[redacted]",
                                (unsigned long)event.msg_type,
                                (unsigned)event.received_bytes,
                                event.raw_data.dataLength,
                                (unsigned)hdr->version,
                                (unsigned)hdr->concreteMsgType);
                } else {
                    UI_LOG_INFO("[IPC][RX_RAW] type:0x%lx bytes:%u dataLen:%d short_data:[redacted]",
                                (unsigned long)event.msg_type,
                                (unsigned)event.received_bytes,
                                event.raw_data.dataLength);
                }
            } else {
                char hex_buf[220];
                format_hex_preview(event.raw_data.data, data_bytes, 64U, hex_buf, sizeof(hex_buf));
                if(data_bytes >= sizeof(UiIpcMessageHeader)) {
                    const UiIpcMessageHeader * hdr = (const UiIpcMessageHeader *)event.raw_data.data;
                    UI_LOG_INFO("[IPC][RX_RAW] type:0x%lx bytes:%u dataLen:%d ver:%u concrete:0x%02x data:[%s]",
                                (unsigned long)event.msg_type,
                                (unsigned)event.received_bytes,
                                event.raw_data.dataLength,
                                (unsigned)hdr->version,
                                (unsigned)hdr->concreteMsgType,
                                hex_buf);
                } else {
                    UI_LOG_INFO("[IPC][RX_RAW] type:0x%lx bytes:%u dataLen:%d short_data:[%s]",
                                (unsigned long)event.msg_type,
                                (unsigned)event.received_bytes,
                                event.raw_data.dataLength,
                                hex_buf);
                }
            }
        }

        /* push 失败只可能是队列已 stop（满会阻塞而非失败）：随全局退出 */
        if(ui_ipc_event_queue_push(&event) != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][RECV] event queue stopped while pushing type:0x%lx",
                        (unsigned long)event.msg_type);
            break;
        }
    }
    return NULL;
}

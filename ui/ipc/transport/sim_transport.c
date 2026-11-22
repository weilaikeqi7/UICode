/*
 * 【传输层｜模拟器实现 + tx 注册中心】平台无关（Win/Linux 宿主均编译）：
 *   出站：ui_ipc_transport_send 的函数指针注册/转发在本文件；模拟器把
 *         sim_tx_handler 注册为 tx，帧不真正发出，而是同步交给观察者
 *         （回归测试断言出站字节 / 日志）。
 *   入站：无固件，由测试/模拟器代码调用 push_raw / push_frame 扮演
 *         "固件推送"，注入同一个事件队列，复用真机的校验+派发全链路，
 *         保证模拟行为与真机二进制一致。
 * 线程约定：tx/observer 注册在启动阶段单线程完成，之后只读，故不加锁；
 * push_* 可从任意线程调用（事件队列自带锁）。
 */
#include "ui/ipc/transport/transport.h"
#include "ui/base/log.h"
#include "ui/ipc/codec/decoder.h"
#include "ui/ipc/transport/event_queue.h"

#include <string.h>

/* 当前 tx 实现与上下文（启动期写入，运行期只读；见文件头线程约定）。 */
static ui_ipc_tx_fn_t s_tx_fn;
static void * s_tx_ctx;

/* 模拟器出站观察者（可为 NULL，表示只吞帧不观测）。 */
static ui_ipc_sim_tx_observer_t s_sim_observer;
static void * s_sim_observer_ctx;

void ui_ipc_transport_set_tx(ui_ipc_tx_fn_t fn, void * ctx)
{
    s_tx_fn = fn;
    s_tx_ctx = ctx;
}

/* 全 SDK 唯一出站口：真机/模拟器/单测共用，未配置 tx 时安全失败。 */
ROE_S32 ui_ipc_transport_send(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes)
{
    if(msg == NULL || s_tx_fn == NULL) {
        UI_LOG_WARN("[IPC][SEND] transport not configured type:%ld", msg ? msg->msgType : 0L);
        return ROE_FAILURE;
    }
    return s_tx_fn(msg, message_bytes, s_tx_ctx);
}

/* 模拟 tx：在发送线程（UI 线程）同步回调观察者，观察者不得阻塞/长耗时。 */
static ROE_S32 sim_tx_handler(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes, void * ctx)
{
    (void)ctx;
    if(s_sim_observer != NULL) {
        s_sim_observer(msg, message_bytes, s_sim_observer_ctx);
    }
    return ROE_SUCCESS;
}

void ui_ipc_sim_transport_init(void)
{
    ui_ipc_transport_set_tx(sim_tx_handler, NULL);
}

void ui_ipc_sim_set_tx_observer(ui_ipc_sim_tx_observer_t observer, void * ctx)
{
    s_sim_observer = observer;
    s_sim_observer_ctx = ctx;
}

/* 注入原始帧：边界检查与 sysv rx 线程的粗过滤完全一致（4..640B），
 * 保证非法注入与非法真机帧走同一条丢弃路径。 */
ROE_S32 ui_ipc_sim_push_raw(ROE_SL msg_type, const UiIpcRawData * raw_data, ROE_SIZE received_bytes)
{
    if(raw_data == NULL || received_bytes < sizeof(ROE_S32) || received_bytes > sizeof(UiIpcRawData)) {
        return ROE_FAILURE;
    }
    ui_ipc_event_t event;
    event.msg_type = msg_type;
    event.received_bytes = received_bytes;
    memcpy(&event.raw_data, raw_data, received_bytes);
    return ui_ipc_event_queue_push(&event);
}

/* 便捷注入：走真实组帧器（自动补合法帧头/时间戳/长度前缀），
 * 再把 msgData 强转 UiIpcRawData*（二者布局逐字节重叠）入队。 */
ROE_S32 ui_ipc_sim_push_frame(ROE_SL msg_type,
                              const void * payload,
                              ROE_SIZE payload_size,
                              const char * const * strings,
                              ROE_U8 string_count)
{
    UiIpcMessageBuffer msg;
    ROE_SIZE msg_bytes = 0U;
    if(ui_ipc_encode_frame(msg_type, payload, payload_size, strings, string_count, &msg, &msg_bytes) !=
       ROE_SUCCESS) {
        return ROE_FAILURE;
    }
    return ui_ipc_sim_push_raw(msg_type, (const UiIpcRawData *)msg.msgData, msg_bytes);
}

/*
 * 【传输层｜跨线程事件队列】rx 线程与 UI 线程之间唯一的入站交接点：
 *   sysv rx 线程(或模拟器注入) --push--> 环形队列(32 槽, 互斥锁+双条件变量)
 *   --pop/wait--> UI 线程 dispatcher。
 * 事件按值拷贝入队（自带完整原始帧），入队后生产方缓冲区即可复用。
 * 退出协作：ui_ipc_event_queue_stop 置 stopped 并广播两个条件变量，
 * 唤醒所有阻塞中的 push/wait，配合 runtime->quit 原子标志完成全进程退出。
 */
#ifndef UI_IPC_TRANSPORT_EVENT_QUEUE_H
#define UI_IPC_TRANSPORT_EVENT_QUEUE_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/message.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 队列深度：吸收固件突发推送（如开机批量通知）；满时 push 侧阻塞背压。 */
#define UI_IPC_EVENT_QUEUE_CAPACITY 32U

/* 自包含事件：raw_data 为值拷贝而非指针，received_bytes 是实收 mtext
 * 字节数（含 4B dataLength），data 尾部未用字节无意义。 */
typedef struct {
    ROE_SL       msg_type;
    ROE_SIZE     received_bytes;
    UiIpcRawData raw_data;
} ui_ipc_event_t;

/* 初始化/复位（主线程，启动或重启时）：清空读写指针与 stopped 标志，
 * 并广播唤醒可能残留的旧等待者；可重复调用，但不可与并发 wait 重叠
 * （首次调用会重建 not_empty 条件变量时钟）。恒返回 ROE_SUCCESS。 */
ROE_S32 ui_ipc_event_queue_init(void);
/* 停止队列（任意线程，退出流程）：置 stopped 并广播 not_full/not_empty，
 * 此后 push 失败、wait 立即返回；已入队事件仍可 pop（排空残料）。 */
void ui_ipc_event_queue_stop(void);
/* 入队（生产者：rx 线程/模拟器注入线程）。满时阻塞等 not_full；
 * stopped 后返回 ROE_FAILURE（生产者据此退出循环）。event 按值拷贝。 */
ROE_S32 ui_ipc_event_queue_push(const ui_ipc_event_t * event);
/* 非阻塞入队：队列满时丢弃最旧一条再入队（用于高频周期通知）。队列已 stop 返回失败。 */
ROE_S32 ui_ipc_event_queue_push_drop_oldest(const ui_ipc_event_t * event);
/* 非阻塞出队（消费者：UI 线程）。空队列立即返回 ROE_FAILURE，绝不等待——
 * UI 线程的阻塞休眠统一放在 wait，避免两处睡眠难以唤醒。 */
ROE_S32 ui_ipc_event_queue_pop(ui_ipc_event_t * event);
/* 空闲休眠（UI 线程）：队列空且未 stopped 时最多睡 timeout_ms，
 * push/stop 会提前唤醒。返回 ROE_SUCCESS 仅表示"队列非空"，不取出元素；
 * 返回 ROE_FAILURE 涵盖超时、已 stop 且排空、系统错误三种情形，
 * 退出判据不可仅靠此返回值，须配合 runtime->quit 标志；
 * timeout_ms=0 等价于立即查询。 */
ROE_S32 ui_ipc_event_queue_wait(ROE_U32 timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_TRANSPORT_EVENT_QUEUE_H */

/*
 * 【派发层｜对外接口】入站链路终点：收包 -> 校验 -> 解码 -> [单点派发] -> 业务回调。
 * 线程契约：本文件所有函数只能在 UI 主线程调用（LVGL 非线程安全，
 * 产品回调里通常直接操作 UI）。rx 线程只负责往事件队列压数据，
 * 由 ui_ipc_process_pending_events 在 UI 线程侧消费，实现线程切换。
 */
#ifndef UI_IPC_DISPATCH_DISPATCHER_H
#define UI_IPC_DISPATCH_DISPATCHER_H

#include "ui/base/roe_types.h"
#include "ui/ipc/dispatch/handlers.h"
#include "ui/ipc/protocol/message.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 注册产品回调表（传 NULL 清空注册）。
 * handlers 按值拷贝（注册后原表可销毁）；user_ctx 为借用指针，
 * 生命周期须覆盖整个注册期。须在开始派发前（启动阶段）完成注册，
 * 运行中换表无锁保护。 */
void ui_ipc_register_handlers(const ui_ipc_handlers_t * handlers, void * user_ctx);

/* 校验、解码并分发单帧入站消息（仅可在 UI 主线程调用）。
 * 返回值：ROE_SUCCESS 表示已正常处理（含未注册/未订阅回调的静默跳过）；
 * ROE_FAILURE 表示整帧丢弃（含校验失败、未知消息号或变长解码失败）。
 * 回调参数指针仅在本次调用期间有效。 */
ROE_S32 ui_ipc_dispatch_frame(ROE_SL msg_type,
                              const UiIpcRawData * raw_data,
                              ROE_SIZE received_bytes);

/* 每 UI tick 从环形队列消费最多 8 条入站事件并分发，返回本轮消费条数
 * （计入校验或解码失败而被丢弃的帧数）。
 * 非阻塞：队列空立即返回 0；限批是为了不让 IPC 风暴饿死 LVGL 渲染。 */
ROE_SIZE ui_ipc_process_pending_events(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_DISPATCH_DISPATCHER_H */

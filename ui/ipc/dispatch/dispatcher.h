#ifndef UI_IPC_DISPATCH_DISPATCHER_H
#define UI_IPC_DISPATCH_DISPATCHER_H

#include "ui/base/roe_types.h"
#include "ui/ipc/dispatch/handlers.h"
#include "ui/ipc/protocol/message.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 注册产品回调表（传 NULL 清空注册）。 */
void ui_ipc_register_handlers(const ui_ipc_handlers_t * handlers, void * user_ctx);

/* 校验、解码并分发单帧入站消息（仅可在 UI 主线程调用）。 */
ROE_S32 ui_ipc_dispatch_frame(ROE_SL msg_type,
                              const UiIpcRawData * raw_data,
                              ROE_SIZE received_bytes);

/* 每 UI tick 从环形队列消费最多 8 条入站事件并分发，返回本轮消费条数。 */
ROE_SIZE ui_ipc_process_pending_events(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_DISPATCH_DISPATCHER_H */

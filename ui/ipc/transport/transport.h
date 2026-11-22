#ifndef UI_IPC_TRANSPORT_H
#define UI_IPC_TRANSPORT_H

#include "ui/base/app_args.h"
#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/message.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef ROE_S32 (*ui_ipc_tx_fn_t)(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes, void * ctx);

/* 注册底层帧发送实现（Linux 绑定 SysV msgsnd，模拟器绑定可观测 stub，单测可注入拦截器）。 */
void ui_ipc_transport_set_tx(ui_ipc_tx_fn_t fn, void * ctx);
ROE_S32 ui_ipc_transport_send(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes);

#if !defined(_WIN32)
/* Linux/ARM SysV 传输接口 */
ROE_S32 ui_ipc_sysv_open(ui_runtime_ctx_t * runtime, int send_key, int recv_key);
void * ui_ipc_sysv_receiver_thread(void * arg);
void ui_ipc_sysv_unregister(ui_runtime_ctx_t * runtime);
#endif

/* 模拟器/宿主测试辅助传输接口（平台无关，可在 Win/Linux 宿主机直接调用） */
typedef void (*ui_ipc_sim_tx_observer_t)(const UiIpcMessageBuffer * msg,
                                         ROE_SIZE message_bytes,
                                         void * ctx);

void ui_ipc_sim_transport_init(void);
void ui_ipc_sim_set_tx_observer(ui_ipc_sim_tx_observer_t observer, void * ctx);
ROE_S32 ui_ipc_sim_push_raw(ROE_SL msg_type, const UiIpcRawData * raw_data, ROE_SIZE received_bytes);
ROE_S32 ui_ipc_sim_push_frame(ROE_SL msg_type,
                              const void * payload,
                              ROE_SIZE payload_size,
                              const char * const * strings,
                              ROE_U8 string_count);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_TRANSPORT_H */

/*
 * rg_ipc_bridge.h —— IPC 通知/响应 → 产品层的接线板
 *
 * 把 ui/ipc dispatcher 的回调表接到 rg26c 的 features/views：
 * init 注册全部 handler（user_ctx = rg_app_ctx_t 单例），
 * deinit 注销并清理自检定时器。业务处理都在 features 层，
 * 本层只做薄转发与状态落库。
 */
#ifndef RG26C_IPC_BRIDGE_H
#define RG26C_IPC_BRIDGE_H

#include "ui/products/rg26c/features/rg_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void rg_ipc_bridge_init(rg_app_ctx_t * ctx);
void rg_ipc_bridge_deinit(rg_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_IPC_BRIDGE_H */

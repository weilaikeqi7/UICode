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

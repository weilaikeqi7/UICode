#ifndef BS7535_IPC_BRIDGE_H
#define BS7535_IPC_BRIDGE_H

#include "ui/products/bs7535/features/bs_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void bs_ipc_bridge_init(bs_app_ctx_t * ctx);
void bs_ipc_bridge_deinit(bs_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_IPC_BRIDGE_H */

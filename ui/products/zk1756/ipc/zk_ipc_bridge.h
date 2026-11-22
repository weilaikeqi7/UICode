#ifndef ZK1756_IPC_BRIDGE_H
#define ZK1756_IPC_BRIDGE_H

#include "ui/products/zk1756/features/zk_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void zk_ipc_bridge_init(zk_app_ctx_t * ctx);
void zk_ipc_bridge_deinit(zk_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_IPC_BRIDGE_H */

/*
 * zk1756 IPC 回调桥接口。桥是 9341 协议 SDK(Layer 2) 与产品层之间的唯一适配点：
 * init 时向统一分发器注册本产品关心的通知/响应回调表，回调内更新 state 并刷视图。
 */
#ifndef ZK1756_IPC_BRIDGE_H
#define ZK1756_IPC_BRIDGE_H

#include "ui/products/zk1756/features/zk_features.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 生命周期与线程契约：
 * - ctx 为借用指针，调用方须保证其在 zk_ipc_bridge_deinit() 返回前持续有效；
 * - zk_ipc_bridge_deinit() 须在 zk_views_deinit() 之前于 UI 线程调用，防止回调引用已释放视图。
 */
void zk_ipc_bridge_init(zk_app_ctx_t * ctx);
void zk_ipc_bridge_deinit(zk_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_IPC_BRIDGE_H */

//
// 分划板 / 武器配置响应适配器的产品入口。
//
// 共享层 ui/ipc/dispatch/response_dispatch.c 不再直接引用这些 symbol，
// 而是在 ui_init() 里向 ui_ipc_reticle_response_register() 注册本表。
// 表的顺序必须与 MSG_4_REQ_RES_RETICLE_GENERAL_* 枚举顺序一致。
//

#ifndef UI_ZK1756_RETICLE_RESPONSE_ADAPTER_H
#define UI_ZK1756_RETICLE_RESPONSE_ADAPTER_H

#include "ui/core/roe_types.h"
#include "ui/ipc/reticle_response_port.h"

#ifdef __cplusplus
extern "C" {
#endif

const ui_ipc_reticle_response_fn * reticle_response_adapter_ops(ROE_SIZE * count);

#ifdef __cplusplus
}
#endif

#endif
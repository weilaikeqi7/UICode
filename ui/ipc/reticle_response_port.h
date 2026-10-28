#ifndef ZKSL_75_6LC_UI_IPC_RETICLE_RESPONSE_PORT_H
#define ZKSL_75_6LC_UI_IPC_RETICLE_RESPONSE_PORT_H

#include "ui/core/roe_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 分划板 / 武器配置响应的产品端口。
 *
 * 这一组 handler（10 条 MSG_4_REQ_RES_RETICLE_*）在共享层只做区间派发，
 * 具体实现完全是产品业务（分划板模型、距离编辑、特征菜单），原先由
 * ui/ipc/dispatch/response_dispatch.c 直接引用产品里的
 * business/ipc/reticle_response_adapter.c，等于共享层硬依赖产品符号：
 *   - 没有分划板的产品（RG26C）链接期就报 undefined reference；
 *   - 共享层无法单独构建。
 *
 * 现在产品在 ui_init() 里把自己的表注册进来，没注册就表示该产品不支持这组功能。
 */
typedef ROE_S32 (*ui_ipc_reticle_response_fn)(ROE_U8 * msgData);

void ui_ipc_reticle_response_register(const ui_ipc_reticle_response_fn * handlers, ROE_SIZE count);

/* 未注册时返回 NULL，*count 置 0。 */
const ui_ipc_reticle_response_fn * ui_ipc_reticle_response_handlers(ROE_SIZE * count);

#ifdef __cplusplus
}
#endif

#endif // ZKSL_75_6LC_UI_IPC_RETICLE_RESPONSE_PORT_H

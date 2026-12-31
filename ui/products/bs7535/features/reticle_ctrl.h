/*
 * reticle_ctrl.h —— BS7535 方案A 分划板四级控制器 (A03 / A11 / A12) 与 11 条 IPC 适配。
 */
#ifndef BS7535_RETICLE_CTRL_H
#define BS7535_RETICLE_CTRL_H

#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/bs7535/features/bs_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void bs_reticle_ctrl_bind(bs_app_ctx_t * ctx);
void bs_reticle_enter_session(bs_reticle_state_t * r);
/* 进分划页（与 ZK1756 一致）：先发 5.1.6 查询当前枪，响应到达才打开页面。
 * 返回 true 表示可直接打开（响应已到）；false 表示已发查询、等待响应。 */
bool bs_reticle_begin_open(bs_app_ctx_t * ctx);
void bs_reticle_cancel_open(void);
void bs_reticle_clear_session(bs_reticle_state_t * r);
void bs_reticle_recompute_dirty(bs_reticle_state_t * r);
void bs_reticle_on_notify_overall(bs_app_ctx_t * ctx, const UiNotificationReticleOverallInfo * info);
ROE_S32 bs_reticle_on_rsp_common_config(const UiResponseSetReticleCommonConfig * res);
ROE_S32 bs_reticle_on_rsp_set_style(const UiResponseWeaponSetReticleStyle * res);
ROE_S32 bs_reticle_on_rsp_set_color(const UiResponseWeaponSetReticleColor * res);
ROE_S32 bs_reticle_on_rsp_set_brightness(const UiResponseWeaponSetReticleBrightness * res);
ROE_S32 bs_reticle_on_rsp_save_config(const UiResponseWeaponSaveConfig * res);
ROE_S32 bs_reticle_on_rsp_mark_config_operate(const UiResponseWeaponMarkConfigOperate * res);
ROE_S32 bs_reticle_on_rsp_set_default_distance(const UiResponseWeaponSetDefaultShootDistance * res);
ROE_S32 bs_reticle_on_rsp_operate_distance(const UiResponseWeaponOperateShootDistance * res);
ROE_S32 bs_reticle_on_rsp_set_shoot_position(const UiResponseWeaponSetShootPosition * res);
ROE_S32 bs_reticle_on_rsp_set_shoot_zero(const UiResponseWeaponSetShootZero * res);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_RETICLE_CTRL_H */

#ifndef ZK1756_RETICLE_CTRL_H
#define ZK1756_RETICLE_CTRL_H

#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/zk1756/features/zk_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void zk_reticle_ctrl_bind(zk_app_ctx_t * ctx);
void zk_reticle_force_close_all(zk_app_ctx_t * ctx);

void zk_reticle_refresh_calib_zoom(zk_app_ctx_t * ctx);
void zk_reticle_refresh_calib_freeze(zk_app_ctx_t * ctx);

/* IPC 通知与 10 条分划板响应接入点 */
void zk_reticle_on_notify_overall(zk_app_ctx_t * ctx, const UiNotificationReticleOverallInfo * info);
ROE_S32 zk_reticle_on_rsp_common_config(const UiResponseSetReticleCommonConfig * res);
ROE_S32 zk_reticle_on_rsp_set_style(const UiResponseWeaponSetReticleStyle * res);
ROE_S32 zk_reticle_on_rsp_set_color(const UiResponseWeaponSetReticleColor * res);
ROE_S32 zk_reticle_on_rsp_set_brightness(const UiResponseWeaponSetReticleBrightness * res);
ROE_S32 zk_reticle_on_rsp_save_config(const UiResponseWeaponSaveConfig * res);
ROE_S32 zk_reticle_on_rsp_mark_config_operate(const UiResponseWeaponMarkConfigOperate * res);
ROE_S32 zk_reticle_on_rsp_set_default_distance(const UiResponseWeaponSetDefaultShootDistance * res);
ROE_S32 zk_reticle_on_rsp_operate_distance(const UiResponseWeaponOperateShootDistance * res);
ROE_S32 zk_reticle_on_rsp_set_shoot_position(const UiResponseWeaponSetShootPosition * res);
ROE_S32 zk_reticle_on_rsp_set_shoot_zero(const UiResponseWeaponSetShootZero * res);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_RETICLE_CTRL_H */

/*
 * bs7535 分划板（瞄具）业务控制器接口。
 *
 * 管理四级菜单交互（顶层 Reticle/Ballistic 行 -> L2 分划面板 ->
 * L3 单距离操作 -> L4 校枪归零）与全部枪型/距离/归零数据模型。
 * 数据真源在主控：所有修改走“发请求 -> 成功响应回填 state -> 重刷视图”，
 * 本控制器不做本地乐观修改。bs_ipc_bridge.c 把 1 条总览通知与 10 条
 * 分划板响应转发到下方 on_notify/on_rsp 接入点。
 */
#ifndef BS7535_RETICLE_CTRL_H
#define BS7535_RETICLE_CTRL_H

#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/bs7535/features/bs_features.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 绑定全部按键事件回调（须在 views 建树后调用） */
void bs_reticle_ctrl_bind(bs_app_ctx_t * ctx);
/* 无条件收起分划板全部子菜单/弹窗并清 dirty（供菜单整体关闭等外部场景） */
void bs_reticle_force_close_all(bs_app_ctx_t * ctx);

/* 变倍/冻结通知到达时同步 L4 校准页对应行显示 */
void bs_reticle_refresh_calib_zoom(bs_app_ctx_t * ctx);
void bs_reticle_refresh_calib_freeze(bs_app_ctx_t * ctx);

/* IPC 通知与 10 条分划板响应接入点 */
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

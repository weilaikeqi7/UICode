/*
 * zk1756 业务控制层（features）公共契约。
 *
 * 定义贯穿全产品的应用上下文 zk_app_ctx_t：持久业务数据在 state（zk_state_t），
 * 视图句柄在 views，另有少量“UI 瞬态”（弹窗种类、焦点还原、距离编辑器草稿）
 * 直接挂在 ctx 上——它们只关系交互过程，不属于可持久化业务状态。
 * 各 *_bind() 由 product_descriptor.c 在视图建树后调用，仅挂接 LVGL 控件事件
 * （不挂 IPC 回调，IPC 回调已在 zk_ipc_bridge_init 注册）；本头仅声明设置域
 * 的 apply/show 入口，分划板与回放的 IPC 回调入口分别位于 reticle_ctrl.h 与
 * playback_ctrl.h。
 */
#ifndef ZK1756_FEATURES_H
#define ZK1756_FEATURES_H

#include "ui/kit/clock_timer.h"
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/products/zk1756/views/zk_views.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 分划板当前弹出的确认弹窗种类（决定 ENTER/ESC 的语义分发） */
typedef enum {
    ZK_RET_DLG_NONE = 0,
    ZK_RET_DLG_SAVE_ROW,     /* 单行保存确认 */
    ZK_RET_DLG_EXIT_PROMPT,  /* 有未保存修改时的退出确认 */
    ZK_RET_DLG_ZERO_ACTION,  /* 归零操作选择 */
} zk_reticle_dlg_kind_t;

/* 产品全局上下文（product_descriptor.c 持有唯一实例，zk_app_ctx() 取用） */
typedef struct {
    zk_state_t       state;
    zk_views_t       views;
    ui_clock_timer_t clock_timer;
    lv_timer_t *     self_test_timer;

    /* 分划板 UI 瞬态控制 */
    uint8_t               reticle_selected_idx;
    zk_reticle_dlg_kind_t reticle_dlg_kind;
    lv_obj_t *            reticle_restore_focus;
    lv_obj_t *            reticle_dlg_owner;
    bool                  reticle_dlg_owner_had_user1;

    /* 距离 4 位编辑器瞬态 */
    bool       dist_editor_open;
    bool       dist_editor_is_modify;
    uint8_t    dist_editor_modify_idx; /* 预留字段，当前未读写 */
    int        dist_editor_digits[4];
    lv_obj_t * dist_editor_return_focus;
} zk_app_ctx_t;

zk_app_ctx_t * zk_app_ctx(void);

/* 各业务子模块事件绑定与对外接口 */
void zk_video_ctrl_bind(zk_app_ctx_t * ctx);
void zk_settings_ctrl_bind(zk_app_ctx_t * ctx);
void zk_settings_apply_user_common(zk_app_ctx_t * ctx, const UiResponseGetUserCommonConfig * cfg);
void zk_settings_apply_user_media(zk_app_ctx_t * ctx, const UiResponseGetUserMediaConfig * cfg);
void zk_settings_apply_set_user_media(zk_app_ctx_t * ctx, const UiResponseSetUserMediaConfig * cfg);
void zk_settings_show_wifi_info(zk_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi);
void zk_settings_show_app_version(zk_app_ctx_t * ctx, const char * version);

void zk_compass_badpixel_ctrl_bind(zk_app_ctx_t * ctx);
void zk_reticle_ctrl_bind(zk_app_ctx_t * ctx);
void zk_playback_ctrl_bind(zk_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_FEATURES_H */

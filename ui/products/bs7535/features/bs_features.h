/*
 * bs7535 业务控制层（features）公共契约。
 *
 * 定义贯穿全产品的应用上下文 bs_app_ctx_t：持久业务数据在 state（bs_state_t），
 * 视图句柄在 views，另有少量“UI 瞬态”（弹窗种类、焦点还原、距离编辑器草稿）
 * 直接挂在 ctx 上——它们只关系交互过程，不属于可持久化业务状态。
 * 各 *_bind() 由 product_descriptor.c 在视图建树后调用，仅挂接 LVGL 控件事件
 * （不挂 IPC 回调，IPC 回调已在 bs_ipc_bridge_init 注册）；本头仅声明设置域
 * 的 apply/show 入口，分划板与回放的 IPC 回调入口分别位于 reticle_ctrl.h 与
 * playback_ctrl.h。
 */
#ifndef BS7535_FEATURES_H
#define BS7535_FEATURES_H

#include "ui/kit/clock_timer.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/bs_views.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 分划板当前弹出的确认弹窗种类（决定 ENTER/ESC 的语义分发） */
typedef enum {
    BS_RET_DLG_NONE = 0,
    BS_RET_DLG_SAVE_ROW,     /* 单行保存确认 */
    BS_RET_DLG_EXIT_PROMPT,  /* 有未保存修改时的退出确认 */
    BS_RET_DLG_ZERO_ACTION,  /* 归零操作选择 */
} bs_reticle_dlg_kind_t;

/* 产品全局上下文（product_descriptor.c 持有唯一实例，bs_app_ctx() 取用） */
typedef struct {
    bs_state_t       state;
    bs_views_t       views;
    ui_clock_timer_t clock_timer;
    lv_timer_t *     self_test_timer;

    /* 分划板 UI 瞬态控制 */
    uint8_t               reticle_selected_idx;
    bs_reticle_dlg_kind_t reticle_dlg_kind;
    lv_obj_t *            reticle_restore_focus;
    lv_obj_t *            reticle_dlg_owner;
    bool                  reticle_dlg_owner_had_user1;

    /* 距离 4 位编辑器瞬态 */
    bool       dist_editor_open;
    bool       dist_editor_is_modify;
    uint8_t    dist_editor_modify_idx; /* 预留字段，当前未读写 */
    int        dist_editor_digits[4];
    lv_obj_t * dist_editor_return_focus;
} bs_app_ctx_t;

bs_app_ctx_t * bs_app_ctx(void);

/* 各业务子模块事件绑定与对外接口 */
void bs_video_ctrl_bind(bs_app_ctx_t * ctx);
void bs_settings_ctrl_bind(bs_app_ctx_t * ctx);
void bs_settings_apply_user_common(bs_app_ctx_t * ctx, const UiResponseGetUserCommonConfig * cfg);
void bs_settings_apply_user_media(bs_app_ctx_t * ctx, const UiResponseGetUserMediaConfig * cfg);
void bs_settings_show_wifi_info(bs_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi);
void bs_settings_show_app_version(bs_app_ctx_t * ctx, const char * version);

void bs_compass_badpixel_ctrl_bind(bs_app_ctx_t * ctx);
void bs_reticle_ctrl_bind(bs_app_ctx_t * ctx);
void bs_playback_ctrl_bind(bs_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_FEATURES_H */

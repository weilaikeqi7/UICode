#ifndef BS7535_FEATURES_H
#define BS7535_FEATURES_H

#include "ui/kit/clock_timer.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/bs_views.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BS_RET_DLG_NONE = 0,
    BS_RET_DLG_SAVE_ROW,
    BS_RET_DLG_EXIT_PROMPT,
    BS_RET_DLG_ZERO_ACTION,
} bs_reticle_dlg_kind_t;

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
    uint8_t    dist_editor_modify_idx;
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

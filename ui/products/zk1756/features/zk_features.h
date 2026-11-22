#ifndef ZK1756_FEATURES_H
#define ZK1756_FEATURES_H

#include "ui/kit/clock_timer.h"
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/products/zk1756/views/zk_views.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ZK_RET_DLG_NONE = 0,
    ZK_RET_DLG_SAVE_ROW,
    ZK_RET_DLG_EXIT_PROMPT,
    ZK_RET_DLG_ZERO_ACTION,
} zk_reticle_dlg_kind_t;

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
    uint8_t    dist_editor_modify_idx;
    int        dist_editor_digits[4];
    lv_obj_t * dist_editor_return_focus;
} zk_app_ctx_t;

zk_app_ctx_t * zk_app_ctx(void);

/* 各业务子模块事件绑定与对外接口 */
void zk_video_ctrl_bind(zk_app_ctx_t * ctx);
void zk_settings_ctrl_bind(zk_app_ctx_t * ctx);
void zk_settings_apply_user_common(zk_app_ctx_t * ctx, const UiResponseGetUserCommonConfig * cfg);
void zk_settings_apply_user_media(zk_app_ctx_t * ctx, const UiResponseGetUserMediaConfig * cfg);
void zk_settings_show_wifi_info(zk_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi);
void zk_settings_show_app_version(zk_app_ctx_t * ctx, const char * version);

void zk_compass_badpixel_ctrl_bind(zk_app_ctx_t * ctx);
void zk_reticle_ctrl_bind(zk_app_ctx_t * ctx);
void zk_playback_ctrl_bind(zk_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_FEATURES_H */

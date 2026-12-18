/*
 * bs_features.h —— BS7535 方案A 业务控制层统一上下文与各子控制器声明。
 */
#ifndef BS7535_FEATURES_H
#define BS7535_FEATURES_H

#include "ui/kit/clock_timer.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/bs_views.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bs_state_t       state;
    bs_views_t       views;
    ui_clock_timer_t clock_timer;
    lv_timer_t *     self_test_timer;

    /* 4 位射击距离编辑器瞬态 (A11) */
    bool     dist_editor_open;
    bool     dist_editor_is_modify;
    uint8_t  dist_active_digit;
    int      dist_digits[4];
    uint16_t dist_editor_initial;

    /* 锁定行编辑前快照（ESC 撤销用） */
    int      snap_i;
    uint32_t snap_u;
    float    snap_f;

    /* 回放待删文件名 */
    char pb_delete_file[UI_IPC_FILENAME_MAX];
} bs_app_ctx_t;

bs_app_ctx_t * bs_app_ctx(void);

/* 公共视图同步 + 弹框/Toast 辅助 */
void bs_sync_ui(bs_app_ctx_t * ctx);
/* 合并刷新：高频周期通知使用，同一 tick 内多次只同步一次 */
void bs_sync_ui_deferred(bs_app_ctx_t * ctx);
/* 按优先级（自检 > OSD 开关）统一决定并加载当前屏，所有切屏路径唯一入口 */
void bs_screen_apply(bs_app_ctx_t * ctx);
/* 逻辑按键槽位：与 keypad_indev 映射一致 */
#define BS_KEY_SLOT_ESC 3U
void bs_open_modal(bs_app_ctx_t * ctx, bs_modal_kind_t kind, const char * msg_key,
                   const char * confirm_key, const char * cancel_key, bool danger);
void bs_close_modal(bs_app_ctx_t * ctx);
void bs_compass_open_save_modal(bs_app_ctx_t * ctx);
void bs_compass_close_save_modal(bs_app_ctx_t * ctx);
void bs_badpixel_focus_enter(bs_app_ctx_t * ctx);

/* 各业务模块控制器绑定与外部事件入口 */
void bs_image_isp_ctrl_bind(bs_app_ctx_t * ctx);
void bs_compass_badpixel_ctrl_bind(bs_app_ctx_t * ctx);
void bs_settings_ctrl_bind(bs_app_ctx_t * ctx);
void bs_reticle_ctrl_bind(bs_app_ctx_t * ctx);
void bs_playback_ctrl_bind(bs_app_ctx_t * ctx);

void bs_settings_apply_user_common(bs_app_ctx_t * ctx, const UiResponseGetUserCommonConfig * cfg);
void bs_settings_apply_user_media(bs_app_ctx_t * ctx, const UiResponseGetUserMediaConfig * cfg);
void bs_settings_show_wifi_info(bs_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi);
void bs_settings_show_app_version(bs_app_ctx_t * ctx, const char * version);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_FEATURES_H */

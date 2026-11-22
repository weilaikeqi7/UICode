#ifndef RG26C_STATE_H
#define RG26C_STATE_H

#include "ui/base/app_args.h"
#include "ui/ipc/codec/decoded_types.h"
#include "ui/kit/clock_timer.h"
#include "ui/kit/media_browser/media_paging.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RG_SELF_TEST_ITEMS   7U
#define RG_MAX_TOP_ICONS     12U
#define RG_MAX_SUBMENU_ROWS  8U
#define RG_BADPIXEL_ROWS     6U
#define RG_PB_THUMB_MAX_ROWS 12U
#define RG_PB_TABLE_MAX_ROWS 10U
#define RG_PB_MAX_ROWS       12U

/* 顶层菜单功能域固定 ID（与老工程 current_menu_state 完全一致） */
typedef enum {
    RG_MENU_NONE         = 0,
    RG_MENU_IMAGE_MODE   = 1,
    RG_MENU_VISIBLE_PAR  = 2,
    RG_MENU_INFRARED_PAR = 3,
    RG_MENU_GNSS         = 4,
    RG_MENU_COMPASS      = 5,
    RG_MENU_SETTINGS     = 7,
    RG_MENU_PSEUDOCOLOR  = 9,
    RG_MENU_PLAYBACK     = 10,
    RG_MENU_RANGEFINDER  = 11,
    RG_MENU_DISPLAY      = 12,
    RG_MENU_PANTILT      = 13,
    RG_MENU_RETURN       = 14,
} rg_menu_domain_t;

typedef enum {
    RG_ITEM_NAV_STATE    = 0,
    RG_ITEM_SELECT_STATE = 1,
} rg_item_edit_state_t;

typedef enum {
    RG_HINT_NONE              = 0,
    RG_HINT_COMPASS_CALIB_ASK = 1,
    RG_HINT_COMPASS_CALIB_RUN = 2,
    RG_HINT_COMPASS_CALIB_END = 3,
    RG_HINT_COMPASS_SAVE      = 4,
    RG_HINT_FACTORY_RESET_ASK = 5,
    RG_HINT_FACTORY_RESET_RUN = 6,
    RG_HINT_FACTORY_RESET_END = 7,
    RG_HINT_FORMAT_SD_ASK     = 8,
    RG_HINT_FORMAT_SD_RUN     = 9,
    RG_HINT_FORMAT_SD_END     = 10,
    RG_HINT_WIFI_INFO         = 11,
    RG_HINT_VERSION_INFO      = 12,
} rg_hint_mode_t;

/* 全局弹窗叠加层位掩码（与原 dialogboxlayle 位定义严格一致） */
#define RG_DLG_LAYER_SELFTEST  (1U << 0)
#define RG_DLG_LAYER_SHUTDOWN  (1U << 1)
#define RG_DLG_LAYER_RANGE_TIP (1U << 2)

typedef struct {
    ui_app_args_t args;
    ui_datetime_t now;
    int32_t       canvas_w;
    int32_t       canvas_h;
    int32_t       content_h;
    bool          framed_mode; /* true 当且仅当 960x720 */

    /* 外设能力（由 MSG_4_NOTIFY_PERIPHERALS 动态配置） */
    bool has_mcf;
    bool has_gnss;
    bool has_compass;
    bool has_pantilt;

    /* 菜单导航状态 */
    bool                 top_menu_open;
    uint8_t              top_icon_count;
    rg_menu_domain_t     top_domains[RG_MAX_TOP_ICONS];
    uint8_t              top_current_slot;
    rg_menu_domain_t     current_menu_state;
    uint8_t              submenu_index;
    uint8_t              submenu_count;
    rg_item_edit_state_t submenu_item_state;

    /* L3 坏点子菜单状态 */
    bool                 badpixel_open;
    uint8_t              badpixel_index; /* 1..5 */
    rg_item_edit_state_t badpixel_item_state;
    uint32_t             bp_count;
    uint32_t             bp_threshold;
    uint32_t             bp_min;
    uint32_t             bp_max;

    /* 1. 图像模式 */
    uint8_t day_night_idx;     /* 0=白天, 1=黑夜 */
    uint8_t fusion_mode_idx;   /* 0=可见光, 1=红外, 2=融合 */
    uint8_t fusion_mode_count; /* 3 或 2 */
    uint8_t detect_sw_idx;     /* 0=开, 1=关 */

    /* 2. 可见光参数 */
    int     vis_brightness;   /* 0..8, 默认 4 */
    int     vis_contrast;     /* 0..8, 默认 4 */
    uint8_t vis_fog_sw_idx;   /* 0=开, 1=关 */
    int     vis_fog_strength; /* 0..8, 默认 4 */

    /* 3. 红外参数 */
    int ir_brightness; /* 0..8, 默认 4 */
    int ir_contrast;   /* 0..8, 默认 4 */

    /* 4. 卫星定位 */
    uint8_t gnss_power_idx; /* 0=开, 1=关 */
    uint8_t gnss_sys_idx;   /* 0=BD, 1=GPS, 2=GLONASS, 3=GNSS */
    bool    gnss_first_fix;

    /* 5. 电子罗盘与磁偏角 (total 单位 0.01°, [-18000, 18000]) */
    uint8_t compass_power_idx; /* 0=开, 1=关 */
    int32_t declination_total;
    float   yaw_deg;
    float   pitch_deg;
    float   roll_deg;

    /* 7. 设置与日期时间编辑 */
    uint8_t       lang_idx;    /* 0=中文, 1=英文, 2=俄文, 3=阿拉伯语 */
    uint8_t       wifi_sw_idx; /* 0=开, 1=关 */
    bool          date_editor_open;
    uint8_t       date_editor_index; /* 0..7 */
    bool          date_editor_editing;
    ui_datetime_t edit_dt;

    /* 9. 伪彩 */
    uint8_t pseudo_idx;     /* 0..7 */
    uint8_t pseudo_pre_idx; /* 0..7 */

    /* 11. 测距机 */
    uint8_t range_power_idx; /* 0=开, 1=关 */
    uint8_t range_freq_idx;  /* 0=单次, 1=1HZ */
    uint8_t range_dur_idx;   /* 0=单次, 1=10, 2=30, 3=60, 4=一直 */

    /* 12. 显示 */
    uint8_t pip_power_idx; /* 0=开, 1=关 */
    uint8_t exp_power_idx; /* 0=开, 1=关 */
    float   zoom_value;
    uint8_t zoom_precision;
    int     disp_brightness; /* 0..8, 默认 4 */
    int     disp_contrast;   /* 0..8, 默认 4 */

    /* 13. 云台 */
    uint8_t ptz_up_idx;    /* 0=停止, 1=开始 */
    uint8_t ptz_down_idx;  /* 0=停止, 1=开始 */
    uint8_t ptz_left_idx;  /* 0=停止, 1=开始 */
    uint8_t ptz_right_idx; /* 0=停止, 1=开始 */
    int     ptz_h_speed;   /* 1..8, 默认 8 */
    int     ptz_v_speed;   /* 1..8, 默认 8 */

    /* 弹窗与系统信息状态 */
    rg_hint_mode_t hint_mode;
    uint8_t        hint_btn_index; /* 0=确定, 1=取消 */
    uint8_t        dialog_layer_mask;
    uint8_t        shutdown_btn_index; /* 0=确定, 1=取消 */
    char           wifi_ssid[256];
    char           wifi_password[256];
    char           wifi_url[256];
    char           version_str[256];

    /* 状态栏与自检状态 */
    uint8_t self_test_items[RG_SELF_TEST_ITEMS];
    uint8_t sd_percent;
    uint8_t external_power;
    uint8_t battery_percent;
    bool    recording_active;

    /* 回放与缩略图路径状态 */
    char                     album_path[256];
    char                     thumb_path[520];
    ui_media_browser_state_t playback;
    char                     playback_files[RG_PB_MAX_ROWS][64];
    uint8_t                  pb_focus_index;
    uint8_t                  pb_item_state; /* 0=NAVIGATION, 1=SELECT */
    uint8_t                  pb_req_type;   /* 1=首页/查询, 2=上一页, 3=下一页 */
    bool                     in_playback_list;
    bool                     in_video_play;
} rg_state_t;

void rg_state_init(rg_state_t * st, const ui_app_args_t * args);
void rg_state_rebuild_top_domains(rg_state_t * st);
void rg_state_set_thumbnail_dir(rg_state_t * st, const char * album, const char * sub_thumb);
void rg_state_format_declination(int32_t total,
                                 char * int_buf, size_t int_cap,
                                 char * frac_buf, size_t frac_cap);
void rg_state_coord_to_dms(float coord, bool is_lon, char * out, size_t cap);
const char * rg_battery_icon_for_percent(uint8_t external_power, uint8_t percent);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_STATE_H */

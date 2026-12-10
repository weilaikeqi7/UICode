/*
 * bs_state.h —— BS7535 方案A 全量业务状态定义（零 LVGL 依赖，产品层唯一真源）。
 */
#ifndef BS7535_STATE_H
#define BS7535_STATE_H

#include "ui/base/app_args.h"
#include "ui/base/roe_types.h"
#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/kit/clock_timer.h"
#include "ui/kit/media_browser/media_paging.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BS_RETICLE_GUN_COUNT      20U
#define BS_RETICLE_MAX_DIST_ITEMS 20U
#define BS_SELF_TEST_ITEMS        6U /* BS7535 A00 自检展示前 6 项 [0..5]，无 GNSS */
#define BS_PSEUDO_COLOR_MAX       15U
#define BS_LOW_BAT_ICON_PCT       20U
#define BS_LOW_BAT_STRONG_PCT     10U
#define BS_PB_PAGE_SIZE_VAL       8U

typedef enum {
    BS_PAGE_LIVE = 0,
    BS_PAGE_L1,
    BS_PAGE_OBSERVE,       /* A07 */
    BS_PAGE_PSEUDO,        /* A15 (15色实时锁定预览) */
    BS_PAGE_VIS_ISP,       /* A08 */
    BS_PAGE_VIS_EXP,       /* A25 */
    BS_PAGE_IR_ISP,        /* A09 */
    BS_PAGE_IR_NUC,        /* A21 NUC */
    BS_PAGE_IR_BADPIXEL,   /* A21 手动去坏点 */
    BS_PAGE_RETICLE_L2,    /* A03 */
    BS_PAGE_RETICLE_DIST,  /* A11 (+ DistanceEditorCard) */
    BS_PAGE_RETICLE_CALIB, /* A12 */
    BS_PAGE_LRF,           /* A13 */
    BS_PAGE_COMPASS,       /* A10 */
    BS_PAGE_COMPASS_CAL,   /* A17 (CalibCard + SaveCalModal) */
    BS_PAGE_DISPLAY,       /* A14 */
    BS_PAGE_SYSTEM,        /* A20 */
    BS_PAGE_SYSTEM_INFO,   /* A20 版本与开机自检结果 */
    BS_PAGE_DATETIME,      /* A22 */
    BS_PAGE_WIRELESS,      /* A23 (+ DeviceInfoCard) */
    BS_PAGE_MEDIA_CFG,     /* A24 */
    BS_PAGE_PLAYBACK,      /* A04/A16 (4x2 5:4 纯缩略图网格) */
    BS_PAGE_PLAYBACK_FULL, /* A05 (全屏播放器) */
    BS_PAGE_CAPTURE,       /* 拍照与录像（隐藏抽屉，操作项显示在底栏） */
} bs_menu_page_t;

typedef enum {
    BS_AUX_NONE = 0,
    BS_AUX_NUC_STATUS,
    BS_AUX_COMPASS_CAL,
    BS_AUX_DEVICE_INFO,
    BS_AUX_DIST_EDITOR,
} bs_aux_card_kind_t;

typedef enum {
    BS_MODAL_NONE = 0,
    BS_MODAL_POWER_OFF,
    BS_MODAL_FORMAT_SD,
    BS_MODAL_FACTORY_RESET,
    BS_MODAL_RETICLE_RESET_WEAPON,
    BS_MODAL_RETICLE_EXIT_DIRTY,
    BS_MODAL_RETICLE_ZERO_ACTION,
    BS_MODAL_RETICLE_DEL_DIST,
    BS_MODAL_DIST_EDITOR_DISCARD,
    BS_MODAL_IR_CLEAR_BP,
    BS_MODAL_COMPASS_CAL_SAVE,
    BS_MODAL_PB_DELETE,
    BS_MODAL_SELF_TEST_FAIL,
    BS_MODAL_SHUTTING_DOWN,   /* 13: 主控 dialogType=1 正在关机（无按钮） */
    BS_MODAL_LRF_NOT_OPEN,    /* 14: 主控 dialogType=4 测距机未打开（单确认按钮） */
} bs_modal_kind_t;

static inline bool bs_modal_is_external(bs_modal_kind_t kind)
{
    return (kind == BS_MODAL_POWER_OFF ||
            kind == BS_MODAL_SHUTTING_DOWN ||
            kind == BS_MODAL_LRF_NOT_OPEN);
}

typedef struct {
    bool    received;
    uint8_t camera;
    uint8_t low_light;
    uint8_t infrared;
    uint8_t remote_in;
    uint8_t mcf;
    uint8_t main_display;
    uint8_t extend_display;
    uint8_t remote_display;
    uint8_t audio_in;
    uint8_t audio_out;
    uint8_t usb;
    uint8_t wifi;
    uint8_t ble;
    uint8_t sle;
    uint8_t compass;
    uint8_t gnss;
    uint8_t range_finder;
    uint8_t pan_tilt;
} bs_ability_t;

typedef struct {
    bool manual_nuc;
    bool auto_nuc;
    bool two_point_nuc;
    bool manual_bp;
    bool auto_bp;
    bool hot_pixel;
} bs_ir_cap_t;

typedef struct {
    bool manual_cal;
    bool cal_eval;
    bool sample_count;
} bs_compass_cap_t;

typedef struct {
    int16_t abs_x;
    int16_t abs_y;
    int16_t rel_x;
    int16_t rel_y;
} bs_reticle_zero_t;

typedef struct {
    uint8_t           tag_idx;
    uint16_t          dist;
    bs_reticle_zero_t zero;
} bs_reticle_dist_t;

typedef struct {
    uint8_t           style;
    uint8_t           color;
    uint8_t           default_idx;
    uint8_t           count;
    bs_reticle_dist_t items[BS_RETICLE_MAX_DIST_ITEMS];
} bs_reticle_gun_t;

typedef struct {
    bool             valid;
    bool             visible;
    bool             rotate;
    bool             luma_adaptive;
    uint8_t          manual_luma;
    bool             ballistic;
    uint8_t          cur_gun;
    uint32_t         gun_known_mask;      /* bit g: guns[g].style/color 已建基线 */
    uint32_t         gun_dist_known_mask; /* bit g: guns[g].default_idx/count/items 已建基线 */
    uint32_t         gun_edited_mask;     /* bit g: 本次会话内用户改过 gun g */
    bool             calib_dirty;         /* 本次会话内执行过校枪移位/归零且未保存 */
    bs_reticle_gun_t guns[BS_RETICLE_GUN_COUNT];
} bs_reticle_baseline_t;

typedef struct {
    uint8_t               gun_count;
    uint8_t               style_count;
    uint8_t               color_count;
    bool                  visible;
    bool                  rotate;
    bool                  luma_adaptive;
    uint8_t               manual_luma; /* UI 0..10（协议值 = UI*10） */
    bool                  ballistic;
    uint8_t               cur_gun;     /* 0-based */
    uint8_t               default_gun; /* 0-based */
    bs_reticle_gun_t      guns[BS_RETICLE_GUN_COUNT];

    bool                  dirty;
    bs_reticle_baseline_t baseline;
    uint8_t               active_dist_tag;
    uint8_t               dist_list_focus; /* 进入单距离动作子页前在距离列表中的焦点行 */
    bool    dist_stage2_actions; /* true=单距离动作子页，false=距离列表 */
    uint8_t pending_mark_op;     /* 0xFF=无 0=查询 1=切枪 2=重置 */
    uint8_t pending_dist_op;     /* 0xFF=无 0=查询 1=新增 2=删除 3=修改 */
    uint8_t pending_zero_op;     /* 0xFF=无 */
    bool    wait_l3_after_query;
    uint8_t save_pending;        /* 0=无 1=保存退出 */
} bs_reticle_state_t;

typedef struct {
    int   sign;
    int   hundreds;
    int   tens;
    int   ones;
    int   tenths;
    int   hundredths;
    float committed_deg;
    float editing_deg;
} bs_declination_state_t;

typedef struct {
    ui_app_args_t           args;
    ui_ipc_resource_paths_t resources;
    ui_datetime_t           now;
    ui_datetime_t           edit_dt;

    bs_ability_t     ability;
    bs_ir_cap_t      ir_cap;
    bs_compass_cap_t compass_cap;

    /* 观察与显示 */
    uint8_t main_mode;       /* 0白光 1红外 2双光融合 */
    uint8_t pip_mode;        /* 0可见光 1红外 2双光融合 */
    bool    pip_on;
    bool    extend_on;
    uint8_t main_brightness; /* UI 0..10（协议值 = UI*10） */
    uint8_t main_contrast;   /* UI 0..10（协议值 = UI*10） */
    bool    freeze_on;
    float   zoom_value;
    uint8_t zoom_precision;
    bool    recognition_on;

    /* 可见光 ISP & 曝光 */
    uint8_t  vis_day_night;  /* 0日 1夜 */
    uint8_t  vis_brightness; /* UI 0..10（协议值 = UI*10） */
    uint8_t  vis_contrast;   /* UI 0..10（协议值 = UI*10） */
    uint8_t  vis_saturation; /* UI 0..10（协议值 = UI*10） */
    uint8_t  vis_hue;        /* UI 0..10（协议值 = UI*10） */
    bool     fog_on;
    uint8_t  fog_intensity;  /* UI 0..10（协议值 = UI*10） */
    bool     vis_enhance_auto;     /* 7.2.11：默认 true(自动) */
    uint8_t  vis_enhance_strength; /* UI 0..10（默认 5，协议值 = UI*10 即 0..100） */
    bool     ae_auto;
    bool     exp_time_auto;
    bool     isp_dgain_auto;
    bool     sensor_dgain_auto;
    bool     sensor_again_auto;
    bool     exposure_limits_valid;
    uint32_t exposure_us;
    uint32_t min_exposure_us;
    uint32_t max_exposure_us;
    uint8_t  isp_dgain;      /* UI 0..100（与协议值 1:1，步进 1） */
    uint8_t  sensor_dgain;   /* UI 0..100（与协议值 1:1，步进 1） */
    uint8_t  sensor_again;   /* UI 0..100（与协议值 1:1，步进 1） */

    /* 红外 ISP & 坏点 NUC */
    uint8_t  pseudo_color;       /* 0..14 */
    uint8_t  pseudo_color_count; /* 默认 15，受红外能力限制 */
    uint8_t  ir_brightness;      /* UI 0..10（协议值 = UI*10） */
    uint8_t  ir_contrast;        /* UI 0..10（协议值 = UI*10） */
    uint8_t  ir_enhance;         /* UI 0..10（协议值 = UI*10） */
    bool     hot_track_on;
    uint8_t  nuc_mode;           /* 0快门 1背景 3渐晕；HM-TM36 不支持 2 虚焦 */
    uint8_t  nuc_status;         /* 0空闲 1成功 2失败 */
    uint32_t bad_pixel_count;
    uint32_t bad_pixel_min;       /* 协议原值 */
    uint32_t bad_pixel_threshold; /* 协议原值（按 [min, max] 步进 1，同 zk1756） */
    uint32_t bad_pixel_max;       /* 协议原值 */
    uint32_t hot_pixel_correction;
    bool     manual_bp_active;

    /* 激光测距 LRF */
    bool    lrf_power_on;
    bool    lrf_ranging_on;
    uint8_t lrf_freq;          /* 0单次 1连续1Hz */
    int8_t  lrf_duration;      /* 0单次 -1持续 正数分钟（IPC 值） */
    uint8_t lrf_target_count;
    float   lrf_first_dist;
    float   lrf_last_dist;
    uint16_t lrf_countdown_s;
    uint8_t distance_unit;     /* 0=M 1=Y */

    /* 罗盘与姿态 */
    bool                   compass_on;
    bool                   tilt_on;
    float                  yaw_deg;
    float                  pitch_deg;
    float                  roll_deg;
    bs_declination_state_t declination;
    uint8_t                compass_calib_step;          /* 0=空闲 1=采集中 2=保存弹框 */
    uint8_t                compass_calib_score;
    uint32_t               compass_calib_pts;
    uint32_t               compass_calib_total;
    bool                   compass_calib_auto_prompted; /* 采满后是否已自动弹出保存确认 */

    /* 系统、无线与媒体配置 */
    bool     osd_all_on;
    bool     osd_datetime_on;
    bool     status_bar_on;
    int16_t  standby_sec;      /* 0=永不 */
    int16_t  shutdown_sec;     /* 0=永不 */
    bool     wifi_on;
    bool     bt_on;
    bool     sle_on;
    char     wifi_ssid[256];
    char     wifi_password[256];
    char     wifi_video_url[256];
    char     app_version[256];
    uint8_t  battery_display_mode; /* 0图标 1百分比 */
    uint8_t  burst_count;      /* 0=单拍 */
    int16_t  max_record_sec;   /* 0=无限制 */
    bool     rav_on;
    int16_t  rav_duration_sec;
    bool     mic_on;

    /* 实时外设状态 */
    uint8_t  sd_percent;
    float    sd_avail_gb;
    uint8_t  battery_percent;
    bool     ext_power;
    bool     capture_active;
    bool     recording_visible;
    int32_t  record_sec;

    /* 自检与分划叠加图 */
    uint8_t self_test_items[UI_IPC_SELF_TEST_ITEM_NUM];
    bool    self_test_active;
    uint8_t reticle_overlay_state[UI_MAX_DIVIDING_PLATES_NUM];

    /* 菜单与焦点导航状态 */
    bs_menu_page_t     page;
    uint8_t            focus_row;
    /* 各页面「返回时应恢复的焦点行」：下钻进入子页前记录父页当前行，
     * ESC 返回父页时据此恢复，使「从第 N 行进去、出来仍在第 N 行」。 */
    uint8_t            return_focus[BS_PAGE_CAPTURE + 1];
    bool               lock_edit;
    bs_aux_card_kind_t aux_card;
    bs_modal_kind_t    active_modal;
    uint8_t            capture_focus;   /* 拍照与录像页底栏焦点：0=拍照 1=录像 */

    /* 子域模型 */
    bs_reticle_state_t       reticle;
    ui_media_browser_state_t playback;
    ui_ipc_media_item_t      playback_items[BS_PB_PAGE_SIZE_VAL];
    uint8_t                  playback_selected;
    bool                     in_playback_page;
    bool                     in_fullscreen_play;
    bool                     pb_filter_open;
    uint8_t                  pb_filter_focus; /* 0..7 筛选浮层字段焦点 */
    bool                     pb_filter_lock;
} bs_state_t;

void bs_state_init(bs_state_t * st, const ui_app_args_t * args);
void bs_declination_from_deg(bs_declination_state_t * dec, float deg, bool update_committed);
float bs_declination_to_deg(const bs_declination_state_t * dec);
bs_reticle_gun_t * bs_reticle_cur_gun(bs_reticle_state_t * r);
const bs_reticle_gun_t * bs_reticle_cur_gun_const(const bs_reticle_state_t * r);
bs_reticle_dist_t * bs_reticle_find_dist(bs_reticle_gun_t * gun, uint8_t tag_idx);
int bs_state_step_int(int cur, int delta, int min_v, int max_v, bool wrap);
uint32_t bs_state_step_exposure_us(uint32_t cur_us, int delta, uint32_t min_us, uint32_t max_us);
const char * bs_pseudo_color_key(uint8_t mode);
const char * bs_nuc_mode_key(uint8_t mode);
uint8_t bs_nuc_mode_step(uint8_t mode, int delta);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_STATE_H */

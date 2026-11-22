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
#define BS_RETICLE_STYLE_MAX      255U
#define BS_RETICLE_COLOR_MAX      255U
#define BS_SELF_TEST_ITEMS        UI_IPC_SELF_TEST_ITEM_NUM

typedef struct {
    int16_t abs_x;
    int16_t abs_y;
    int16_t rel_x;
    int16_t rel_y;
} bs_reticle_zero_t;

typedef struct {
    uint8_t           tag_idx; /* 0-based 协议距离身份下标 */
    uint16_t          dist;
    bs_reticle_zero_t zero;
} bs_reticle_dist_t;

typedef struct {
    uint8_t           style;       /* 1-based */
    uint8_t           color;       /* 1-based */
    uint8_t           default_idx; /* 0-based 默认/优先距离下标 */
    uint8_t           count;
    bs_reticle_dist_t items[BS_RETICLE_MAX_DIST_ITEMS];
} bs_reticle_gun_t;

typedef struct {
    uint8_t          gun_count;
    uint8_t          style_count;
    uint8_t          color_count;
    bool             visible;
    bool             rotate;
    bool             ballistic;
    uint8_t          cur_gun;     /* 0-based */
    uint8_t          default_gun; /* 0-based */
    bs_reticle_gun_t guns[BS_RETICLE_GUN_COUNT];

    /* 交互状态机（原分散于 11 个 extern 全局变量，现统一收拢） */
    bool    opened;
    bool    dirty;
    uint8_t dist_page;
    uint8_t active_dist_tag;
    uint8_t pending_mark_op;  /* 0xFF=无 0=查询 1=切枪 2=重置 */
    uint8_t pending_dist_op;  /* 0xFF=无 0=查询 1=新增 2=删除 3=修改 */
    bool    wait_l3_after_query;
    uint8_t save_pending;     /* 0=无 1=保存行 2=退出保存 */
} bs_reticle_state_t;

typedef struct {
    int   sign;            /* '+' / '-' */
    int   hundreds;
    int   tens;
    int   ones;
    int   tenths;
    int   hundredths;
    float committed_deg;   /* 已提交/初始值（用于 Cancel/ESC 真正还原！） */
    float editing_deg;     /* 编辑中草稿值 */
} bs_declination_state_t;

typedef struct {
    ui_app_args_t          args;
    ui_ipc_resource_paths_t resources;
    ui_datetime_t          now;
    ui_datetime_t          edit_dt;

    /* 视频 / 图像 / OSD / 设备开关 */
    int     brightness;    /* 0..10 */
    int     contrast;      /* 0..10 */
    int     sharpness;     /* 0..10 */
    uint8_t pseudo_color;  /* 0..7 */
    bool    extend_on;
    bool    pip_on;
    bool    wifi_on;
    bool    bluetooth_on;
    bool    tilt_on;
    bool    compass_on;
    bool    status_bar_on;
    bool    freeze_on;
    bool    rangefinder_on;
    bool    range_continuous_on;
    bool    osd_all_on;
    bool    osd_datetime_on;
    float   zoom_value;
    uint8_t zoom_precision;
    bool    recording_visible;

    /* 用户配置 */
    bool    standby_on;
    int     standby_min;      /* 1, 5..60 */
    uint8_t distance_unit;    /* 0=M, 1=Y */
    bool    mic_on;
    bool    rav_on;
    uint8_t battery_level_mode;

    /* 坏点 / 热像素 */
    uint32_t bad_pixel_count;
    uint32_t bad_pixel_min;
    uint32_t bad_pixel_threshold;
    uint32_t bad_pixel_max;
    uint32_t hot_pixel_correction;

    /* 罗盘校准与磁偏角 */
    uint8_t                compass_calib_step; /* 0=未开始 1=校准中 2=待保存确认 */
    bs_declination_state_t declination;

    /* 系统信息框缓存 */
    char info_ssid[256];
    char info_password[256];
    char info_video_url[256];
    char info_version[256];
    bool info_has_wifi;

    /* 自检状态缓存（支持语言切换重译） */
    uint8_t self_test_items[BS_SELF_TEST_ITEMS];

    /* 分划板叠加层显隐缓存与回放占用标记 */
    uint8_t reticle_overlay_state[UI_MAX_DIVIDING_PLATES_NUM];
    bool    in_playback_page;

    /* 子域状态 */
    bs_reticle_state_t       reticle;
    ui_media_browser_state_t playback;
    uint8_t                  playback_pending_focus;
    char                     playback_files[UI_MAX_MEDIA_FILE_NUM_ONE_PAGE][UI_IPC_FILENAME_MAX];
    bool                     playback_page_active;
} bs_state_t;

void bs_state_init(bs_state_t * st, const ui_app_args_t * args);
void bs_declination_from_deg(bs_declination_state_t * dec, float deg, bool update_committed);
float bs_declination_to_deg(const bs_declination_state_t * dec);
bs_reticle_gun_t * bs_reticle_cur_gun(bs_reticle_state_t * r);
const bs_reticle_gun_t * bs_reticle_cur_gun_const(const bs_reticle_state_t * r);
bs_reticle_dist_t * bs_reticle_find_dist(bs_reticle_gun_t * gun, uint8_t tag_idx);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_STATE_H */

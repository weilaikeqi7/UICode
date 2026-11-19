#ifndef ZKSL_75_6LC_APP_STATE_H
#define ZKSL_75_6LC_APP_STATE_H

#include "ui/core/roe_types.h"
#include "ui/ipc/protocol/protocol.h"

/*
 * 资源路径（3.1.2 通知下发）：
 * 属于「设备下发的运行期信息」，不归某个页面所有，因此放在共享状态里。
 * thumbnail 等字段是相对 album 的子路径。
 */
#define APP_PATH_MAX 256

typedef struct {
    char album[APP_PATH_MAX];
    char thumbnail[APP_PATH_MAX]; /* 相对于 album */
    char reticle[APP_PATH_MAX];
    char translate[APP_PATH_MAX];
} app_resource_paths_t;

/* 带标签的取值项（如距离单位、语言）：labels[] 为各选项文案，index 为当前项。
 * 容量与 LANGUAGE_MANAGER_MAX_PACKS(16) 对齐，避免扩展语言包超过 10 个时越界。 */
#define APP_ITEM_MAX_LABELS 16

typedef struct {
    const char * labels[APP_ITEM_MAX_LABELS];
    int count;
    int index;
} app_item_t;

/* 磁偏角：符号 + 三位整数 + 两位小数（ddd.dd）。 */
typedef struct {
    int sign;              /* '+' / '-' */
    int deg_hundreds;      /* 百位 */
    int deg_tens;          /* 十位 */
    int deg_ones;          /* 个位 */
    int frac_tenths;       /* 十分位 */
    int frac_hundredths;   /* 百分位 */
    float value_deg;       /* 换算得到的十进制角度 */
} app_magnetic_t;

typedef struct {
    ROE_S16 year;
    ROE_S8 month;
    ROE_S8 day;
} app_date_t;

typedef struct {
    ROE_S8 hour;
    ROE_S8 min;
    ROE_S8 sec;
} app_time_t;

typedef struct {
    ROE_FLOAT zoomValue;
    ROE_U8 precision;
} app_zoom_t;

typedef struct {
    ROE_S8 all;
    ROE_S8 datetime;
} app_osd_t;

typedef struct {
    ROE_S8 wifi;
    ROE_S8 bluetooth;
    ROE_S8 sle;
} app_device_switch_t;

typedef struct {
    ROE_U8 showDateTime;
    ROE_U16 standbyTimeout;
    ROE_U16 shutdownTimeout;
    ROE_U8 distanceUnit;
} app_user_common_config_t;

typedef struct {
    ROE_U8 burstCount;
    ROE_U16 maxRecordDuration;
    ROE_U8 recoilPreRecordSwitch;
    ROE_U16 recoilPreRecordDuration;
    ROE_U8 micSwitch;
} app_user_media_config_t;

typedef struct {
    app_zoom_t zoom;
    app_osd_t osd;
    app_device_switch_t device_switch;
    ROE_U8 freeze_on;
    ROE_U8 rangefinder_on;
    ROE_U8 mode;
    ROE_U8 tilt;
    ROE_U8 compass;
} app_video_state_t;

typedef struct {
    int brightness;
    int contrast;
    int sharpness;
    ROE_U8 standby_switch;
    int standby_time_min;
    app_item_t distance_unit_item;
    app_item_t language_item;
} app_ui_cache_t;

typedef struct {
    ROE_U32 bpnum;
    ROE_U32 threshold_min;
    ROE_U32 threshold;
    ROE_U32 threshold_max;
} app_badpoint_t;

typedef struct {
    app_magnetic_t mag_state;
    app_date_t date_state;
    app_time_t time_state;
    app_video_state_t video;
    app_user_common_config_t user_common;
    app_user_media_config_t user_media;
    app_ui_cache_t ui;
    app_badpoint_t bad_point;
    ROE_U8 reticle_state[UI_MAX_DIVIDING_PLATES_NUM];
    ROE_U8 play_page_flag;
    app_resource_paths_t resources; /* 相册 / 缩略图 / 分划板 / 翻译路径 */
} app_state_t;

extern app_state_t g_app;

void app_state_init_defaults(void);
#endif

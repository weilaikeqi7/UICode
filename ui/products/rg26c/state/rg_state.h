/*
 * RG26C 产品层（Layer 4）——全局业务状态唯一真源。
 * rg_state_t 汇集菜单导航、11 个功能域参数、弹窗/自检/回放等全部纯数据状态，
 * 本身不含任何 LVGL 对象指针：features/ 控制器负责写状态并驱动 views/ 刷新，
 * views/ 只读状态渲染，ipc/ 桥接层把 9341 协议通知落到这里。
 * 字段默认值与老工程保持一致（见 rg_state.c 的 rg_state_init）。
 */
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

#define RG_SELF_TEST_ITEMS   7U  /* 自检项：可见光/红外/存储卡/WIFI/测距机/罗盘/卫星 */
#define RG_MAX_TOP_ICONS     12U /* 顶层功能域上限（含 RETURN，外设裁剪后实际更少） */
#define RG_MAX_SUBMENU_ROWS  8U  /* 二级子菜单行池容量（设置域 8 行最多） */
#define RG_BADPIXEL_ROWS     6U  /* 坏点 L3 面板行数：row0 只读数量 + 1..5 可操作 */
#define RG_PB_THUMB_MAX_ROWS 12U /* 缩略图视图每页 4x3=12 条 */
#define RG_PB_TABLE_MAX_ROWS 10U /* 表格视图每页 10 条 */
#define RG_PB_MAX_ROWS       12U /* 单页文件名缓存上限（取两种视图较大者） */

/* 顶层菜单功能域固定 ID（与老工程 current_menu_state 完全一致） */
/* 6/8 等编号空缺是历史遗留，切勿重新排号——IPC 与视图均按此 ID 分支 */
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

/* 菜单行两态：NAV=上下键移动行焦点；SELECT=焦点组只含当前行，
 * 上下键改为调值（由 bind_submenu_focus(single_selected) 实现）。 */
typedef enum {
    RG_ITEM_NAV_STATE    = 0,
    RG_ITEM_SELECT_STATE = 1,
} rg_item_edit_state_t;

/* 菜单内确认/信息弹窗（window_box，对应原工程 ui_window）状态机：
 * *_ASK 询问 → *_RUN 执行中（等 IPC 响应）→ *_END 结果展示；
 * COMPASS_CALIB_RUN 期间还会被校准得分通知反复刷新进度。 */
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
#define RG_DLG_LAYER_SELFTEST      (1U << 0)
#define RG_DLG_LAYER_SHUTDOWN      (1U << 1)
#define RG_DLG_LAYER_RANGE_TIP     (1U << 2)
#define RG_DLG_LAYER_SHUTTING_DOWN (1U << 3)

typedef struct {
    ui_app_args_t args;
    ui_datetime_t now;
    int32_t       canvas_w;
    int32_t       canvas_h;
    int32_t       content_h;
    bool          framed_mode; /* true 当且仅当 960x720 */

    /* 外设能力（由 MSG_4_NOTIFY_DEVICE_ABILITY 动态配置） */
    bool has_mcf;
    bool has_gnss;
    bool has_compass;
    bool has_pantilt;

    /* 菜单导航状态 */
    /* L1 环形顶层 → L2 子菜单 → L3 坏点面板。
     * top_domains 是按外设能力裁剪后的有序功能域表，RETURN 恒为末槽；
     * submenu_count 含末尾"返回"行；current_menu_state==NONE 表示停留在 L1。 */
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
    uint8_t       lang_idx;    /* 当前生效语言包 lang_id（动态支持 0..255） */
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
    bool           shutdown_over_range_tip; /* true=关机确认压在测距提示之上，false=测距提示在之上 */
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
    bool    recording_active; /* 未启用历史预留字段 */

    /* 回放与缩略图路径状态 */
    /* thumb_path 由 album+子目录拼接（见 set_thumbnail_dir），
     * playback 为 kit 层分页纯函数状态机（pending_req 在响应到达时消费复位）。 */
    char                     album_path[256];
    char                     thumb_path[520];
    ui_media_browser_state_t playback;
    char                     playback_files[RG_PB_MAX_ROWS][64];
    uint8_t                  pb_focus_index;
    uint8_t                  pb_item_state; /* 0=NAVIGATION, 1=SELECT */
    uint8_t                  pb_req_type;   /* 未启用历史预留字段（分页请求态现由 playback.pending_req 维护） */
    bool                     pb_delete_confirm_open;
    uint8_t                  pb_delete_btn_index; /* 0=确定, 1=取消 */
    char                     pb_delete_target[64];
    bool                     in_playback_list;
    bool                     in_video_play;
} rg_state_t;

void rg_state_init(rg_state_t * st, const ui_app_args_t * args);
/* 外设能力变化后重建顶层功能域表（顺序固定，RETURN 收尾），并收敛越界槽位 */
void rg_state_rebuild_top_domains(rg_state_t * st);
/* 拼接相册与缩略图子目录到 thumb_path；仅做纯路径拼接，不自动补 "A:" 盘符 */
void rg_state_set_thumbnail_dir(rg_state_t * st, const char * album, const char * sub_thumb);
/* 磁偏角 total 以 0.01° 为单位拆成整数/小数两段文本（供罗盘子菜单两行显示） */
void rg_state_format_declination(int32_t total,
                                 char * int_buf, size_t int_cap,
                                 char * frac_buf, size_t frac_cap);
/* 十进制度 → 度分秒字符串（秒保留 2 位小数），is_lon 决定 E/W 或 N/S */
void rg_state_coord_to_dms(float coord, bool is_lon, char * out, size_t cap);
/* 返回纯文件名（不含目录与盘符）：external_power==1 返回 "bty-0.png"（外电）；
 * 否则按 0..100 反向分档映射 "bty-10.png"（<10%）到 "bty-1.png"（90..100% 满电） */
const char * rg_battery_icon_for_percent(uint8_t external_power, uint8_t percent);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_STATE_H */

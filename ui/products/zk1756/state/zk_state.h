/*
 * zk1756 应用状态定义（产品层唯一业务数据真源）。
 *
 * zk_state_t 汇总所有 UI 可见业务数据：视频/图像参数、设备开关、用户配置、
 * 坏点校准、罗盘/磁偏角、系统信息缓存，以及分划板(reticle)与回放(playback)
 * 两个子域状态。数据流：ipc/zk_ipc_bridge.c 收到 9341 响应/通知后写入本结构，
 * features/ 各控制器读写本结构做业务决策，views/ 只读本结构渲染界面。
 * 本文件为纯数据定义 + 少量纯函数，不含 LVGL 依赖。
 */
#ifndef ZK1756_STATE_H
#define ZK1756_STATE_H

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

/* 协议容量上限：20 把枪 x 每枪 20 条距离档，与 9341 分划板协议字段一致 */
#define ZK_RETICLE_GUN_COUNT      20U
#define ZK_RETICLE_MAX_DIST_ITEMS 20U
#define ZK_RETICLE_STYLE_MAX      255U
#define ZK_RETICLE_COLOR_MAX      255U
#define ZK_SELF_TEST_ITEMS        UI_IPC_SELF_TEST_ITEM_NUM
/* 自检页展示项数：隐藏可见光(0)与卫星定位(6)，只展示协议下标 1..5 */
#define ZK_SELF_TEST_VISIBLE_ITEMS 5U
/* 伪彩模式上限：现有 8 色 + 彩虹，共 9 色（实际可用数量由主控 pseudoColorCount 决定） */
#define ZK_PSEUDO_COLOR_MAX 9U
#define ZK_IMAGE_SCENE_MAX 4U

/* 单个距离档的校枪归零偏移：abs=绝对坐标偏移，rel=相对默认档的偏移（像素） */
typedef struct {
    int16_t abs_x;
    int16_t abs_y;
    int16_t rel_x;
    int16_t rel_y;
} zk_reticle_zero_t;

typedef struct {
    uint8_t           tag_idx; /* 0-based 协议距离身份下标 */
    uint16_t          dist;
    zk_reticle_zero_t zero;
} zk_reticle_dist_t;

typedef struct {
    uint8_t           style;       /* 1-based */
    uint8_t           color;       /* 1-based */
    uint8_t           default_idx; /* 0-based 默认/优先距离下标 */
    uint8_t           count;
    zk_reticle_dist_t items[ZK_RETICLE_MAX_DIST_ITEMS];
} zk_reticle_gun_t;

/*
 * 分划板子域状态： guns[] 为持久化模型（由 IPC 查询/保存同步），
 * 下半部分为面板交互状态机（opened/dirty/pending_*），详见 features/reticle_ctrl.c。
 */
typedef struct {
    uint8_t          gun_count;
    uint8_t          style_count;
    uint8_t          color_count;
    bool             visible;
    bool             rotate;
    bool             ballistic;
    uint8_t          cur_gun;     /* 0-based */
    uint8_t          default_gun; /* 0-based */
    zk_reticle_gun_t guns[ZK_RETICLE_GUN_COUNT];

    /* 交互状态机（原分散于 11 个 extern 全局变量，现统一收拢） */
    bool    opened;
    bool    dirty;
    uint8_t dist_page;
    uint8_t active_dist_tag;
    uint8_t pending_mark_op;  /* 0xFF=无 0=查询 1=切枪 2=重置 */
    uint8_t pending_dist_op;  /* 0xFF=无 0=查询 1=新增 2=删除 3=修改 */
    bool    wait_l3_after_query;
    uint8_t save_pending;     /* 0=无 1=保存行 2=退出保存 */
} zk_reticle_state_t;

/*
 * 磁偏角编辑状态：按 符号/百/十/个/十分/百分 六位逐位编辑（面板无小数键盘），
 * 6 位独立模 10 步进，未在 UI 侧钳位到 [-180, 180]（由协议/主控侧校验）；
 * committed_deg 与 editing_deg 分离，保证 ESC 取消能还原到进入编辑前的值。
 */
typedef struct {
    int   sign;            /* '+' / '-' */
    int   hundreds;
    int   tens;
    int   ones;
    int   tenths;
    int   hundredths;
    float committed_deg;   /* 已提交/初始值（用于 Cancel/ESC 真正还原！） */
    float editing_deg;     /* 编辑中草稿值 */
} zk_declination_state_t;

/* 产品全局状态聚合体：由 product_descriptor.c 持有唯一实例，指针贯穿桥/控制器/视图 */
typedef struct {
    ui_app_args_t          args;
    ui_ipc_resource_paths_t resources;
    ui_datetime_t          now;
    ui_datetime_t          edit_dt;

    /* 视频 / 图像 / OSD / 设备开关 */
    int     brightness;    /* 0..10 */
    int     contrast;      /* 0..10 */
    int     sharpness;     /* 0..10 */
    uint8_t pseudo_color;  /* 0..8 */
    uint8_t pseudo_color_count; /* 1..9，默认 9，受主控 GET_VIDEO_INPUT_INFRARED_PARA 回包约束 */
    uint8_t ir_scenario;   /* 图像模式：0=柔和，1=锐利，2=H，3=R（红外场景协议） */
    uint8_t ir_scenario_count; /* 1..ZK_IMAGE_SCENE_MAX，主控回包返回的观测场景数量 */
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
    int     standby_min;      /* 协议回填支持 1..60 任意整数；UI 步进序列为 1, 5, 10..60 */
    uint8_t distance_unit;    /* 0=M, 1=Y */
    bool    mic_on;
    bool    rav_on;
    uint8_t battery_level_mode; /* 预留字段，当前 UI 侧未消费 */

    /* 坏点 / 热像素 */
    uint32_t bad_pixel_count;
    uint32_t bad_pixel_min;
    uint32_t bad_pixel_threshold;
    uint32_t bad_pixel_max;
    uint32_t hot_pixel_correction;

    /* 罗盘校准与磁偏角 */
    uint8_t                compass_calib_step; /* 0=未开始 1=校准中 2=待保存确认 */
    zk_declination_state_t declination;

    /* 系统信息框缓存 */
    char info_ssid[256];
    char info_password[256];
    char info_video_url[256];
    char info_version[256];
    bool info_has_wifi;

    /* 自检状态缓存（支持语言切换重译） */
    uint8_t self_test_items[ZK_SELF_TEST_ITEMS];
    uint8_t active_ext_dialog; /* 0=无, 1=正在关机, 2=关机确认, 4=测距未打开 */

    /* 分划板叠加层显隐缓存与回放占用标记（与 playback_page_active 同步维护） */
    uint8_t reticle_overlay_state[UI_MAX_DIVIDING_PLATES_NUM];
    bool    in_playback_page; /* 供 zk_ipc_bridge 判断是否在回放页以避让分划叠加层，与 playback_page_active 同步维护 */

    /* 子域状态 */
    zk_reticle_state_t       reticle;
    ui_media_browser_state_t playback;
    uint8_t                  playback_pending_focus;
    char                     playback_files[UI_MAX_MEDIA_FILE_NUM_ONE_PAGE][UI_IPC_FILENAME_MAX];
    bool                     playback_page_active; /* 供 playback_ctrl 过滤后台列表响应及 sim 断言，与 in_playback_page 同步维护 */
    bool                     playback_delete_confirm_open;
    char                     playback_delete_target[UI_IPC_FILENAME_MAX];
} zk_state_t;

typedef enum {
    ZK_EXT_DLG_NONE          = 0,
    ZK_EXT_DLG_SHUTTING_DOWN = 1,
    ZK_EXT_DLG_POWER_OFF     = 2,
    ZK_EXT_DLG_LRF_NOT_OPEN  = 4,
} zk_ext_dialog_t;

/* 自检页展示项在协议 7 项中的下标：红外/存储卡/WIFI/测距/罗盘 */
extern const uint8_t zk_self_test_visible_idx[ZK_SELF_TEST_VISIBLE_ITEMS];
/* 初始化 state 为出厂默认值（IPC 配置到达前的兜底显示），并拷贝启动参数 */
void zk_state_init(zk_state_t * st, const ui_app_args_t * args);
/* 角度 -> 六位逐位编辑表示；update_committed=true 同时刷新“已提交值”基准 */
void zk_declination_from_deg(zk_declination_state_t * dec, float deg, bool update_committed);
/* 六位逐位表示 -> 角度（取编辑中草稿位，不含 committed） */
float zk_declination_to_deg(const zk_declination_state_t * dec);
/* 取当前枪模型（cur_gun 越界时钳位到 0 号枪，保证永不返回野指针） */
zk_reticle_gun_t * zk_reticle_cur_gun(zk_reticle_state_t * r);
const zk_reticle_gun_t * zk_reticle_cur_gun_const(const zk_reticle_state_t * r);
/* 按协议距离身份下标 tag_idx 在枪内查距离档；未命中返回 NULL */
zk_reticle_dist_t * zk_reticle_find_dist(zk_reticle_gun_t * gun, uint8_t tag_idx);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_STATE_H */

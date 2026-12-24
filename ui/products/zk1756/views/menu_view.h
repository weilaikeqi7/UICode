/*
 * menu_view.h —— ZK1756 四级层叠菜单视图（L1 主菜单 → L2 子菜单 → L3 面板 → L4 校准）。
 *
 * 呈现内容：22 项顶层菜单（3 页窗口，每页 8 行）及 LRF/伪彩/待机/罗盘校准/设置/
 *           分划板/坏点修复等全部子层的 LVGL 对象句柄。
 * 交互关系：被动视图 —— 层显隐与焦点导航由 features/menu_nav.c 驱动，
 *           各 feature 控制器（video_ctrl / settings_ctrl / reticle_ctrl /
 *           compass_badpixel_ctrl）操作句柄完成业务刷新；
 *           IPC 通知经 ipc/zk_ipc_bridge.c 刷新动态行（LRF/伪彩等）。
 * 生命周期：zk_views_init 时一次性预建全部层（默认隐藏），
 *           对象挂 main_screen 子树，随主屏销毁，无独立 deinit。
 *
 * 文案约定：*_src 缓冲保存语义 key，视图统一经 ui_i18n_text(key) 取词，
 *           语言切换 relocalize 时用 key 重译，避免"译文再翻译"。
 */
#ifndef ZK1756_MENU_VIEW_H
#define ZK1756_MENU_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/products/zk1756/views/attitude_view.h"
#include "ui/products/zk1756/views/components.h"
#include "ui/products/zk1756/views/dialogs_view.h"
#include "ui/products/zk1756/views/layout_metrics.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    /* Window 0 (Page 1: 0..7) */
    ZK_TOP_LRF = 0,
    ZK_TOP_IMAGE_MODE,
    ZK_TOP_IMAGE_SCENE,
    ZK_TOP_BRIGHTNESS,
    ZK_TOP_CONTRAST,
    ZK_TOP_SHARPNESS,
    ZK_TOP_EXTEND,
    ZK_TOP_PIP,
    /* Window 1 (Page 2: 8..15) */
    ZK_TOP_WIFI,
    ZK_TOP_BLUETOOTH,
    ZK_TOP_TILT,
    ZK_TOP_COMPASS,
    ZK_TOP_RETICLE,
    ZK_TOP_BALLISTIC,
    ZK_TOP_MIC,
    ZK_TOP_RAV,
    /* Window 2 (Page 3: 16..21) */
    ZK_TOP_STANDBY,
    ZK_TOP_COMPASS_CALIB,
    ZK_TOP_DEAD_PIXEL,
    ZK_TOP_STATUS_BAR,
    ZK_TOP_PLAYBACK,
    ZK_TOP_SETTING,
    ZK_TOP_COUNT = ZK_MENU_TOP_ROW_COUNT
} zk_top_row_id_t;

typedef struct {
    lv_obj_t * main_screen;

    /* ---- 一级主菜单 (L1: 22 行 / 3 窗口) ---- */
    /* 3 个分页窗口同一时刻至多一个可见；top_roots 按枚举索引供焦点组绑定 */
    lv_obj_t * l1_container;
    lv_obj_t * l1_title;
    char       l1_title_src[64];
    lv_obj_t * l1_rows_box;
    lv_obj_t * l1_windows[3];
    lv_obj_t * top_roots[ZK_TOP_COUNT];

    zk_row_label_t  row_lrf;
    char            lrf_item_src[32];
    zk_row_label_t  row_image_mode;
    char            image_mode_item_src[32];
    zk_row_label_t  row_image_scene;
    char            image_scene_item_src[32];
    zk_row_label_t  row_brightness;
    zk_row_label_t  row_contrast;
    zk_row_label_t  row_sharpness;
    zk_row_switch_t row_extend;
    zk_row_switch_t row_pip;

    zk_row_switch_t row_wifi;
    zk_row_switch_t row_bluetooth;
    zk_row_switch_t row_tilt;
    zk_row_switch_t row_compass;
    zk_row_enter_t  row_reticle;
    zk_row_switch_t row_ballistic;
    zk_row_switch_t row_mic;

    zk_row_switch_t row_rav;
    zk_row_enter_t  row_standby;
    zk_row_enter_t  row_compass_calib;
    zk_row_enter_t  row_dead_pixel;
    zk_row_switch_t row_status_bar;
    zk_row_enter_t  row_playback;
    zk_row_enter_t  row_setting;

    /* ---- 二级 LRF (L2) ---- */
    lv_obj_t *      lrf_container;
    lv_obj_t *      lrf_title;
    char            lrf_title_src[64];
    lv_obj_t *      lrf_rows_box;
    zk_row_switch_t lrf_switch;
    zk_row_label_t  lrf_single;
    zk_row_switch_t lrf_continuous;
    zk_row_label_t  lrf_unit;
    zk_row_label_t  lrf_return;

    /* ---- 二级 伪彩模式 (L2: 9 模式 + Return) ---- */
    lv_obj_t *    image_mode_box;
    zk_row_item_t image_mode_rows[ZK_PSEUDO_COLOR_MAX + 1U];

    /* ---- 二级 待机定时 (L2) ---- */
    lv_obj_t *      standby_box;
    zk_row_switch_t standby_switch;
    zk_row_item1_t  standby_time;
    zk_row_item_t   standby_return;

    /* ---- 二级 罗盘校准 (L2) ---- */
    lv_obj_t *    compass_calib_box;
    zk_row_item_t compass_start;
    zk_row_item_t compass_declination;
    zk_row_item_t compass_return;

    /* ---- 二级 设置 (L2: 6 项，对应 setitem*.png 图标号顺序 1/2/3/4/6/5) ---- */
    lv_obj_t *     settings_container;
    lv_obj_t *     settings_title;
    char           settings_title_src[64];
    lv_obj_t *     settings_rows_box;
    zk_row_label_t settings_date;
    zk_row_label_t settings_time;
    zk_row_label_t settings_language;
    zk_row_enter_t settings_factory_reset;
    zk_row_enter_t settings_format_sd;
    zk_row_enter_t settings_system_info;

    /* ---- 二级 分划板 (L2: 8 固定行 + 20 预建距离槽) ---- */
    /* 距离槽预建后只做显隐/改文本，翻页与增删距离零动态分配 */
    lv_obj_t *      reticle_container;
    lv_obj_t *      reticle_title;
    char            reticle_title_src[64];
    lv_obj_t *      reticle_rows_box;
    zk_row_switch_t reticle_visible;
    zk_row_switch_t reticle_rotate;
    zk_row_label_t  reticle_profile;
    zk_row_label_t  reticle_style;
    zk_row_label_t  reticle_color;
    zk_row_label_t  reticle_reset;
    zk_row_enter_t  reticle_add_dist;
    zk_row_label_t  reticle_save;
    zk_dist_row_t   reticle_dist_rows[ZK_RETICLE_MAX_DIST_ITEMS];

    /* ---- 二级 坏点修复入口 (L2) ---- */
    lv_obj_t *    bad_pixel_menu_box;
    zk_row_item_t bad_pixel_repair_row;
    zk_row_item_t hot_pixel_repair_row;
    zk_row_item_t bad_pixel_menu_return;

    /* ---- 三级 分划板距离操作 (L3) ---- */
    lv_obj_t *     distance_container;
    lv_obj_t *     distance_title;
    char           distance_title_src[64];
    lv_obj_t *     distance_rows_box;
    zk_row_enter_t dist_calibration;
    zk_row_label_t dist_set_primary;
    zk_row_enter_t dist_modify;
    zk_row_label_t dist_delete;

    /* ---- 三级 坏点修复面板 (L3) ---- */
    lv_obj_t *  bad_pixel_panel;
    zk_mc_row_t bp_count;
    zk_mc_row_t bp_threshold;
    zk_mc_row_t bp_clear;
    zk_mc_row_t bp_restore;
    zk_mc_row_t bp_save;
    zk_mc_row_t bp_return;

    /* ---- 三级 热像素修复面板 (L3) ---- */
    lv_obj_t *  hot_pixel_panel;
    zk_mc_row_t hp_correction;
    zk_mc_row_t hp_clear;
    zk_mc_row_t hp_restore;
    zk_mc_row_t hp_save;
    zk_mc_row_t hp_return;

    /* ---- 四级 分划板校准 (L4) ---- */
    lv_obj_t *      calibration_container;
    lv_obj_t *      calibration_title;
    char            calibration_title_src[64];
    lv_obj_t *      calibration_rows_box;
    zk_row_label_t  cal_zero_x;
    zk_row_label_t  cal_zero_y;
    zk_row_label_t  cal_zero_clear;
    zk_row_label_t  cal_digital_zoom;
    zk_row_switch_t cal_freeze;
} zk_menu_view_t;

void zk_menu_view_init(zk_menu_view_t * v, lv_obj_t * main_screen, const zk_state_t * st);
void zk_menu_view_relocalize(zk_menu_view_t * v, const zk_state_t * st);

/* 设置标题：先把语义 key 存入 src_buf（供重译），再按当前语言取词显示 */
void zk_menu_view_set_title(lv_obj_t * title_lbl, char * src_buf, size_t buf_sz, const char * title_key);
/* 刷新顶层动态行文案：处理 ZK_TOP_LRF / ZK_TOP_IMAGE_MODE / ZK_TOP_IMAGE_SCENE，
 * 同时缓存语义 key 供语言切换时重译 */
void zk_menu_view_set_top_item(zk_menu_view_t * v, zk_top_row_id_t id, const char * value_key);
/* 按主控回包 pseudoColorCount（1..ZK_PSEUDO_COLOR_MAX）显隐伪彩子菜单行 */
void zk_menu_view_set_pseudo_color_count(zk_menu_view_t * v, uint8_t count);
/* 待机分钟数文案：经 i18n 复数规则格式化（1 minute / n minutes） */
void zk_menu_view_refresh_standby_minutes(const zk_menu_view_t * v, int minutes);
/* 设置二级菜单中日期与时间两行的右侧值文本同步（供初值、每秒时钟与编辑器确认使用） */
void zk_menu_view_set_datetime(zk_menu_view_t * v, const ui_datetime_t * dt);
/* 任一分页窗口可见即视为顶层菜单打开（供姿态刻度避让等判断） */
bool zk_menu_view_is_top_open(const zk_menu_view_t * v);

/* 层叠布局核心：L1 固定左侧，L2/L3/L4 可见层依次右排，弹框跟随最右层；
 * 由控制器在每次层显隐变化后调用（zk_menu_relayout） */
void zk_menu_layout_apply(zk_menu_view_t * v,
                          zk_dialogs_view_t * dlgs,
                          zk_attitude_view_t * att,
                          const zk_state_t * st);

/* 伪彩模式号(0..8) → 稳定语义 key，越界回落首项 */
const char * zk_pseudo_color_key(uint8_t mode);
/* 图像模式号(0..3) → 稳定语义 key，越界回落柔和 */
const char * zk_image_scene_key(uint8_t mode);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_MENU_VIEW_H */

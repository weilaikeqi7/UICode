#ifndef BS7535_MENU_VIEW_H
#define BS7535_MENU_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/attitude_view.h"
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/views/dialogs_view.h"
#include "ui/products/bs7535/views/layout_metrics.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    /* Window 0 (Page 1: 0..6) */
    BS_TOP_LRF = 0,
    BS_TOP_IMAGE_MODE,
    BS_TOP_BRIGHTNESS,
    BS_TOP_CONTRAST,
    BS_TOP_SHARPNESS,
    BS_TOP_EXTEND,
    BS_TOP_PIP,
    /* Window 1 (Page 2: 7..13) */
    BS_TOP_WIFI,
    BS_TOP_BLUETOOTH,
    BS_TOP_TILT,
    BS_TOP_COMPASS,
    BS_TOP_RETICLE,
    BS_TOP_BALLISTIC,
    BS_TOP_MIC,
    /* Window 2 (Page 3: 14..20) */
    BS_TOP_RAV,
    BS_TOP_STANDBY,
    BS_TOP_COMPASS_CALIB,
    BS_TOP_DEAD_PIXEL,
    BS_TOP_STATUS_BAR,
    BS_TOP_PLAYBACK,
    BS_TOP_SETTING,
    BS_TOP_COUNT = BS_MENU_TOP_ROW_COUNT
} bs_top_row_id_t;

typedef struct {
    lv_obj_t * main_screen;

    /* ---- 一级主菜单 (L1: 21 行 / 3 窗口) ---- */
    lv_obj_t * l1_container;
    lv_obj_t * l1_title;
    char       l1_title_src[64];
    lv_obj_t * l1_rows_box;
    lv_obj_t * l1_windows[3];
    lv_obj_t * top_roots[BS_TOP_COUNT];

    bs_row_label_t  row_lrf;
    char            lrf_item_src[32];
    bs_row_label_t  row_image_mode;
    char            image_mode_item_src[32];
    bs_row_label_t  row_brightness;
    bs_row_label_t  row_contrast;
    bs_row_label_t  row_sharpness;
    bs_row_switch_t row_extend;
    bs_row_switch_t row_pip;

    bs_row_switch_t row_wifi;
    bs_row_switch_t row_bluetooth;
    bs_row_switch_t row_tilt;
    bs_row_switch_t row_compass;
    bs_row_enter_t  row_reticle;
    bs_row_switch_t row_ballistic;
    bs_row_switch_t row_mic;

    bs_row_switch_t row_rav;
    bs_row_enter_t  row_standby;
    bs_row_enter_t  row_compass_calib;
    bs_row_enter_t  row_dead_pixel;
    bs_row_switch_t row_status_bar;
    bs_row_enter_t  row_playback;
    bs_row_enter_t  row_setting;

    /* ---- 二级 LRF (L2) ---- */
    lv_obj_t *      lrf_container;
    lv_obj_t *      lrf_title;
    char            lrf_title_src[64];
    lv_obj_t *      lrf_rows_box;
    bs_row_switch_t lrf_switch;
    bs_row_label_t  lrf_single;
    bs_row_switch_t lrf_continuous;
    bs_row_label_t  lrf_unit;
    bs_row_label_t  lrf_return;

    /* ---- 二级 伪彩模式 (L2: 8 模式 + Return) ---- */
    lv_obj_t *    image_mode_box;
    bs_row_item_t image_mode_rows[9];

    /* ---- 二级 待机定时 (L2) ---- */
    lv_obj_t *      standby_box;
    bs_row_switch_t standby_switch;
    bs_row_item1_t  standby_time;
    bs_row_item_t   standby_return;

    /* ---- 二级 罗盘校准 (L2) ---- */
    lv_obj_t *    compass_calib_box;
    bs_row_item_t compass_start;
    bs_row_item_t compass_declination;
    bs_row_item_t compass_return;

    /* ---- 二级 设置 (L2: 6 项，顺序 1/2/3/4/6/5) ---- */
    lv_obj_t *     settings_container;
    lv_obj_t *     settings_title;
    char           settings_title_src[64];
    lv_obj_t *     settings_rows_box;
    bs_row_label_t settings_date;
    bs_row_label_t settings_time;
    bs_row_label_t settings_language;
    bs_row_enter_t settings_factory_reset;
    bs_row_enter_t settings_format_sd;
    bs_row_enter_t settings_system_info;

    /* ---- 二级 分划板 (L2: 8 固定行 + 20 预建距离槽) ---- */
    lv_obj_t *      reticle_container;
    lv_obj_t *      reticle_title;
    char            reticle_title_src[64];
    lv_obj_t *      reticle_rows_box;
    bs_row_switch_t reticle_visible;
    bs_row_switch_t reticle_rotate;
    bs_row_label_t  reticle_profile;
    bs_row_label_t  reticle_style;
    bs_row_label_t  reticle_color;
    bs_row_label_t  reticle_reset;
    bs_row_enter_t  reticle_add_dist;
    bs_row_label_t  reticle_save;
    bs_dist_row_t   reticle_dist_rows[BS_RETICLE_MAX_DIST_ITEMS];

    /* ---- 二级 坏点修复入口 (L2) ---- */
    lv_obj_t *    bad_pixel_menu_box;
    bs_row_item_t bad_pixel_repair_row;
    bs_row_item_t hot_pixel_repair_row;
    bs_row_item_t bad_pixel_menu_return;

    /* ---- 三级 分划板距离操作 (L3) ---- */
    lv_obj_t *     distance_container;
    lv_obj_t *     distance_title;
    char           distance_title_src[64];
    lv_obj_t *     distance_rows_box;
    bs_row_enter_t dist_calibration;
    bs_row_label_t dist_set_primary;
    bs_row_enter_t dist_modify;
    bs_row_label_t dist_delete;

    /* ---- 三级 坏点修复面板 (L3) ---- */
    lv_obj_t *  bad_pixel_panel;
    bs_mc_row_t bp_count;
    bs_mc_row_t bp_threshold;
    bs_mc_row_t bp_clear;
    bs_mc_row_t bp_restore;
    bs_mc_row_t bp_save;
    bs_mc_row_t bp_return;

    /* ---- 三级 热像素修复面板 (L3) ---- */
    lv_obj_t *  hot_pixel_panel;
    bs_mc_row_t hp_correction;
    bs_mc_row_t hp_clear;
    bs_mc_row_t hp_restore;
    bs_mc_row_t hp_save;
    bs_mc_row_t hp_return;

    /* ---- 四级 分划板校准 (L4) ---- */
    lv_obj_t *      calibration_container;
    lv_obj_t *      calibration_title;
    char            calibration_title_src[64];
    lv_obj_t *      calibration_rows_box;
    bs_row_label_t  cal_zero_x;
    bs_row_label_t  cal_zero_y;
    bs_row_label_t  cal_zero_clear;
    bs_row_label_t  cal_digital_zoom;
    bs_row_switch_t cal_freeze;
} bs_menu_view_t;

void bs_menu_view_init(bs_menu_view_t * v, lv_obj_t * main_screen, const bs_state_t * st);
void bs_menu_view_relocalize(bs_menu_view_t * v, const bs_state_t * st);

void bs_menu_view_set_title(lv_obj_t * title_lbl, char * src_buf, size_t buf_sz, const char * english_source);
void bs_menu_view_set_top_item(bs_menu_view_t * v, bs_top_row_id_t id, const char * english_source);
void bs_menu_view_refresh_standby_minutes(const bs_menu_view_t * v, int minutes);
bool bs_menu_view_is_top_open(const bs_menu_view_t * v);

void bs_menu_layout_apply(bs_menu_view_t * v,
                          bs_dialogs_view_t * dlgs,
                          bs_attitude_view_t * att,
                          const bs_state_t * st);

const char * bs_pseudo_color_name(uint8_t mode);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_MENU_VIEW_H */

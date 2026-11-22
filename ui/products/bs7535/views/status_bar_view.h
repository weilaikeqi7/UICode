#ifndef BS7535_STATUS_BAR_VIEW_H
#define BS7535_STATUS_BAR_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/bs7535/state/bs_state.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    /* 底部状态栏（挂在 main_screen） */
    lv_obj_t * bar;
    lv_obj_t * items;
    lv_obj_t * sd_item;
    lv_obj_t * sd_icon;
    lv_obj_t * sd_label;
    lv_obj_t * polarity_item;
    lv_obj_t * polarity_icon;
    lv_obj_t * gun_item;
    lv_obj_t * gun_label;
    lv_obj_t * distance_label;
    lv_obj_t * zoom_item;
    lv_obj_t * zoom_icon;
    lv_obj_t * zoom_panel;
    lv_obj_t * zoom_label;
    lv_obj_t * wifi_item;
    lv_obj_t * wifi_icon;

    lv_obj_t * battery_box;
    lv_obj_t * date_item;
    lv_obj_t * date_label;
    lv_obj_t * time_item;
    lv_obj_t * time_label;
    lv_obj_t * battery_icon;

    /* 主屏右上角测距读数框 */
    lv_obj_t * range_readout;
    lv_obj_t * range_label;

    /* OSD-Off 极简屏（原 ui_Temp）及测距读数框 */
    lv_obj_t * osd_off_screen;
    lv_obj_t * osd_off_range_box;
    lv_obj_t * osd_off_range_label;

    /* lv_layer_top() 全局常驻图层（销毁时显式释放，修复历史泄漏） */
    lv_obj_t * reticle_overlay_boxes[UI_MAX_DIVIDING_PLATES_NUM];
    lv_obj_t * reticle_overlay_images[UI_MAX_DIVIDING_PLATES_NUM];
    lv_obj_t * record_indicator;
    lv_obj_t * record_icon;
    lv_obj_t * record_time_box;
    lv_obj_t * record_time_label;
    lv_obj_t * snapshot_image;
} bs_status_bar_view_t;

void bs_status_bar_view_init(bs_status_bar_view_t * v, lv_obj_t * main_screen);
void bs_status_bar_view_deinit(bs_status_bar_view_t * v);

void bs_status_bar_set_polarity(bs_status_bar_view_t * v, uint8_t color_mode);
void bs_status_bar_set_zoom(bs_status_bar_view_t * v, float value, uint8_t decimal_places);
void bs_status_bar_set_wifi(bs_status_bar_view_t * v, bool enabled);
void bs_status_bar_set_battery(bs_status_bar_view_t * v, uint8_t status, uint8_t level_mode, uint8_t percent);
void bs_status_bar_set_sd(bs_status_bar_view_t * v, uint8_t card_state, uint32_t remain_mb);
void bs_status_bar_set_datetime(bs_status_bar_view_t * v, const ui_datetime_t * dt, bool visible);
void bs_status_bar_set_range(bs_status_bar_view_t * v, uint8_t state, float distance_m, uint8_t unit);
void bs_status_bar_update_reticle_summary(bs_status_bar_view_t * v, const bs_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_STATUS_BAR_VIEW_H */

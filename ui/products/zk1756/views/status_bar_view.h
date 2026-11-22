#ifndef ZK1756_STATUS_BAR_VIEW_H
#define ZK1756_STATUS_BAR_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/zk1756/state/zk_state.h"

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
} zk_status_bar_view_t;

void zk_status_bar_view_init(zk_status_bar_view_t * v, lv_obj_t * main_screen);
void zk_status_bar_view_deinit(zk_status_bar_view_t * v);

void zk_status_bar_set_polarity(zk_status_bar_view_t * v, uint8_t color_mode);
void zk_status_bar_set_zoom(zk_status_bar_view_t * v, float value, uint8_t decimal_places);
void zk_status_bar_set_wifi(zk_status_bar_view_t * v, bool enabled);
void zk_status_bar_set_battery(zk_status_bar_view_t * v, uint8_t status, uint8_t level_mode, uint8_t percent);
void zk_status_bar_set_sd(zk_status_bar_view_t * v, uint8_t card_state, uint32_t remain_mb);
void zk_status_bar_set_datetime(zk_status_bar_view_t * v, const ui_datetime_t * dt, bool visible);
void zk_status_bar_set_range(zk_status_bar_view_t * v, uint8_t state, float distance_m, uint8_t unit);
void zk_status_bar_update_reticle_summary(zk_status_bar_view_t * v, const zk_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_STATUS_BAR_VIEW_H */

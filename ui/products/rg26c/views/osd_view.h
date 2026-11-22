#ifndef RG26C_VIEWS_OSD_VIEW_H
#define RG26C_VIEWS_OSD_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/products/rg26c/state/rg_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t * root;
    lv_obj_t * title_label;
    lv_obj_t * dist_label;
    lv_obj_t * alt_row;
    lv_obj_t * alt_title_label;
    lv_obj_t * alt_val_label;
    lv_obj_t * lon_row;
    lv_obj_t * lon_label;
    lv_obj_t * gauss_y_label;
    lv_obj_t * lat_row;
    lv_obj_t * lat_label;
    lv_obj_t * gauss_x_label;
} rg_range_plate_t;

typedef struct {
    lv_obj_t * main_screen;
    lv_obj_t * main_page;

    /* 1. 左上时间与观察模式图标 */
    lv_obj_t * time_box;
    lv_obj_t * time_label;
    lv_obj_t * mode_icon;

    /* 2. 顶部中央罗盘方向与方位角 */
    lv_obj_t * dir_box;
    lv_obj_t * dir_labels[3];
    lv_obj_t * azimuth_box;
    lv_obj_t * azimuth_label;

    /* 3. 右上综合状态栏与双外接电池 */
    lv_obj_t * state_box;
    lv_obj_t * wifi_icon;
    lv_obj_t * zoom_label;
    lv_obj_t * gps_icon;
    lv_obj_t * gps_sat_label;
    lv_obj_t * sd_icon;
    lv_obj_t * sd_pct_label;
    lv_obj_t * battery_icon;

    lv_obj_t * ext_bat1_box;
    lv_obj_t * ext_bat1_icon;
    lv_obj_t * ext_bat2_box;
    lv_obj_t * ext_bat2_icon;

    /* 4. 左上录像、抓拍、测距图标与倒计时 */
    lv_obj_t * record_box; /* on lv_layer_top() */
    lv_obj_t * record_icon;
    lv_obj_t * record_label;
    lv_obj_t * snap_icon;
    lv_obj_t * range_icon;
    lv_obj_t * range_countdown_box;
    lv_obj_t * range_countdown_label;

    /* 5. 左横滚 Roll 与右俯仰 Pitch 刻度尺 */
    lv_obj_t *          roll_clip_box;
    lv_obj_t *          roll_scale;
    lv_scale_section_t * roll_section;
    lv_obj_t *          roll_label;
    lv_style_t          roll_ind_style;
    lv_style_t          roll_minor_style;
    lv_style_t          roll_main_style;
    lv_style_t          roll_sec_style;

    lv_obj_t *          pitch_clip_box;
    lv_obj_t *          pitch_scale;
    lv_scale_section_t * pitch_section;
    lv_obj_t *          pitch_label;
    lv_style_t          pitch_ind_style;
    lv_style_t          pitch_minor_style;
    lv_style_t          pitch_main_style;
    lv_style_t          pitch_sec_style;
    bool                scales_inited;

    /* 6. 双目标测距结果卡 */
    rg_range_plate_t plate1;
    rg_range_plate_t plate2;

    /* 7. 底部自身 GNSS 定位坐标栏 */
    lv_obj_t * local_coord_box;
    lv_obj_t * lc_lon_label;
    lv_obj_t * lc_gauss_y_label;
    lv_obj_t * lc_alt_title_label;
    lv_obj_t * lc_alt_val_label;
    lv_obj_t * lc_lat_label;
    lv_obj_t * lc_gauss_x_label;
} rg_osd_view_t;

void rg_osd_view_init(rg_osd_view_t * v, const rg_state_t * st);
void rg_osd_view_deinit(rg_osd_view_t * v);
void rg_osd_view_relocalize(rg_osd_view_t * v);

void rg_osd_set_datetime(rg_osd_view_t * v, const ui_datetime_t * dt);
void rg_osd_set_observe_mode(rg_osd_view_t * v, uint8_t mode);
void rg_osd_set_wifi(rg_osd_view_t * v, bool on);
void rg_osd_set_zoom(rg_osd_view_t * v, float val, uint8_t precision);
void rg_osd_set_gnss_switch(rg_osd_view_t * v, bool on);
void rg_osd_set_gnss_data(rg_osd_view_t * v, rg_state_t * st, const UiNotificationGnssData * gnss);
void rg_osd_set_sd_state(rg_osd_view_t * v, bool ok);
void rg_osd_set_realtime(rg_osd_view_t * v, uint8_t sd_pct, uint8_t ext_pwr, uint8_t bat_pct);
void rg_osd_set_ext_battery(rg_osd_view_t * v, uint8_t dev_type, uint8_t bat_pct);
void rg_osd_set_compass_visible(rg_osd_view_t * v, bool visible, bool menu_open);
void rg_osd_set_compass_angles(rg_osd_view_t * v, float yaw, float pitch, float roll);
void rg_osd_set_rangefinder_on(rg_osd_view_t * v, bool on);
void rg_osd_set_range_data(rg_osd_view_t * v, const UiNotificationRangeData * data);
void rg_osd_set_range_countdown(rg_osd_view_t * v, uint16_t seconds);
void rg_osd_set_capture(rg_osd_view_t * v, uint8_t action);
void rg_osd_set_record(rg_osd_view_t * v, const rg_state_t * st, int32_t seconds);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_OSD_VIEW_H */

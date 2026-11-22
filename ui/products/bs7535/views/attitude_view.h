#ifndef BS7535_ATTITUDE_VIEW_H
#define BS7535_ATTITUDE_VIEW_H

#include "lvgl/lvgl.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t * yaw_box;
    lv_obj_t * yaw_arrow;
    lv_obj_t * yaw_scale_box;
    lv_obj_t * yaw_scale;

    lv_obj_t * roll_box;
    lv_obj_t * roll_scale_box;
    lv_obj_t * roll_scale;
    lv_obj_t * roll_label_box;
    lv_obj_t * roll_label;
    lv_obj_t * roll_arrow;

    lv_obj_t * pitch_box;
    lv_obj_t * pitch_scale_box;
    lv_obj_t * pitch_scale;
    lv_obj_t * pitch_label_box;
    lv_obj_t * pitch_label;
    lv_obj_t * pitch_arrow;

    /* 样式归属结构体并在 deinit 时 reset，彻底消除 static lv_style_init 重建泄漏 */
    lv_style_t yaw_ind_style;
    lv_style_t yaw_minor_style;
    lv_style_t yaw_main_style;
    lv_style_t roll_ind_style;
    lv_style_t roll_minor_style;
    lv_style_t roll_main_style;
    lv_style_t pitch_ind_style;
    lv_style_t pitch_minor_style;
    lv_style_t pitch_main_style;
    bool       styles_inited;

    const char * yaw_labels[4];
    float        yaw_unwrapped;
    float        last_yaw_raw;
    bool         yaw_initialized;
    float        pitch_px_per_deg;
    bool         pitch_initialized;
} bs_attitude_view_t;

void bs_attitude_view_init(bs_attitude_view_t * v, lv_obj_t * main_screen);
void bs_attitude_view_deinit(bs_attitude_view_t * v);

void bs_attitude_update(bs_attitude_view_t * v, float yaw_deg, float roll_deg, float pitch_deg);
void bs_attitude_set_compass_visible(bs_attitude_view_t * v, bool visible);
void bs_attitude_set_tilt_visible(bs_attitude_view_t * v, bool visible, bool menu_open);
void bs_attitude_set_roll_visible(bs_attitude_view_t * v, bool visible);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_ATTITUDE_VIEW_H */

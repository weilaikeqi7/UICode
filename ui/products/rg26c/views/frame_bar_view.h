#ifndef RG26C_VIEWS_FRAME_BAR_VIEW_H
#define RG26C_VIEWS_FRAME_BAR_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/rg26c/state/rg_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool       enabled;
    lv_obj_t * left_bar;
    lv_obj_t * right_bar;
    lv_obj_t * bottom_bar;
    lv_obj_t * key_images[6]; /* 0..5: Image1..Image6 */
    lv_obj_t * key_labels[6];
    lv_obj_t * ptz_up;
    lv_obj_t * ptz_down;
    lv_obj_t * ptz_left;
    lv_obj_t * ptz_right;
    lv_obj_t * oled_left;
    lv_obj_t * oled_right;
} rg_frame_bar_view_t;

void rg_frame_bar_view_init(rg_frame_bar_view_t * v, const rg_state_t * st);
void rg_frame_bar_view_deinit(rg_frame_bar_view_t * v);
void rg_frame_bar_set_key_status(rg_frame_bar_view_t * v, uint8_t key_code, uint8_t key_event);
void rg_frame_bar_set_gimbal_status(rg_frame_bar_view_t * v, uint8_t direction, uint8_t state);
void rg_frame_bar_set_oled_status(rg_frame_bar_view_t * v, uint8_t state);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_FRAME_BAR_VIEW_H */

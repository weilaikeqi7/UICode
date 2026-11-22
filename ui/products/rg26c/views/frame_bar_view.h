/*
 * frame_bar_view.h —— framed 形态边条（960x720 画布 @1280x720 屏）
 *
 * 左右竖边条显示 6 个物理按键（X/P/R/+/-/M）的按下/释放态图标，
 * 底部 48px 横条显示云台四向与双 OLED 状态图标。
 * 三条 bar 全部挂 lv_layer_top()：跨屏常驻，切菜单/回放不消失。
 * 仅 framed_mode 下创建；状态由 ipc/rg_ipc_bridge.c 收到按键/云台/OLED
 * 通知后调用 set_* 刷新，本层无业务逻辑。
 */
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
/* 物理按键状态：key_code 为协议键码（非 LVGL 键值），key_event 1=按下 0=释放 */
void rg_frame_bar_set_key_status(rg_frame_bar_view_t * v, uint8_t key_code, uint8_t key_event);
/* 云台方向图标：direction 0/1/2/3=上/下/左/右，state 1=动作中 */
void rg_frame_bar_set_gimbal_status(rg_frame_bar_view_t * v, uint8_t direction, uint8_t state);
/* 双 OLED 状态图标同亮同灭：state 1=点亮 */
void rg_frame_bar_set_oled_status(rg_frame_bar_view_t * v, uint8_t state);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_FRAME_BAR_VIEW_H */

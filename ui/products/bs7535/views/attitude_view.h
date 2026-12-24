/*
 * attitude_view.h —— BS7535 方案A 两侧姿态标尺（左横滚 Roll / 右俯仰 Pitch；顶部方位已并入 TopBar）。
 */
#ifndef BS7535_ATTITUDE_VIEW_H
#define BS7535_ATTITUDE_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/bs7535/state/bs_state.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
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

    lv_style_t roll_ind_style;
    lv_style_t roll_minor_style;
    lv_style_t roll_main_style;
    lv_style_t pitch_ind_style;
    lv_style_t pitch_minor_style;
    lv_style_t pitch_main_style;
    bool       styles_inited;

    float pitch_px_per_deg;
    bool  pitch_initialized;
} bs_attitude_view_t;

void bs_attitude_view_init(bs_attitude_view_t * v, lv_obj_t * main_screen);
void bs_attitude_view_deinit(bs_attitude_view_t * v);
void bs_attitude_update(bs_attitude_view_t * v, float roll_deg, float pitch_deg);

/* 菜单避让与状态同步：抽屉菜单/回放/自检/罗盘校准页隐藏 RollScale_L；
 * 拍照录像页保留横滚，红外手动去坏点页由专用精简界面隐藏姿态标尺。 */
void bs_attitude_sync_visibility(bs_attitude_view_t * v, const bs_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_ATTITUDE_VIEW_H */

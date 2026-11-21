//
// 视频域菜单事件的声明（共享层）。
//
// 定义在 ui/menu/video/*.c，产品侧的事件绑定表（event_registry.c / subpages.c）
// 通过本头引用；产品不再各自维护一份声明。
//

#ifndef UI_MENU_VIDEO_EVENTS_H
#define UI_MENU_VIDEO_EVENTS_H

#include "lvgl.h"

void ui_event_top_row_brightness(lv_event_t * e);
void ui_event_top_row_contrast(lv_event_t * e);
void ui_event_top_row_sharpness(lv_event_t * e);
void ui_event_top_row_extend(lv_event_t * e);
void ui_event_top_row_pip(lv_event_t * e);
void ui_event_top_row_wifi(lv_event_t * e);
void ui_event_top_row_bluetooth(lv_event_t * e);
void ui_event_top_row_tilt(lv_event_t * e);
void ui_event_top_row_compass(lv_event_t * e);
void ui_event_top_row_image_mode(lv_event_t * e);
void ui_event_lrf_switch(lv_event_t * e);
void ui_event_lrf_single_measure(lv_event_t * e);
void ui_event_lrf_continuous_measure(lv_event_t * e);
void ui_event_lrf_return(lv_event_t * e);
void ui_event_image_mode_white_hot(lv_event_t * e);
void ui_event_image_mode_black_hot(lv_event_t * e);
void ui_event_image_mode_iron_red(lv_event_t * e);
void ui_event_image_mode_desert_yellow(lv_event_t * e);
void ui_event_image_mode_green_hot(lv_event_t * e);
void ui_event_image_mode_red_hot(lv_event_t * e);
void ui_event_image_mode_highlight(lv_event_t * e);
void ui_event_image_mode_outline(lv_event_t * e);
void ui_event_image_mode_return(lv_event_t * e);
void ui_event_top_row_compass_calib(lv_event_t * e);
void ui_event_top_row_bad_pixel(lv_event_t * e);
void ui_event_top_row_status_bar(lv_event_t * e);
void ui_event_top_row_playback(lv_event_t * e);
void ui_event_top_row_settings(lv_event_t * e);

#endif /* UI_MENU_VIDEO_EVENTS_H */

#ifndef UI_RG26C_INITIAL_INTERNAL_H
#define UI_RG26C_INITIAL_INTERNAL_H

#include "lvgl/lvgl.h"

/* ui_Initial_interface.c 拆分后 view/screens/initial/ 内部共享的声明。
 * IMAGE_COUNT 定义留在原文件；update_time 定义在 initial_time.c；
 * 罗盘状态定义在 initial_compass.c（原为 static，screen_init 要引用，去 static）。 */
extern int IMAGE_COUNT;

/* 定义在原文件的控件区，但生成的 ui_Initial_interface.h 漏了声明，
 * screen_init 与 relocalize 都要用。 */
extern lv_obj_t* ui_fitst_label;
extern lv_obj_t* ui_last_label;

void update_time(lv_timer_t* timer);

#define DISPLAY_COUNT 3
extern lv_obj_t* direction_labels[DISPLAY_COUNT];
extern float current_angle;

#endif //UI_RG26C_INITIAL_INTERNAL_H
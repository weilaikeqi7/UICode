#ifndef UI_RG26C_MENU_INTERNAL_H
#define UI_RG26C_MENU_INTERNAL_H

#include "lvgl/lvgl.h"

#include "ui_MenuContent.h"

/* menu_state.c 定义的全局状态：原巨石文件内先定义后使用，无需 extern，
 * 拆分后跨文件引用在此补声明（其余 extern 已在 ui_MenuContent.h）。 */
extern int IMAGE_COUNT;
extern MenuState menu_state_3;
extern GpsMenu gpsMenu;
extern Holder holder;
extern BadPoint badPoint;

/* business/menu/ 内部共享的选中/导航样式切换，原 ui_MenuContent.c 的 static 函数，
 * 拆分后跨文件使用，故去 static 并在此声明。不对外（菜单目录之外）暴露。 */
void set_selected_item_style(lv_obj_t * item);
void set_navigation_item_style(lv_obj_t * item);

#endif //UI_RG26C_MENU_INTERNAL_H
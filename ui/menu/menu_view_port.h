//
// 菜单共享层 → 产品视图的窄接口。
//
// 共享菜单代码（ui/menu/）不 include 任何产品 generated 头，也不直接引用
// ui_rowbrightness / ui_menu_page1_title 这类产品符号；需要控件时全部经这里取。
// 产品侧实现一份 menu_view_port_default()，启动时 menu_view_port_register() 注册。
//
// port 未注册或某个钩子为空时，取值函数返回 NULL、写值函数空转，不崩。
//

#ifndef UI_MENU_VIEW_PORT_H
#define UI_MENU_VIEW_PORT_H

#include <stdbool.h>

#include "lvgl.h"
#include "roe_types.h"

/* 视图层开关取值，与 IPC 协议里的 sw 字段同义：0 = 关，1 = 开。 */
#define MENU_OFF 0
#define MENU_ON  1

/* 共享层会用到的产品行对象。新产品在 port 里按 id 映射到自己的行控件。 */
typedef enum {
    MENU_ROW_BRIGHTNESS = 0,
    MENU_ROW_CONTRAST,
    MENU_ROW_SHARPNESS,
    MENU_ROW_COUNT
} menu_row_id_t;

/* 姿态刻度三轴：Tilt / Compass 打开时显示，菜单打开时一律隐藏。 */
typedef enum {
    MENU_ATTITUDE_ROLL = 0,
    MENU_ATTITUDE_PITCH,
    MENU_ATTITUDE_YAW,
    MENU_ATTITUDE_COUNT
} menu_attitude_axis_t;

typedef struct menu_view_port_s {
    /* 一级 / 二级页面标题对象（生成屏幕持有），取不到返回 NULL。 */
    lv_obj_t * (*page1_title)(void);
    lv_obj_t * (*page2_title)(void);
    /* 写标题：产品侧通常转给 ui_app_set_title()，那里维护原文以便重新翻译。 */
    void (*set_page1_title)(const char * source);
    void (*set_page2_title)(const char * source);
    /* 行 → 行内的开关 / 行内标签子对象。 */
    lv_obj_t * (*row_switch)(lv_obj_t * row);
    lv_obj_t * (*row_label)(lv_obj_t * row);
    /* 按 id 取具备固定含义的行容器。 */
    lv_obj_t * (*row)(menu_row_id_t id);
    /* 把行内开关写成指定状态（不经 LVGL 事件）。 */
    void (*set_row_checked)(lv_obj_t * row, ROE_U8 checked);
    /* 整块控件显隐：姿态刻度三轴、状态栏。 */
    void (*attitude_show)(menu_attitude_axis_t axis, bool visible);
    void (*status_bar_show)(bool visible);
    /* 焦点链：焦点组（keypad_group）由产品持有。 */
    void (*focus_next)(void);
    void (*focus_prev)(void);
    /* 进入相册。相册尚未迁入共享层，先经 port 转给产品。 */
    void (*playback_enter)(void);
} menu_view_port_t;

/* 注册 / 取端口。重复注册以最后一次为准。 */
void menu_view_port_register(const menu_view_port_t * port);
const menu_view_port_t * menu_view_port(void);

/* 产品侧实现：返回本产品的端口表。 */
const menu_view_port_t * menu_view_port_default(void);

/* 共享代码用的取值包装，全部 NULL 安全。 */
lv_obj_t * menu_view_page1_title(void);
lv_obj_t * menu_view_page2_title(void);
void menu_view_page1_title_set(const char * source);
void menu_view_page2_title_set(const char * source);
bool menu_view_page1_title_hidden(void);
lv_obj_t * menu_view_row(menu_row_id_t id);
lv_obj_t * menu_view_row_switch(lv_obj_t * row);
lv_obj_t * menu_view_row_label(lv_obj_t * row);
void menu_view_row_set_checked(lv_obj_t * row, ROE_U8 checked);
void menu_view_attitude_show(menu_attitude_axis_t axis, bool visible);
void menu_view_status_bar_show(bool visible);
void menu_view_focus_next(void);
void menu_view_focus_prev(void);
void menu_view_playback_enter(void);

#endif /* UI_MENU_VIEW_PORT_H */

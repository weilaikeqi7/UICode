//
// 菜单构建器 / 导航
//
// 负责把 menu_model 的数据表实例化为 LVGL 控件，并统一处理：
//  - 焦点组（keypad_group）的构建
//  - 循环列表导航：UP = 下一行、DOWN = 上一行，到「窗口」边界整页切换
//  - 行内 USER_1 高亮切换、聚焦时刷新标题
//
// 顶层三页（contpage1/2/3）是**同一条 20 行列表**的三个「窗口」，
// 每个窗口高度固定容纳 MENU_TOP_ROWS_PER_PAGE 行；行数超出即自动分页，
// 无需再手工把行在三页之间搬运。
//

#ifndef UI_MENU_BUILDER_H
#define UI_MENU_BUILDER_H

#include "model.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 顶层每页可见行数（= 视口高 378 / 行高 54 = 7）。 */
#define MENU_TOP_ROWS_PER_PAGE 7

/* 行高（像素），与 ui_comp_row*.c 内一致。 */
#define MENU_ROW_HEIGHT 54

/*
 * 构建顶层菜单循环列表。把 20 行按 MENU_TOP_ROWS_PER_PAGE 一行一行，
 * 依次 parent 到 ui_menu_page1_window1/2/3（每页容器设 LV_SIZE_CONTENT 自动撑高）。
 * 调用一次即可（在 ui_init() 内、ui_main_page_screen_init() 之后）。
 */
void menu_top_build(void);

/* 显示某顶层页（0=page1, 1=page2, 2=page3）并重建焦点组。 */
void menu_top_show_page(uint8_t page_idx);
/* 隐藏全部顶层页（退出菜单）。 */
void menu_top_hide(void);
/* 顶层页是否处于显示状态。 */
bool menu_top_is_visible(void);

/* 顶层页数量（= ceil(行数 / 每页行数)）。 */
uint8_t menu_top_page_count(void);

/* 取某菜单 id 的行控件（用于业务侧刷新/查询），找不到返回 NULL。 */
lv_obj_t * menu_find_row(uint8_t id);

/*
 * 刷新某行显示：
 *  - item 非空：设置行文字（rowlabel 的 itemlabel / rowenter 的 pill）
 *  - checked 仅对 SWITCH / ENTER_SWITCH 生效
 */
void menu_row_set_item(uint8_t id, const char * item);
void menu_row_set_checked(uint8_t id, bool checked);
bool menu_row_get_checked(uint8_t id);

/* 刷新开关行（等价于设置勾选并发 VALUE_CHANGED 事件，保持既有视觉刷新）。 */
void menu_row_refresh_switch(uint8_t id, bool checked);

/*
 * 语言切换后重新写入顶层列表的行文字：把数据表里的英文原文交给
 * LanguageManager 翻译后再写回标签（词条缺失时保持原文）。
 */
void menu_top_relocalize(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_MENU_BUILDER_H */

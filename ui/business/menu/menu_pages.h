//
// 顶层菜单数据表（20 行循环列表）
//

#ifndef UI_MENU_PAGES_H
#define UI_MENU_PAGES_H

#include "menu_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 顶层循环列表（三页共用，按列表顺序）。 */
const menu_page_desc_t * menu_top_menu(void);

/* 把构建出的行控件回填到 ui_row* 全局变量（供既有业务代码引用）。 */
void menu_bind_row_global(uint8_t id, lv_obj_t * row);

/* 构建后应用初始状态：亮度/对比度/锐度数值、开关默认勾选等。 */
void menu_top_apply_initial_state(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_MENU_PAGES_H */

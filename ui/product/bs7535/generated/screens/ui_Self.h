#ifndef __UI_SELF__
#define __UI_SELF__

#define SELF_ITEM_NUM   7
#include "lvgl/lvgl.h"

extern lv_obj_t * ui_self_check_page;
extern lv_obj_t * ui_self_check_panel;
extern lv_obj_t * ui_self_check_title;
extern lv_obj_t * ui_self_check_items;
extern lv_obj_t * ui_self_check_item_rows[SELF_ITEM_NUM];
extern lv_obj_t * ui_self_check_item_labels[SELF_ITEM_NUM];
extern char * self_info[];
extern lv_obj_t * ui_self_check_confirm_label;
/* g_popup_self 声明见 ui/business/app/ui_app.h。 */

extern void ui_self_check_page_screen_init(void);

extern void ui_self_check_page_screen_destroy(void);

#endif

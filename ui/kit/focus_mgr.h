#ifndef UI_KIT_FOCUS_MGR_H
#define UI_KIT_FOCUS_MGR_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void ui_focus_clear(void);
bool ui_focus_add(lv_obj_t * obj);
bool ui_focus_set_list(lv_obj_t * const * objs, uint32_t count, lv_obj_t * focus_target);
bool ui_focus_obj(lv_obj_t * obj);
bool ui_focus_next(void);
bool ui_focus_prev(void);
lv_obj_t * ui_focus_get_focused(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_FOCUS_MGR_H */

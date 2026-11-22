#ifndef UI_KIT_POPUP_STACK_H
#define UI_KIT_POPUP_STACK_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef UI_POPUP_STACK_MAX
#define UI_POPUP_STACK_MAX 8U
#endif

typedef struct {
    lv_obj_t *   root;          /* 弹窗根对象 */
    lv_group_t * group;         /* 弹窗独立输入组 */
    lv_obj_t *   default_focus; /* 弹出时默认聚焦控件 */
} ui_popup_desc_t;

typedef struct {
    lv_group_t *      prev_group;
    lv_obj_t *        prev_focused;
    bool              prev_editing;
    ui_popup_desc_t * popup;
} ui_popup_layer_t;

typedef struct {
    lv_indev_t *     indev;
    ui_popup_layer_t layers[UI_POPUP_STACK_MAX];
    uint16_t         top;
} ui_popup_stack_t;

void ui_popup_stack_init(ui_popup_stack_t * stack, lv_indev_t * indev);
void ui_popup_stack_deinit(ui_popup_stack_t * stack);

uint16_t ui_popup_stack_depth(const ui_popup_stack_t * stack);
ui_popup_desc_t * ui_popup_stack_top(const ui_popup_stack_t * stack);
bool ui_popup_stack_contains(const ui_popup_stack_t * stack, const ui_popup_desc_t * popup);

bool ui_popup_stack_push(ui_popup_stack_t * stack, ui_popup_desc_t * popup);
bool ui_popup_stack_pop(ui_popup_stack_t * stack);
bool ui_popup_stack_remove(ui_popup_stack_t * stack, const ui_popup_desc_t * popup);
void ui_popup_stack_pop_all(ui_popup_stack_t * stack);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_POPUP_STACK_H */

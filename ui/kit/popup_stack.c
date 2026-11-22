#include "ui/kit/popup_stack.h"

#include <string.h>

static bool obj_valid(lv_obj_t * obj)
{
    return obj != NULL && lv_obj_is_valid(obj);
}

void ui_popup_stack_init(ui_popup_stack_t * stack, lv_indev_t * indev)
{
    if(stack == NULL) return;
    memset(stack, 0, sizeof(*stack));
    stack->indev = indev;
}

void ui_popup_stack_deinit(ui_popup_stack_t * stack)
{
    if(stack == NULL) return;
    ui_popup_stack_pop_all(stack);
    stack->indev = NULL;
}

uint16_t ui_popup_stack_depth(const ui_popup_stack_t * stack)
{
    return stack != NULL ? stack->top : 0U;
}

ui_popup_desc_t * ui_popup_stack_top(const ui_popup_stack_t * stack)
{
    if(stack == NULL || stack->top == 0U) return NULL;
    return stack->layers[stack->top - 1U].popup;
}

bool ui_popup_stack_contains(const ui_popup_stack_t * stack, const ui_popup_desc_t * popup)
{
    if(stack == NULL || popup == NULL) return false;
    for(uint16_t i = 0; i < stack->top; i++) {
        if(stack->layers[i].popup == popup) return true;
    }
    return false;
}

bool ui_popup_stack_push(ui_popup_stack_t * stack, ui_popup_desc_t * popup)
{
    if(stack == NULL || stack->indev == NULL || popup == NULL) return false;
    if(popup->root == NULL || popup->group == NULL || !obj_valid(popup->root)) return false;
    if(stack->top >= UI_POPUP_STACK_MAX) return false;
    if(ui_popup_stack_contains(stack, popup)) return false;

    ui_popup_layer_t * layer = &stack->layers[stack->top];
    memset(layer, 0, sizeof(*layer));

    lv_group_t * cur_group = lv_indev_get_group(stack->indev);
    layer->prev_group = cur_group;
    layer->prev_focused = cur_group != NULL ? lv_group_get_focused(cur_group) : NULL;
    layer->prev_editing = cur_group != NULL ? lv_group_get_editing(cur_group) : false;
    layer->popup = popup;

    if(cur_group != NULL) {
        lv_group_focus_freeze(cur_group, true);
    }

    lv_obj_set_hidden(popup->root, false);
    lv_indev_set_group(stack->indev, popup->group);
    lv_group_set_editing(popup->group, false);

    if(obj_valid(popup->default_focus)) {
        lv_group_focus_obj(popup->default_focus);
    }

    stack->top++;
    return true;
}

bool ui_popup_stack_pop(ui_popup_stack_t * stack)
{
    if(stack == NULL || stack->indev == NULL || stack->top == 0U) return false;

    ui_popup_layer_t * layer = &stack->layers[stack->top - 1U];
    ui_popup_desc_t * popup = layer->popup;

    if(popup != NULL && obj_valid(popup->root)) {
        lv_obj_set_hidden(popup->root, true);
    }

    lv_indev_set_group(stack->indev, layer->prev_group);
    if(layer->prev_group != NULL) {
        lv_group_focus_freeze(layer->prev_group, false);
        lv_group_set_editing(layer->prev_group, layer->prev_editing);
        if(obj_valid(layer->prev_focused)) {
            lv_group_focus_obj(layer->prev_focused);
        }
    }

    memset(layer, 0, sizeof(*layer));
    stack->top--;
    return true;
}

bool ui_popup_stack_remove(ui_popup_stack_t * stack, const ui_popup_desc_t * popup)
{
    if(stack == NULL || popup == NULL || stack->top == 0U) return false;

    uint16_t idx = stack->top;
    for(uint16_t i = 0; i < stack->top; i++) {
        if(stack->layers[i].popup == popup) {
            idx = i;
            break;
        }
    }
    if(idx == stack->top) return false;
    if(idx == stack->top - 1U) {
        return ui_popup_stack_pop(stack);
    }

    /* 移除中间层：隐藏目标弹窗，把它的 prev_* 现场接给上一层，保证后续 pop 恢复到正确焦点。 */
    if(obj_valid(stack->layers[idx].popup->root)) {
        lv_obj_set_hidden(stack->layers[idx].popup->root, true);
    }
    stack->layers[idx + 1U].prev_group = stack->layers[idx].prev_group;
    stack->layers[idx + 1U].prev_focused = stack->layers[idx].prev_focused;
    stack->layers[idx + 1U].prev_editing = stack->layers[idx].prev_editing;

    for(uint16_t i = idx; i + 1U < stack->top; i++) {
        stack->layers[i] = stack->layers[i + 1U];
    }
    memset(&stack->layers[stack->top - 1U], 0, sizeof(stack->layers[0]));
    stack->top--;
    return true;
}

void ui_popup_stack_pop_all(ui_popup_stack_t * stack)
{
    if(stack == NULL) return;
    while(stack->top > 0U) {
        if(!ui_popup_stack_pop(stack)) break;
    }
}

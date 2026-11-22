/*
 * popup_stack 实现：模态弹窗现场保存/恢复。
 * 栈结构与层级关系见 popup_stack.h 文件头；仅 UI 线程调用。
 * 所有对 prev_focused / popup->root 的使用都先过 lv_obj_is_valid，
 * 容忍底层视图在弹窗存续期间被销毁重建的情况（恢复时静默跳过失效对象）。
 */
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

/* 入栈：保存下层三元现场 -> 冻结下层组 -> 显示弹窗并把 indev 切到弹窗独立组。
 * 失败条件：未 init、desc 不完整、root 已失效、栈满、重复入栈。 */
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
        lv_group_focus_freeze(cur_group, true); /* 冻结下层组：即使 indev 已切走，也阻止其它途径移动底层焦点 */
    }

    lv_obj_set_hidden(popup->root, false);
    lv_indev_set_group(stack->indev, popup->group);
    lv_group_set_editing(popup->group, false); /* 弹窗组可能残留上次编辑态，强制回到导航态 */

    if(obj_valid(popup->default_focus)) {
        lv_group_focus_obj(popup->default_focus);
    }

    stack->top++;
    return true;
}

/* 出栈：隐藏栈顶弹窗，按保存的现场恢复 indev 组、解冻、编辑态与焦点对象。
 * 只 hide 不 delete —— 弹窗对象归产品视图层所有，通常复用。 */
bool ui_popup_stack_pop(ui_popup_stack_t * stack)
{
    if(stack == NULL || stack->indev == NULL || stack->top == 0U) return false;

    ui_popup_layer_t * layer = &stack->layers[stack->top - 1U];
    ui_popup_desc_t * popup = layer->popup;

    if(popup != NULL && obj_valid(popup->root)) {
        lv_obj_set_hidden(popup->root, true);
    }

    lv_indev_set_group(stack->indev, layer->prev_group); /* 先切回旧组，再解冻/回焦，避免焦点事件打到弹窗组 */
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

/* 摘除指定弹窗（不一定是栈顶，例如主控主动撤销某个通知弹窗）。
 * 栈顶直接走 pop；中间层则隐藏后把现场转交上层再前移压缩数组。 */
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
        if(!ui_popup_stack_pop(stack)) break; /* pop 失败立即退出，防止异常状态下死循环 */
    }
}

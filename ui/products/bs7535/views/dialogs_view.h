/*
 * dialogs_view.h —— BS7535 方案A 统一确认弹框(ConfirmModal) / Toast / 低电横幅 (lv_layer_top)。
 */
#ifndef BS7535_DIALOGS_VIEW_H
#define BS7535_DIALOGS_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/components.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *      modal_backdrop;
    lv_obj_t *      modal_box;
    lv_obj_t *      modal_icon;
    lv_obj_t *      modal_msg;
    bs_button_t     btn_cancel;
    bs_button_t     btn_confirm;
    ui_popup_desc_t modal_popup;
    bool            modal_danger;

    lv_obj_t * toast_box;
    lv_obj_t * toast_label;
    lv_timer_t * toast_timer;

    lv_obj_t * low_bat_box;
    lv_obj_t * low_bat_icon;
    lv_obj_t * low_bat_label;
} bs_dialogs_view_t;

void bs_dialogs_view_init(bs_dialogs_view_t * v);
void bs_dialogs_view_deinit(bs_dialogs_view_t * v);
void bs_dialogs_view_relocalize(bs_dialogs_view_t * v, const bs_state_t * st);

void bs_dialogs_show_modal(bs_dialogs_view_t * v, ui_popup_stack_t * stack,
                           const char * message, const char * confirm_txt,
                           const char * cancel_txt, bool danger_theme);
void bs_dialogs_close_modal(bs_dialogs_view_t * v, ui_popup_stack_t * stack);

void bs_dialogs_show_toast(bs_dialogs_view_t * v, const char * text, bool is_error);
void bs_dialogs_sync_low_bat(bs_dialogs_view_t * v, const bs_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_DIALOGS_VIEW_H */

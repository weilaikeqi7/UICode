/*
 * dialogs_view.c —— BS7535 方案A 统一 lv_layer_top() 弹窗/Toast/低电警报实现。
 */
#include "ui/products/bs7535/views/dialogs_view.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/bs_icons.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

static void toast_hide_cb(lv_timer_t * t)
{
    bs_dialogs_view_t * v = (bs_dialogs_view_t *)lv_timer_get_user_data(t);
    if(v != NULL && v->toast_box != NULL) {
        lv_obj_set_hidden(v->toast_box, true);
    }
    lv_timer_pause(t); /* 一次性语义：隐藏后停表，下次 show_toast 再 reset+resume */
}

void bs_dialogs_view_init(bs_dialogs_view_t * v)
{
    if(v == NULL) return;
    memset(v, 0, sizeof(*v));
    const bs_fonts_t * f = bs_fonts();
    lv_obj_t * top = lv_layer_top();

    /* ---- 1. 统一 ConfirmModal ---- */
    v->modal_backdrop = bs_panel_create(top);
    lv_obj_set_size(v->modal_backdrop, BS_SCREEN_W, BS_SCREEN_H);
    lv_obj_set_style_bg_color(v->modal_backdrop, lv_color_hex(0x000000U), 0);
    lv_obj_set_style_bg_opa(v->modal_backdrop, LV_OPA_TRANSP, 0);
    lv_obj_set_hidden(v->modal_backdrop, true);

    v->modal_box = bs_glass_box_create(v->modal_backdrop, BS_MODAL_W, BS_MODAL_H,
                                       BS_COL_CARD_BG, BS_OPA_MODAL_BG, BS_RADIUS_PANEL);
    lv_obj_center(v->modal_box);

    v->modal_icon = bs_icon_create(v->modal_box, BS_ICON_WARN, 32, 32, lv_color_hex(BS_COL_ACCENT));
    lv_obj_set_pos(v->modal_icon, 26, 26);

    v->modal_msg = lv_label_create(v->modal_box);
    lv_obj_set_style_text_font(v->modal_msg, f->med_20, 0);
    lv_obj_set_style_text_color(v->modal_msg, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_long_mode(v->modal_msg, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(v->modal_msg, BS_MODAL_W - 96);
    lv_obj_set_pos(v->modal_msg, 72, 28);

    v->btn_cancel = bs_button_create(v->modal_box, 180, 48, ui_i18n_text("cancel"), false);
    lv_obj_set_pos(v->btn_cancel.root, 36, BS_MODAL_H - 72);

    v->btn_confirm = bs_button_create(v->modal_box, 180, 48, ui_i18n_text("confirm"), false);
    lv_obj_set_pos(v->btn_confirm.root, BS_MODAL_W - 216, BS_MODAL_H - 72);

    v->modal_popup.root = v->modal_backdrop;
    v->modal_popup.group = lv_group_create();
    lv_group_set_wrap(v->modal_popup.group, true);
    lv_group_add_obj(v->modal_popup.group, v->btn_cancel.root);
    lv_group_add_obj(v->modal_popup.group, v->btn_confirm.root);
    v->modal_popup.default_focus = v->btn_cancel.root;

    /* ---- 2. ToastOverlay ---- */
    v->toast_box = bs_glass_box_create(top, LV_SIZE_CONTENT, 44,
                                       BS_COL_CARD_BG, BS_OPA_MODAL_BG, BS_RADIUS_PILL);
    lv_obj_set_style_pad_hor(v->toast_box, 22, 0);
    lv_obj_set_style_pad_ver(v->toast_box, 8, 0);
    lv_obj_align(v->toast_box, LV_ALIGN_TOP_MID, 0, BS_TOAST_Y);
    lv_obj_set_hidden(v->toast_box, true);

    v->toast_label = lv_label_create(v->toast_box);
    lv_obj_set_style_text_font(v->toast_label, f->med_18, 0);
    lv_obj_set_style_text_color(v->toast_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_obj_center(v->toast_label);

    v->toast_timer = lv_timer_create(toast_hide_cb, 2000U, v);
    lv_timer_pause(v->toast_timer);

    /* ---- 3. LowBatBanner ---- */
    v->low_bat_box = bs_glass_box_create(top, BS_LOWBAT_W, BS_LOWBAT_H,
                                         BS_COL_DANGER, BS_OPA_MODAL_BG, BS_RADIUS_PILL);
    lv_obj_set_style_border_color(v->low_bat_box, lv_color_hex(BS_COL_DANGER), 0);
    lv_obj_set_style_border_width(v->low_bat_box, BS_BORDER_FOCUS, 0);
    lv_obj_align(v->low_bat_box, LV_ALIGN_TOP_MID, 0, 84);
    lv_obj_set_hidden(v->low_bat_box, true);

    v->low_bat_icon = bs_icon_create(v->low_bat_box, BS_ICON_WARN, 24, 24, lv_color_hex(BS_COL_DANGER));
    lv_obj_align(v->low_bat_icon, LV_ALIGN_LEFT_MID, 16, 0);

    v->low_bat_label = lv_label_create(v->low_bat_box);
    lv_obj_set_style_text_font(v->low_bat_label, f->semi_20, 0);
    lv_obj_set_style_text_color(v->low_bat_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_obj_align(v->low_bat_label, LV_ALIGN_LEFT_MID, 48, 0);
}

void bs_dialogs_view_deinit(bs_dialogs_view_t * v)
{
    if(v == NULL) return;
    if(v->toast_timer != NULL) {
        lv_timer_delete(v->toast_timer);
        v->toast_timer = NULL;
    }
    if(v->modal_popup.group != NULL) {
        lv_group_delete(v->modal_popup.group);
        v->modal_popup.group = NULL;
    }
    if(v->modal_backdrop != NULL) {
        lv_obj_delete(v->modal_backdrop);
        v->modal_backdrop = NULL;
    }
    if(v->toast_box != NULL) {
        lv_obj_delete(v->toast_box);
        v->toast_box = NULL;
    }
    if(v->low_bat_box != NULL) {
        lv_obj_delete(v->low_bat_box);
        v->low_bat_box = NULL;
    }
    memset(v, 0, sizeof(*v));
}

void bs_dialogs_view_relocalize(bs_dialogs_view_t * v, const bs_state_t * st)
{
    bs_dialogs_sync_low_bat(v, st);
}

void bs_dialogs_show_modal(bs_dialogs_view_t * v, ui_popup_stack_t * stack,
                           const char * message, const char * confirm_txt,
                           const char * cancel_txt, bool danger_theme)
{
    if(v == NULL || stack == NULL) return;
    v->modal_danger = danger_theme;
    uint32_t border_hex = danger_theme ? BS_COL_DANGER : BS_COL_ACCENT;

    lv_obj_set_style_border_color(v->modal_box, lv_color_hex(border_hex), 0);
    lv_obj_set_style_border_width(v->modal_box, BS_BORDER_FOCUS, 0);
    bs_icon_set_color(v->modal_icon, lv_color_hex(border_hex));
    lv_label_set_text(v->modal_msg, message ? message : "");

    lv_group_remove_all_objs(v->modal_popup.group);
    if(confirm_txt != NULL && cancel_txt != NULL) {
        lv_label_set_text(v->btn_confirm.label, confirm_txt);
        lv_label_set_text(v->btn_cancel.label, cancel_txt);
        lv_obj_set_pos(v->btn_cancel.root, 36, BS_MODAL_H - 72);
        lv_obj_set_pos(v->btn_confirm.root, BS_MODAL_W - 216, BS_MODAL_H - 72);
        lv_obj_set_hidden(v->btn_cancel.root, false);
        lv_obj_set_hidden(v->btn_confirm.root, false);
        lv_group_add_obj(v->modal_popup.group, v->btn_cancel.root);
        lv_group_add_obj(v->modal_popup.group, v->btn_confirm.root);
        v->modal_popup.default_focus = v->btn_cancel.root;
    } else if(confirm_txt != NULL) {
        lv_label_set_text(v->btn_confirm.label, confirm_txt);
        lv_obj_set_pos(v->btn_confirm.root, (BS_MODAL_W - 180) / 2, BS_MODAL_H - 72);
        lv_obj_set_hidden(v->btn_cancel.root, true);
        lv_obj_set_hidden(v->btn_confirm.root, false);
        lv_group_add_obj(v->modal_popup.group, v->btn_confirm.root);
        v->modal_popup.default_focus = v->btn_confirm.root;
    } else {
        lv_obj_set_hidden(v->btn_cancel.root, true);
        lv_obj_set_hidden(v->btn_confirm.root, true);
        v->modal_popup.default_focus = NULL;
    }
    bs_button_set_danger(&v->btn_confirm, danger_theme);

    if(!ui_popup_stack_contains(stack, &v->modal_popup)) {
        (void)ui_popup_stack_push(stack, &v->modal_popup);
    } else if(v->modal_popup.default_focus != NULL) {
        lv_group_focus_obj(v->modal_popup.default_focus);
    }
}

void bs_dialogs_close_modal(bs_dialogs_view_t * v, ui_popup_stack_t * stack)
{
    if(v == NULL || stack == NULL) return;
    (void)ui_popup_stack_remove(stack, &v->modal_popup);
}

void bs_dialogs_show_toast(bs_dialogs_view_t * v, const char * text, bool is_error)
{
    if(v == NULL || v->toast_box == NULL || v->toast_label == NULL) return;
    lv_label_set_text(v->toast_label, text ? text : "");
    lv_obj_set_style_border_color(v->toast_box,
                                  lv_color_hex(is_error ? BS_COL_DANGER : BS_COL_ACCENT), 0);
    lv_obj_set_hidden(v->toast_box, false);
    if(v->toast_timer != NULL) {
        lv_timer_reset(v->toast_timer);
        lv_timer_resume(v->toast_timer);
    }
}

void bs_dialogs_sync_low_bat(bs_dialogs_view_t * v, const bs_state_t * st)
{
    if(v == NULL || st == NULL || v->low_bat_box == NULL) return;
    uint8_t bat_pct = (st->battery_percent > 100U) ? 100U : st->battery_percent;
    bool show = (bat_pct < BS_LOW_BAT_STRONG_PCT) && !st->ext_power &&
                !st->in_fullscreen_play && !st->self_test_active;
    lv_obj_set_hidden(v->low_bat_box, !show);
    if(show) {
        lv_label_set_text_fmt(v->low_bat_label, ui_i18n_text("lowBatWarn"),
                              (unsigned)bat_pct);
    }
}

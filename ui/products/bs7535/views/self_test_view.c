/*
 * self_test_view.c —— BS7535 方案A 6 项自检界面 (A00)。
 */
#include "ui/products/bs7535/views/self_test_view.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/bs_icons.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

static const char * const k_st_keys[BS_SELF_TEST_ITEMS] = {
    "stCam", "stIr", "stSd", "stWifi", "stLrf", "stCompass",
};

void bs_self_test_view_init(bs_self_test_view_t * v)
{
    if(v == NULL) return;
    memset(v, 0, sizeof(*v));
    const bs_fonts_t * f = bs_fonts();

    v->screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->screen, false);
    lv_obj_set_style_bg_color(v->screen, lv_color_hex(BS_COL_HUD_BG), 0);
    lv_obj_set_style_bg_opa(v->screen, LV_OPA_TRANSP, 0);

    v->panel = bs_glass_box_create(v->screen, BS_SELF_PANEL_W, BS_SELF_PANEL_H,
                                   BS_COL_DRAWER_BG, BS_OPA_SELF_TEST_BG, BS_RADIUS_PANEL);
    lv_obj_center(v->panel);

    lv_obj_t * hdr_icon = bs_icon_create(v->panel, BS_ICON_SHIELD, 28, 28, lv_color_hex(BS_COL_ACCENT));
    lv_obj_set_pos(hdr_icon, 28, 24);

    v->title = lv_label_create(v->panel);
    lv_obj_set_style_text_font(v->title, f->semi_24, 0);
    lv_obj_set_style_text_color(v->title, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_pos(v->title, 66, 24);

    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        int32_t ry = 82 + (int32_t)i * (BS_SELF_ROW_H + 6);
        lv_obj_t * row = bs_panel_create(v->panel);
        lv_obj_set_size(row, BS_SELF_PANEL_W - 56, BS_SELF_ROW_H);
        lv_obj_set_pos(row, 28, ry);
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_color(row, lv_color_hex(BS_COL_DIVIDER), 0);

        v->name_labels[i] = lv_label_create(row);
        lv_obj_set_style_text_font(v->name_labels[i], f->med_20, 0);
        lv_obj_set_style_text_color(v->name_labels[i], lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
        lv_obj_align(v->name_labels[i], LV_ALIGN_LEFT_MID, 8, 0);

        v->status_pills[i] = bs_pill_create(row, 116, 34, BS_COL_AMBER, 36U,
                                            BS_COL_AMBER, LV_OPA_COVER,
                                            ui_i18n_text("testing"), f->med_18, BS_COL_AMBER);
        lv_obj_align(v->status_pills[i].root, LV_ALIGN_RIGHT_MID, -8, 0);
    }

    v->confirm_btn = bs_button_create(v->panel, 240, 48, ui_i18n_text("stConfirmBtn"), false);
    lv_obj_align(v->confirm_btn.root, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_hidden(v->confirm_btn.root, true);

    v->popup.root = v->confirm_btn.root;
    v->popup.group = lv_group_create();
    lv_group_add_obj(v->popup.group, v->confirm_btn.root);
    v->popup.default_focus = v->confirm_btn.root;
}

void bs_self_test_view_deinit(bs_self_test_view_t * v)
{
    if(v == NULL) return;
    if(v->popup.group != NULL) {
        lv_group_delete(v->popup.group);
        v->popup.group = NULL;
    }
    if(v->screen != NULL) {
        lv_obj_delete(v->screen);
        v->screen = NULL;
    }
    memset(v, 0, sizeof(*v));
}

void bs_self_test_view_apply_states(bs_self_test_view_t * v, const uint8_t states[BS_SELF_TEST_ITEMS])
{
    if(v == NULL || states == NULL) return;
    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        uint8_t s = states[i];
        uint32_t hex = BS_COL_AMBER;
        const char * key = "testing";
        if(s == 1U) {
            hex = BS_COL_ACCENT;
            key = "normal";
        } else if(s == 2U) {
            hex = BS_COL_DANGER;
            key = "abnormal";
        }
        lv_obj_set_style_bg_color(v->status_pills[i].root, lv_color_hex(hex), 0);
        lv_obj_set_style_border_color(v->status_pills[i].root, lv_color_hex(hex), 0);
        lv_obj_set_style_text_color(v->status_pills[i].label, lv_color_hex(hex), 0);
        lv_label_set_text(v->status_pills[i].label, ui_i18n_text(key));
    }
}

void bs_self_test_view_relocalize(bs_self_test_view_t * v, const bs_state_t * st)
{
    if(v == NULL) return;
    lv_label_set_text(v->title, ui_i18n_text("stTitle"));
    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        lv_label_set_text(v->name_labels[i], ui_i18n_text(k_st_keys[i]));
    }
    lv_label_set_text(v->confirm_btn.label, ui_i18n_text("stConfirmBtn"));
    if(st != NULL) {
        bs_self_test_view_apply_states(v, st->self_test_items);
    }
}

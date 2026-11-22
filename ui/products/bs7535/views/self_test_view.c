#include "ui/products/bs7535/views/self_test_view.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

static const char * const k_self_icons[BS_SELF_TEST_ITEMS] = {
    IMAGES_PATH "selfItem1.png",
    IMAGES_PATH "selfItem2.png",
    IMAGES_PATH "selfItem3.png",
    IMAGES_PATH "selfItem4.png",
    IMAGES_PATH "selfItem5.png",
    IMAGES_PATH "selfItem6.png",
    IMAGES_PATH "selfItem7.png",
};

static const char * const k_self_names[BS_SELF_TEST_ITEMS] = {
    "Visible Light",
    "Infrared",
    "Memory Card",
    "WIFI",
    "Range Finder",
    "Electronic Compass",
    "Satellite Positioning",
};

static const char * const k_self_states[3] = {
    "Self-check in progress",
    "Normal",
    "Abnormal",
};

void bs_self_test_view_init(bs_self_test_view_t * v)
{
    if(v == NULL) return;
    memset(v, 0, sizeof(*v));

    v->screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(v->screen, lv_color_hex(BS_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(v->screen, 0, 0);

    v->panel = bs_panel_create(v->screen);
    lv_obj_set_align(v->panel, LV_ALIGN_CENTER);
    lv_obj_set_size(v->panel, BS_SELF_PANEL_W, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(v->panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->panel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_radius(v->panel, 4, 0);
    lv_obj_set_style_border_width(v->panel, 1, 0);
    lv_obj_set_style_bg_color(v->panel, lv_color_hex(BS_COLOR_MENU_BG), 0);
    lv_obj_set_style_bg_opa(v->panel, BS_OPA_SELF_PANEL_BG, 0);
    lv_obj_set_style_border_color(v->panel, lv_color_hex(BS_COLOR_SELF_CYAN), 0);
    lv_obj_set_style_border_opa(v->panel, 255, 0);

    v->title = lv_label_create(v->panel);
    lv_obj_set_size(v->title, lv_pct(100), BS_SELF_HEADER_H);
    lv_obj_set_style_text_color(v->title, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(v->title, bs_fonts()->medium_15, 0);
    lv_obj_set_style_text_align(v->title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(v->title, 7, 0);
    lv_label_set_text(v->title, ui_i18n_tr_literal("Information"));

    v->items_box = bs_panel_create(v->panel);
    lv_obj_set_width(v->items_box, lv_pct(100));
    lv_obj_set_flex_flow(v->items_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->items_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(v->items_box, BS_SELF_ITEM_PAD, 0);
    lv_obj_set_style_pad_row(v->items_box, BS_SELF_ITEM_GAP, 0);

    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        v->rows[i] = bs_panel_create(v->items_box);
        lv_obj_set_size(v->rows[i], lv_pct(100), BS_SELF_ITEM_H);

        lv_obj_t * img = lv_image_create(v->rows[i]);
        lv_image_set_src(img, k_self_icons[i]);
        lv_obj_set_align(img, LV_ALIGN_LEFT_MID);

        v->name_labels[i] = lv_label_create(v->rows[i]);
        lv_obj_set_size(v->name_labels[i], LV_SIZE_CONTENT, lv_pct(100));
        lv_obj_align(v->name_labels[i], LV_ALIGN_LEFT_MID, BS_SELF_ITEM_NAME_X, 0);
        lv_obj_set_style_text_color(v->name_labels[i], lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
        lv_obj_set_style_text_font(v->name_labels[i], bs_fonts()->medium_15, 0);
        lv_label_set_text(v->name_labels[i], ui_i18n_tr_literal(k_self_names[i]));

        v->state_labels[i] = lv_label_create(v->rows[i]);
        lv_obj_set_size(v->state_labels[i], LV_SIZE_CONTENT, lv_pct(100));
        lv_obj_set_align(v->state_labels[i], LV_ALIGN_RIGHT_MID);
        lv_obj_set_style_text_color(v->state_labels[i], lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
        lv_obj_set_style_text_font(v->state_labels[i], bs_fonts()->medium_15, 0);
        lv_label_set_text(v->state_labels[i], ui_i18n_tr_literal(k_self_states[0]));
    }

    v->confirm_label = lv_label_create(v->panel);
    lv_obj_set_size(v->confirm_label, lv_pct(100), BS_SELF_HEADER_H);
    lv_obj_set_style_text_color(v->confirm_label, lv_color_hex(BS_COLOR_SELF_CYAN), 0);
    lv_obj_set_style_text_font(v->confirm_label, bs_fonts()->medium_15, 0);
    lv_obj_set_style_text_align(v->confirm_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(v->confirm_label, 7, 0);
    lv_label_set_text(v->confirm_label, ui_i18n_tr_literal("Confirm"));
    lv_obj_set_hidden(v->confirm_label, true);

    v->popup.root = v->screen;
    v->popup.group = lv_group_create();
    if(v->popup.group != NULL) {
        lv_group_add_obj(v->popup.group, v->confirm_label);
    }
    v->popup.default_focus = v->confirm_label;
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
        uint8_t st = states[i] < 3U ? states[i] : 0U;
        if(v->state_labels[i] == NULL) continue;
        lv_label_set_text(v->state_labels[i], ui_i18n_tr_literal(k_self_states[st]));
        lv_obj_set_style_text_color(v->state_labels[i],
                                    lv_color_hex(st == 2U ? BS_COLOR_ERROR_RED : BS_COLOR_TEXT_WHITE),
                                    0);
    }
}

void bs_self_test_view_relocalize(bs_self_test_view_t * v, const bs_state_t * st)
{
    if(v == NULL) return;
    if(v->title != NULL) {
        lv_label_set_text(v->title, ui_i18n_tr_literal("Information"));
    }
    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        if(v->name_labels[i] != NULL) {
            lv_label_set_text(v->name_labels[i], ui_i18n_tr_literal(k_self_names[i]));
        }
    }
    if(st != NULL) {
        bs_self_test_view_apply_states(v, st->self_test_items);
    }
    if(v->confirm_label != NULL) {
        lv_label_set_text(v->confirm_label, ui_i18n_tr_literal("Confirm"));
    }
}

/*
 * drawer_view.c —— BS7535 方案A 左侧单抽屉引擎实现。
 */
#include "ui/products/bs7535/views/drawer_view.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

void bs_drawer_view_init(bs_drawer_view_t * v, lv_obj_t * main_screen)
{
    if(v == NULL || main_screen == NULL) return;
    memset(v, 0, sizeof(*v));
    const bs_fonts_t * f = bs_fonts();

    v->root = bs_glass_box_create(main_screen, BS_DRAWER_W, BS_DRAWER_H,
                                  BS_COL_DRAWER_BG, BS_OPA_DRAWER_BG, BS_RADIUS_PANEL);
    lv_obj_set_pos(v->root, BS_DRAWER_X, BS_DRAWER_Y);
    lv_obj_set_hidden(v->root, true);

    /* ---- Header ---- */
    lv_obj_t * hdr = bs_panel_create(v->root);
    lv_obj_set_size(hdr, BS_DRAWER_W - 2 * BS_DRAWER_PAD_X, BS_DRAWER_HDR_H);
    lv_obj_set_pos(hdr, BS_DRAWER_PAD_X, 10);
    lv_obj_set_style_border_side(hdr, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(hdr, 1, 0);
    lv_obj_set_style_border_color(hdr, lv_color_hex(BS_COL_DIVIDER), 0);

    v->hdr_icon = bs_icon_create(hdr, BS_ICON_GEAR, 24, 24, lv_color_hex(BS_COL_ACCENT));
    lv_obj_align(v->hdr_icon, LV_ALIGN_LEFT_MID, 0, 0);

    v->hdr_title = lv_label_create(hdr);
    lv_obj_set_style_text_font(v->hdr_title, f->med_22, 0);
    lv_obj_set_style_text_color(v->hdr_title, lv_color_hex(BS_COL_ACCENT), 0);
    lv_label_set_long_mode(v->hdr_title, LV_LABEL_LONG_DOT);
    lv_obj_set_width(v->hdr_title, 220);
    lv_obj_align(v->hdr_title, LV_ALIGN_LEFT_MID, 32, 0);

    v->hdr_tag = lv_label_create(hdr);
    lv_obj_set_style_text_font(v->hdr_tag, f->reg_14, 0);
    lv_obj_set_style_text_color(v->hdr_tag, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
    lv_obj_align(v->hdr_tag, LV_ALIGN_RIGHT_MID, -12, 0);

    /* ---- Scrollable Row List ---- */
    v->row_list = bs_panel_create(v->root);
    lv_obj_set_size(v->row_list, BS_DRAWER_W - 2 * BS_DRAWER_PAD_X, BS_DRAWER_LIST_H);
    lv_obj_set_pos(v->row_list, BS_DRAWER_PAD_X, BS_DRAWER_LIST_Y);
    lv_obj_set_scrollable(v->row_list, true);
    lv_obj_set_scroll_dir(v->row_list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(v->row_list, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_flex_flow(v->row_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->row_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(v->row_list, BS_DRAWER_ROW_GAP, 0);

    for(uint8_t i = 0; i < BS_DRAWER_MAX_ROWS; i++) {
        bs_drawer_row_t * r = &v->rows[i];
        r->slot_idx = i;
        r->root = lv_obj_create(v->row_list);
        lv_obj_set_size(r->root, BS_DRAWER_ROW_W, BS_DRAWER_ROW_H);
        lv_obj_set_scrollable(r->root, false);
        lv_obj_set_style_radius(r->root, BS_RADIUS_ROW, 0);
        lv_obj_set_style_pad_all(r->root, 0, 0);
        lv_obj_set_style_outline_width(r->root, 0, 0);
        lv_obj_set_style_bg_opa(r->root, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(r->root, 0, 0);

        r->icon = bs_icon_create(r->root, BS_ICON_NONE, 22, 22, lv_color_hex(BS_COL_TEXT_SECONDARY));
        lv_obj_align(r->icon, LV_ALIGN_LEFT_MID, 12, 0);

        r->label = lv_label_create(r->root);
        lv_obj_set_style_text_font(r->label, f->med_18, 0);
        lv_obj_set_style_text_color(r->label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
        lv_label_set_long_mode(r->label, LV_LABEL_LONG_DOT);
        lv_obj_set_width(r->label, 164);
        lv_obj_align(r->label, LV_ALIGN_LEFT_MID, 44, 0);

        r->chevron = bs_icon_create(r->root, BS_ICON_CHEVRON_R, 14, 16, lv_color_hex(BS_COL_ACCENT));
        lv_obj_align(r->chevron, LV_ALIGN_RIGHT_MID, -14, 0);

        r->sw = bs_switch_create(r->root);
        lv_obj_align(r->sw.root, LV_ALIGN_RIGHT_MID, -14, 0);

        /* 紧凑自适应右值组: 仅锁定态显示左右实心三角，紧贴数值消除多余留白 */
        r->value_box = bs_panel_create(r->root);
        lv_obj_set_size(r->value_box, LV_SIZE_CONTENT, 32);
        lv_obj_set_flex_flow(r->value_box, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(r->value_box, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(r->value_box, 8, 0);
        lv_obj_align(r->value_box, LV_ALIGN_RIGHT_MID, -14, 0);

        r->left_arrow = bs_icon_create(r->value_box, BS_ICON_TRI_L, 12, 14, lv_color_hex(BS_COL_AMBER));

        r->value_label = lv_label_create(r->value_box);
        lv_obj_set_style_text_font(r->value_label, f->med_18, 0);
        lv_obj_set_style_text_color(r->value_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
        lv_label_set_long_mode(r->value_label, LV_LABEL_LONG_CLIP);
        lv_obj_set_width(r->value_label, LV_SIZE_CONTENT);
        lv_obj_set_style_max_width(r->value_label, 108, 0);

        r->right_arrow = bs_icon_create(r->value_box, BS_ICON_TRI_R, 12, 14, lv_color_hex(BS_COL_AMBER));

        r->action_pill = bs_pill_create(r->root, 84, 30, BS_COL_ACCENT, 34U,
                                        BS_COL_ACCENT, LV_OPA_COVER, "", f->med_16, BS_COL_ACCENT);
        lv_obj_align(r->action_pill.root, LV_ALIGN_RIGHT_MID, -14, 0);

        lv_obj_set_hidden(r->root, true);
    }
}

void bs_drawer_view_deinit(bs_drawer_view_t * v)
{
    if(v == NULL) return;
    memset(v, 0, sizeof(*v));
}

void bs_drawer_set_visible(bs_drawer_view_t * v, bool visible)
{
    if(v == NULL || v->root == NULL) return;
    lv_obj_set_hidden(v->root, !visible);
}

void bs_drawer_set_header(bs_drawer_view_t * v, bs_icon_id_t icon,
                          const char * title, const char * tag)
{
    if(v == NULL || v->root == NULL) return;
    bs_icon_set_id(v->hdr_icon, icon);
    lv_label_set_text(v->hdr_title, title ? title : "");
    lv_label_set_text(v->hdr_tag, tag ? tag : "");
}

void bs_drawer_config_row(bs_drawer_view_t * v, uint8_t slot_idx,
                          bs_row_kind_t kind, bs_icon_id_t icon,
                          const char * label, const char * value_text,
                          bool sw_checked, bool focused, bool lock_edit,
                          bool indented)
{
    if(v == NULL || slot_idx >= BS_DRAWER_MAX_ROWS) return;
    bs_drawer_row_t * r = &v->rows[slot_idx];

    if(indented) {
        lv_obj_set_width(r->root, BS_DRAWER_ROW_W - 28);
        lv_obj_set_style_margin_left(r->root, 28, 0);
        lv_obj_set_hidden(r->icon, true);
        lv_obj_align(r->label, LV_ALIGN_LEFT_MID, 18, 0);
        lv_obj_set_width(r->label, 160);
    } else {
        lv_obj_set_width(r->root, BS_DRAWER_ROW_W);
        lv_obj_set_style_margin_left(r->root, 0, 0);
        bs_icon_set_id(r->icon, icon);
        lv_obj_set_hidden(r->icon, false);
        lv_obj_align(r->label, LV_ALIGN_LEFT_MID, 44, 0);
        lv_obj_set_width(r->label, 164);
    }
    lv_label_set_text(r->label, label ? label : "");

    /* 先全部隐藏右侧可互换部件 */
    lv_obj_set_hidden(r->chevron, true);
    lv_obj_set_hidden(r->sw.root, true);
    lv_obj_set_hidden(r->value_box, true);
    lv_obj_set_hidden(r->left_arrow, true);
    lv_obj_set_hidden(r->right_arrow, true);
    lv_obj_set_hidden(r->value_label, true);
    lv_obj_set_hidden(r->action_pill.root, true);

    bool is_danger = (kind == BS_ROW_DANGER);
    bool is_lock = lock_edit && focused && (kind == BS_ROW_VALUE);
    const bs_fonts_t * f = bs_fonts();

    /* 背景与描边态 */
    if(is_lock) {
        lv_obj_set_style_bg_color(r->root, lv_color_hex(BS_COL_AMBER), 0);
        lv_obj_set_style_bg_opa(r->root, BS_OPA_ROW_LOCK, 0);
        lv_obj_set_style_border_side(r->root, LV_BORDER_SIDE_FULL, 0);
        lv_obj_set_style_border_color(r->root, lv_color_hex(BS_COL_AMBER), 0);
        lv_obj_set_style_border_width(r->root, BS_BORDER_FOCUS, 0);
        lv_obj_set_style_radius(r->root, BS_RADIUS_ROW, 0);
    } else if(is_danger && focused) {
        lv_obj_set_style_bg_color(r->root, lv_color_hex(BS_COL_DANGER), 0);
        lv_obj_set_style_bg_opa(r->root, BS_OPA_ROW_DANGER, 0);
        lv_obj_set_style_border_side(r->root, LV_BORDER_SIDE_FULL, 0);
        lv_obj_set_style_border_color(r->root, lv_color_hex(BS_COL_DANGER), 0);
        lv_obj_set_style_border_width(r->root, BS_BORDER_FOCUS, 0);
        lv_obj_set_style_radius(r->root, BS_RADIUS_ROW, 0);
    } else if(is_danger) {
        lv_obj_set_style_bg_color(r->root, lv_color_hex(BS_COL_DANGER), 0);
        lv_obj_set_style_bg_opa(r->root, BS_OPA_ROW_DANGER, 0);
        lv_obj_set_style_border_side(r->root, LV_BORDER_SIDE_FULL, 0);
        lv_obj_set_style_border_width(r->root, 0, 0);
        lv_obj_set_style_radius(r->root, BS_RADIUS_ROW, 0);
    } else if(focused) {
        lv_obj_set_style_bg_color(r->root, lv_color_hex(BS_COL_ACCENT), 0);
        lv_obj_set_style_bg_opa(r->root, BS_OPA_ROW_FOCUS, 0);
        lv_obj_set_style_border_side(r->root, LV_BORDER_SIDE_FULL, 0);
        lv_obj_set_style_border_color(r->root, lv_color_hex(BS_COL_ACCENT), 0);
        lv_obj_set_style_border_width(r->root, BS_BORDER_FOCUS, 0);
        lv_obj_set_style_radius(r->root, BS_RADIUS_ROW, 0);
    } else if(indented) {
        lv_obj_set_style_bg_color(r->root, lv_color_hex(BS_COL_SURFACE_DARK), 0);
        lv_obj_set_style_bg_opa(r->root, 64U, 0);
        lv_obj_set_style_border_side(r->root, LV_BORDER_SIDE_LEFT, 0);
        lv_obj_set_style_border_color(r->root, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);
        lv_obj_set_style_border_width(r->root, 2, 0);
        lv_obj_set_style_radius(r->root, 4, 0);
    } else {
        lv_obj_set_style_bg_opa(r->root, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_side(r->root, LV_BORDER_SIDE_FULL, 0);
        lv_obj_set_style_border_width(r->root, 0, 0);
        lv_obj_set_style_radius(r->root, BS_RADIUS_ROW, 0);
    }

    lv_color_t icon_col = lv_color_hex(
        is_lock ? BS_COL_AMBER :
        (is_danger ? BS_COL_DANGER :
        (focused ? BS_COL_ACCENT : BS_COL_TEXT_SECONDARY)));
    bs_icon_set_color(r->icon, icon_col);
    lv_obj_set_style_text_color(
        r->label,
        lv_color_hex((indented && !focused && !is_lock) ? BS_COL_TEXT_SECONDARY : BS_COL_TEXT_PRIMARY),
        0);

    switch(kind) {
        case BS_ROW_SUBMENU:
            lv_obj_set_hidden(r->chevron, false);
            if(value_text != NULL && value_text[0] != '\0') {
                lv_label_set_text(r->value_label, value_text);
                lv_obj_set_style_text_font(r->value_label, f->med_18, 0);
                lv_obj_set_style_text_color(r->value_label, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
                lv_obj_set_style_max_width(r->value_label, 108, 0);
                lv_obj_align(r->value_box, LV_ALIGN_RIGHT_MID, -34, 0);
                lv_obj_set_hidden(r->value_label, false);
                lv_obj_set_hidden(r->value_box, false);
            }
            break;

        case BS_ROW_TOGGLE:
            bs_switch_set_checked(&r->sw, sw_checked);
            lv_obj_set_hidden(r->sw.root, false);
            break;

        case BS_ROW_VALUE:
            lv_label_set_text(r->value_label, value_text ? value_text : "");
            lv_obj_align(r->value_box, LV_ALIGN_RIGHT_MID, -14, 0);
            lv_obj_set_style_max_width(r->value_label, 108, 0);
            lv_obj_set_hidden(r->value_label, false);
            lv_obj_set_hidden(r->value_box, false);
            if(is_lock) {
                lv_obj_set_hidden(r->left_arrow, false);
                lv_obj_set_hidden(r->right_arrow, false);
                lv_obj_set_style_text_font(r->value_label, f->semi_18, 0);
                lv_obj_set_style_text_color(r->value_label, lv_color_hex(BS_COL_AMBER), 0);
            } else {
                lv_obj_set_style_text_font(r->value_label, f->med_18, 0);
                lv_obj_set_style_text_color(r->value_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
            }
            break;

        case BS_ROW_INFO:
            lv_label_set_text(r->value_label, value_text ? value_text : "");
            lv_obj_align(r->value_box, LV_ALIGN_RIGHT_MID, -14, 0);
            lv_obj_set_style_text_font(r->value_label, f->med_18, 0);
            lv_obj_set_style_text_color(r->value_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
            lv_obj_set_style_max_width(r->value_label, 132, 0);
            lv_obj_set_hidden(r->value_label, false);
            lv_obj_set_hidden(r->value_box, false);
            break;

        case BS_ROW_ACTION:
            /* 动作值为空时不显示胶囊，只保留图标与名称。 */
            if(value_text == NULL || value_text[0] == '\0') break;
            lv_label_set_text(r->action_pill.label, value_text);
            lv_obj_set_style_bg_color(r->action_pill.root, lv_color_hex(BS_COL_ACCENT), 0);
            lv_obj_set_style_border_color(r->action_pill.root, lv_color_hex(BS_COL_ACCENT), 0);
            lv_obj_set_style_text_color(r->action_pill.label, lv_color_hex(BS_COL_ACCENT), 0);
            lv_obj_set_hidden(r->action_pill.root, false);
            break;

        case BS_ROW_DANGER:
            lv_label_set_text(r->action_pill.label, value_text ? value_text : "");
            lv_obj_set_style_bg_color(r->action_pill.root, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_style_border_color(r->action_pill.root, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_style_text_color(r->action_pill.label, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_hidden(r->action_pill.root, false);
            break;
    }

    lv_obj_set_hidden(r->root, false);
}

void bs_drawer_set_visible_rows(bs_drawer_view_t * v, uint8_t count, uint8_t focus_slot)
{
    if(v == NULL) return;
    if(count > BS_DRAWER_MAX_ROWS) count = BS_DRAWER_MAX_ROWS;
    v->visible_count = count;
    for(uint8_t i = count; i < BS_DRAWER_MAX_ROWS; i++) {
        lv_obj_set_hidden(v->rows[i].root, true);
    }
    if(count > 0U && focus_slot < count) {
        lv_obj_scroll_to_view(v->rows[focus_slot].root, LV_ANIM_OFF);
    }
}

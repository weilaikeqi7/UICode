/*
 * components.c —— BS7535 方案A 基础组件工厂实现。
 */
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

lv_obj_t * bs_panel_create(lv_obj_t * parent)
{
    lv_obj_t * p = lv_obj_create(parent);
    lv_obj_set_size(p, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_scrollable(p, false);
    lv_obj_set_clickable(p, false);
    lv_obj_set_style_radius(p, 0, 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(p, 0, 0);
    lv_obj_set_style_outline_width(p, 0, 0);
    lv_obj_set_style_shadow_width(p, 0, 0);
    lv_obj_set_style_pad_all(p, 0, 0);
    lv_obj_set_style_pad_row(p, 0, 0);
    lv_obj_set_style_pad_column(p, 0, 0);
    return p;
}

lv_obj_t * bs_glass_box_create(lv_obj_t * parent, int32_t w, int32_t h,
                               uint32_t bg_hex, lv_opa_t bg_opa, int32_t radius)
{
    lv_obj_t * box = bs_panel_create(parent);
    lv_obj_set_size(box, w, h);
    lv_obj_set_style_radius(box, radius, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(bg_hex), 0);
    lv_obj_set_style_bg_opa(box, bg_opa, 0);
    lv_obj_set_style_border_width(box, BS_BORDER_THIN, 0);
    lv_obj_set_style_border_color(box, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);
    lv_obj_set_style_border_opa(box, LV_OPA_COVER, 0);
    return box;
}

bs_pill_t bs_pill_create(lv_obj_t * parent, int32_t w, int32_t h,
                         uint32_t bg_hex, lv_opa_t bg_opa,
                         uint32_t border_hex, lv_opa_t border_opa,
                         const char * text, const lv_font_t * font, uint32_t text_hex)
{
    bs_pill_t pill;
    pill.root = bs_panel_create(parent);
    lv_obj_set_size(pill.root, w, h);
    lv_obj_set_style_radius(pill.root, BS_RADIUS_PILL, 0);
    lv_obj_set_style_bg_color(pill.root, lv_color_hex(bg_hex), 0);
    lv_obj_set_style_bg_opa(pill.root, bg_opa, 0);
    lv_obj_set_style_border_width(pill.root, (border_opa > 0) ? BS_BORDER_THIN : 0, 0);
    lv_obj_set_style_border_color(pill.root, lv_color_hex(border_hex), 0);
    lv_obj_set_style_border_opa(pill.root, border_opa, 0);

    pill.label = lv_label_create(pill.root);
    lv_obj_center(pill.label);
    lv_label_set_text(pill.label, text ? text : "");
    if(font != NULL) lv_obj_set_style_text_font(pill.label, font, 0);
    lv_obj_set_style_text_color(pill.label, lv_color_hex(text_hex), 0);
    return pill;
}

bs_switch_t bs_switch_create_sized(lv_obj_t * parent, int32_t w, int32_t h)
{
    bs_switch_t sw;
    sw.checked = false;
    sw.root = bs_panel_create(parent);
    lv_obj_set_size(sw.root, w, h);
    lv_obj_set_style_radius(sw.root, h / 2, 0);
    lv_obj_set_style_border_width(sw.root, 1, 0);

    int32_t pad = (h >= 24) ? 4 : 3;
    int32_t knob_d = h - pad * 2;
    if(knob_d < 6) knob_d = 6;
    sw.knob = bs_panel_create(sw.root);
    lv_obj_set_size(sw.knob, knob_d, knob_d);
    lv_obj_set_style_radius(sw.knob, knob_d / 2, 0);
    lv_obj_set_style_bg_opa(sw.knob, LV_OPA_COVER, 0);

    bs_switch_set_checked(&sw, false);
    return sw;
}

bs_switch_t bs_switch_create(lv_obj_t * parent)
{
    return bs_switch_create_sized(parent, BS_SW_W, BS_SW_H);
}

void bs_switch_set_checked(bs_switch_t * sw, bool checked)
{
    if(sw == NULL || sw->root == NULL || sw->knob == NULL) return;
    sw->checked = checked;
    int32_t h = lv_obj_get_style_height(sw->root, 0);
    int32_t pad = (h >= 24) ? 4 : 3;
    if(checked) {
        lv_obj_set_style_bg_color(sw->root, lv_color_hex(BS_COL_ACCENT), 0);
        lv_obj_set_style_bg_opa(sw->root, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(sw->root, lv_color_hex(BS_COL_ACCENT), 0);
        lv_obj_set_style_bg_color(sw->knob, lv_color_hex(BS_COL_TEXT_DARK), 0);
        lv_obj_align(sw->knob, LV_ALIGN_RIGHT_MID, -pad, 0);
    } else {
        lv_obj_set_style_bg_color(sw->root, lv_color_hex(BS_COL_SURFACE_DARK), 0);
        lv_obj_set_style_bg_opa(sw->root, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(sw->root, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);
        lv_obj_set_style_bg_color(sw->knob, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
        lv_obj_align(sw->knob, LV_ALIGN_LEFT_MID, pad, 0);
    }
}

bs_button_t bs_button_create(lv_obj_t * parent, int32_t w, int32_t h,
                             const char * text, bool danger_style)
{
    bs_button_t btn;
    btn.root = lv_obj_create(parent);
    lv_obj_set_size(btn.root, w, h);
    lv_obj_set_scrollable(btn.root, false);
    lv_obj_set_style_radius(btn.root, BS_RADIUS_ROW, 0);
    lv_obj_set_style_pad_all(btn.root, 0, 0);
    lv_obj_set_style_outline_width(btn.root, 0, 0);

    btn.label = lv_label_create(btn.root);
    lv_obj_center(btn.label);
    lv_label_set_text(btn.label, text ? text : "");
    lv_obj_set_style_text_font(btn.label, bs_fonts()->med_18, 0);

    bs_button_set_danger(&btn, danger_style);
    return btn;
}

void bs_button_set_danger(bs_button_t * btn, bool danger_style)
{
    if(btn == NULL || btn->root == NULL || btn->label == NULL) return;
    uint32_t focus_col = danger_style ? BS_COL_DANGER : BS_COL_ACCENT;
    uint32_t bg_idle = danger_style ? BS_COL_DANGER : BS_COL_SURFACE_DARK;
    lv_opa_t opa_idle = danger_style ? 36U : 220U;

    lv_obj_set_style_bg_color(btn->root, lv_color_hex(bg_idle), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn->root, opa_idle, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(btn->root, BS_BORDER_THIN, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(btn->root, lv_color_hex(BS_COL_BORDER_SUBTLE), LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_bg_color(btn->root, lv_color_hex(focus_col), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(btn->root, 55U, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(btn->root, BS_BORDER_FOCUS, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(btn->root, lv_color_hex(focus_col), LV_PART_MAIN | LV_STATE_FOCUSED);

    lv_obj_set_style_text_color(btn->label,
                                lv_color_hex(danger_style ? BS_COL_DANGER : BS_COL_TEXT_PRIMARY),
                                0);
}

void bs_button_set_primary(bs_button_t * btn, bool primary_style)
{
    if(btn == NULL || btn->root == NULL || btn->label == NULL) return;
    if(!primary_style) {
        bs_button_set_danger(btn, false);
        lv_obj_set_style_text_font(btn->label, bs_fonts()->med_20, 0);
        return;
    }
    lv_obj_set_style_bg_color(btn->root, lv_color_hex(BS_COL_ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn->root, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(btn->root, BS_BORDER_THIN, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(btn->root, lv_color_hex(BS_COL_ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_bg_color(btn->root, lv_color_hex(BS_COL_ACCENT), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(btn->root, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(btn->root, BS_BORDER_FOCUS, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(btn->root, lv_color_hex(BS_COL_TEXT_PRIMARY), LV_PART_MAIN | LV_STATE_FOCUSED);

    lv_obj_set_style_text_font(btn->label, bs_fonts()->semi_20, 0);
    lv_obj_set_style_text_color(btn->label, lv_color_hex(BS_COL_TEXT_DARK), 0);
}

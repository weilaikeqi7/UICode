/*
 * attitude_view.c —— BS7535 方案A 左侧横滚弧线与右侧俯仰标尺实现。
 */
#include "ui/products/bs7535/views/attitude_view.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/bs_icons.h"
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

#define BS_ROLL_ZERO_ROTATION 10

static const char * k_roll_labels[] = {
    "     ", "   -160", "     ", "   -140", "     ", "   -120", "     ", "   -100", "     ", "   -80",
    "     ", "   -60",  "     ", "   -40",  "     ", "   -20",  "     ", "   0",    "     ", "   20",
    "     ", "   40",   "     ", "   60",   "     ", "   80",   "     ", "   100",  "     ", "   120",
    "     ", "   140",  "     ", "   160",  "     ", "   180",  NULL
};

static const char * k_pitch_labels[] = {
    "     ", "-80  ", "     ", "-60  ", "     ", "-40  ", "     ",
    "-20  ", "     ", "0  ",   "     ", "20  ",  "     ", "40  ",
    "     ", "60  ",  "     ", "80  ",  "     ", NULL
};

static void style_degree_box(lv_obj_t * box)
{
    lv_obj_set_size(box, LV_SIZE_CONTENT, BS_ATT_LABEL_H);
    lv_obj_set_style_radius(box, BS_ATT_BOX_RADIUS, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(BS_COL_HUD_BG), 0);
    lv_obj_set_style_bg_opa(box, BS_OPA_ATT_BOX_BG, 0);
    lv_obj_set_style_border_color(box, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_style_border_opa(box, 180U, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_pad_hor(box, 10, 0);
    lv_obj_set_style_pad_ver(box, 4, 0);
}

void bs_attitude_view_init(bs_attitude_view_t * v, lv_obj_t * main_screen)
{
    if(v == NULL || main_screen == NULL) return;
    memset(v, 0, sizeof(*v));
    const bs_fonts_t * f = bs_fonts();

    /* ---- 1. 左侧横滚 Roll ---- */
    v->roll_box = bs_panel_create(main_screen);
    lv_obj_set_size(v->roll_box, BS_ATT_ROLL_W, BS_ATT_ROLL_H);
    lv_obj_align(v->roll_box, LV_ALIGN_LEFT_MID, BS_ATT_ROLL_X, 0);

    v->roll_scale_box = bs_panel_create(v->roll_box);
    lv_obj_set_size(v->roll_scale_box, BS_ATT_ROLL_SCALE_BOX_W, BS_ATT_ROLL_SCALE_BOX_H);
    lv_obj_align(v->roll_scale_box, LV_ALIGN_TOP_RIGHT, 0, 0);

    v->roll_label_box = bs_panel_create(v->roll_box);
    style_degree_box(v->roll_label_box);
    lv_obj_align(v->roll_label_box, LV_ALIGN_BOTTOM_LEFT, BS_ATT_ROLL_LABEL_X, 0);

    v->roll_label = lv_label_create(v->roll_label_box);
    lv_obj_center(v->roll_label);
    lv_label_set_text(v->roll_label, "0°");
    lv_obj_set_style_text_color(v->roll_label, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_style_text_font(v->roll_label, f->semi_20, 0);

    v->roll_arrow = bs_icon_create(v->roll_box, BS_ICON_ARROW_R, 14, 16, lv_color_hex(BS_COL_AMBER));
    lv_obj_set_align(v->roll_arrow, LV_ALIGN_LEFT_MID);

    v->roll_scale = lv_scale_create(v->roll_scale_box);
    lv_obj_set_size(v->roll_scale, BS_ATT_ROLL_ARC_D, BS_ATT_ROLL_ARC_D);
    lv_obj_set_align(v->roll_scale, LV_ALIGN_LEFT_MID);
    lv_scale_set_mode(v->roll_scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_total_tick_count(v->roll_scale, 181);
    lv_scale_set_major_tick_every(v->roll_scale, 5);
    lv_scale_set_label_show(v->roll_scale, true);
    lv_scale_set_text_src(v->roll_scale, k_roll_labels);

    lv_style_init(&v->roll_ind_style);
    lv_style_set_text_font(&v->roll_ind_style, f->med_16);
    lv_style_set_text_color(&v->roll_ind_style, lv_color_hex(BS_COL_TEXT_PRIMARY));
    lv_style_set_line_color(&v->roll_ind_style, lv_color_hex(BS_COL_ACCENT));
    lv_style_set_line_opa(&v->roll_ind_style, LV_OPA_COVER);
    lv_style_set_length(&v->roll_ind_style, BS_ATT_TICK_MAJOR);
    lv_style_set_line_width(&v->roll_ind_style, 2);
    lv_obj_add_style(v->roll_scale, &v->roll_ind_style, LV_PART_INDICATOR);

    lv_style_init(&v->roll_minor_style);
    lv_style_set_line_color(&v->roll_minor_style, lv_color_hex(BS_COL_TEXT_SECONDARY));
    lv_style_set_line_opa(&v->roll_minor_style, LV_OPA_COVER);
    lv_style_set_length(&v->roll_minor_style, BS_ATT_TICK_MINOR);
    lv_style_set_line_width(&v->roll_minor_style, 2);
    lv_obj_add_style(v->roll_scale, &v->roll_minor_style, LV_PART_ITEMS);

    lv_style_init(&v->roll_main_style);
    lv_style_set_arc_width(&v->roll_main_style, 0);
    lv_obj_add_style(v->roll_scale, &v->roll_main_style, LV_PART_MAIN);

    lv_scale_set_angle_range(v->roll_scale, 360);
    lv_scale_set_rotation(v->roll_scale, BS_ROLL_ZERO_ROTATION);
    lv_obj_align_to(v->roll_arrow, v->roll_scale, LV_ALIGN_OUT_LEFT_MID, BS_ATT_ROLL_ARROW_DX, 0);

    /* ---- 2. 右侧俯仰 Pitch ---- */
    v->pitch_box = bs_panel_create(main_screen);
    lv_obj_set_size(v->pitch_box, BS_ATT_PITCH_W, BS_ATT_PITCH_H);
    lv_obj_align(v->pitch_box, LV_ALIGN_RIGHT_MID, BS_ATT_PITCH_X, 0);

    v->pitch_scale_box = bs_panel_create(v->pitch_box);
    lv_obj_set_size(v->pitch_scale_box, lv_pct(100), BS_ATT_PITCH_SCALE_BOX_H);
    lv_obj_align(v->pitch_scale_box, LV_ALIGN_TOP_MID, 0, 0);

    v->pitch_label_box = bs_panel_create(v->pitch_box);
    style_degree_box(v->pitch_label_box);
    lv_obj_align(v->pitch_label_box, LV_ALIGN_BOTTOM_MID, 0, 0);

    v->pitch_label = lv_label_create(v->pitch_label_box);
    lv_obj_center(v->pitch_label);
    lv_label_set_text(v->pitch_label, "0°");
    lv_obj_set_style_text_color(v->pitch_label, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_style_text_font(v->pitch_label, f->semi_20, 0);

    v->pitch_arrow = bs_icon_create(v->pitch_box, BS_ICON_ARROW_L, 14, 16, lv_color_hex(BS_COL_AMBER));
    lv_obj_set_align(v->pitch_arrow, LV_ALIGN_RIGHT_MID);

    v->pitch_scale = lv_scale_create(v->pitch_scale_box);
    lv_obj_set_size(v->pitch_scale, BS_ATT_PITCH_SCALE_W, BS_ATT_PITCH_SCALE_H);
    lv_scale_set_mode(v->pitch_scale, LV_SCALE_MODE_VERTICAL_LEFT);
    lv_obj_set_align(v->pitch_scale, LV_ALIGN_CENTER);
    lv_scale_set_range(v->pitch_scale, -90, 90);
    lv_scale_set_total_tick_count(v->pitch_scale, 91);
    lv_scale_set_major_tick_every(v->pitch_scale, 5);
    lv_scale_set_label_show(v->pitch_scale, true);
    lv_scale_set_text_src(v->pitch_scale, k_pitch_labels);

    lv_style_init(&v->pitch_ind_style);
    lv_style_set_text_font(&v->pitch_ind_style, f->med_16);
    lv_style_set_text_color(&v->pitch_ind_style, lv_color_hex(BS_COL_TEXT_PRIMARY));
    lv_style_set_line_color(&v->pitch_ind_style, lv_color_hex(BS_COL_ACCENT));
    lv_style_set_line_opa(&v->pitch_ind_style, LV_OPA_COVER);
    lv_style_set_length(&v->pitch_ind_style, BS_ATT_TICK_MAJOR);
    lv_style_set_line_width(&v->pitch_ind_style, 2);
    lv_obj_add_style(v->pitch_scale, &v->pitch_ind_style, LV_PART_INDICATOR);

    lv_style_init(&v->pitch_minor_style);
    lv_style_set_line_color(&v->pitch_minor_style, lv_color_hex(BS_COL_TEXT_SECONDARY));
    lv_style_set_line_opa(&v->pitch_minor_style, LV_OPA_COVER);
    lv_style_set_length(&v->pitch_minor_style, BS_ATT_TICK_MINOR);
    lv_style_set_line_width(&v->pitch_minor_style, 2);
    lv_obj_add_style(v->pitch_scale, &v->pitch_minor_style, LV_PART_ITEMS);

    lv_style_init(&v->pitch_main_style);
    lv_style_set_line_width(&v->pitch_main_style, 0);
    lv_obj_add_style(v->pitch_scale, &v->pitch_main_style, LV_PART_MAIN);

    lv_obj_align_to(v->pitch_arrow, v->pitch_scale, LV_ALIGN_OUT_RIGHT_MID, BS_ATT_PITCH_ARROW_DX, 0);
    lv_obj_update_layout(v->pitch_scale);
    int32_t h = lv_obj_get_height(v->pitch_scale);
    v->pitch_px_per_deg = (h > 0) ? ((float)h / 180.0f) : 0.0f;
    v->pitch_initialized = true;
    v->styles_inited = true;
}

void bs_attitude_view_deinit(bs_attitude_view_t * v)
{
    if(v == NULL) return;
    if(v->styles_inited) {
        lv_style_reset(&v->roll_ind_style);
        lv_style_reset(&v->roll_minor_style);
        lv_style_reset(&v->roll_main_style);
        lv_style_reset(&v->pitch_ind_style);
        lv_style_reset(&v->pitch_minor_style);
        lv_style_reset(&v->pitch_main_style);
        v->styles_inited = false;
    }
    memset(v, 0, sizeof(*v));
}

void bs_attitude_update(bs_attitude_view_t * v, float roll_deg, float pitch_deg)
{
    if(v == NULL) return;

    if(v->roll_scale != NULL) {
        if(roll_deg > 180.0f) roll_deg = 180.0f;
        if(roll_deg < -180.0f) roll_deg = -180.0f;
        lv_scale_set_rotation(v->roll_scale, BS_ROLL_ZERO_ROTATION - (int32_t)roll_deg);
        if(v->roll_label != NULL) {
            lv_label_set_text_fmt(v->roll_label, "%.1f°", (double)roll_deg);
        }
    }

    if(v->pitch_scale != NULL && v->pitch_initialized && v->pitch_px_per_deg > 0.0f) {
        if(pitch_deg > 90.0f) pitch_deg = 90.0f;
        if(pitch_deg < -90.0f) pitch_deg = -90.0f;
        lv_obj_set_y(v->pitch_scale, (int32_t)(pitch_deg * v->pitch_px_per_deg));
        if(v->pitch_label != NULL) {
            lv_label_set_text_fmt(v->pitch_label, "%.1f°", (double)pitch_deg);
        }
    }
}

void bs_attitude_sync_visibility(bs_attitude_view_t * v, const bs_state_t * st)
{
    if(v == NULL || st == NULL) return;
    /* 手动去坏点页采用专用精简界面，只显示底栏红外校准菜单，
     * 横滚与俯仰都让位于校准画面。 */
    bool base_ok = st->tilt_on && st->osd_all_on && !st->self_test_active &&
                   !st->in_playback_page && !st->in_fullscreen_play &&
                   (st->page != BS_PAGE_COMPASS_CAL) &&
                   (st->page != BS_PAGE_IR_BADPIXEL);
    /* 左抽屉打开时隐藏横滚避让；无抽屉的拍照录像页保留横滚。 */
    bool roll_vis = base_ok &&
                    (st->page == BS_PAGE_LIVE ||
                     st->page == BS_PAGE_CAPTURE);
    bool pitch_vis = base_ok;

    if(v->roll_box != NULL) lv_obj_set_hidden(v->roll_box, !roll_vis);
    if(v->pitch_box != NULL) lv_obj_set_hidden(v->pitch_box, !pitch_vis);
}

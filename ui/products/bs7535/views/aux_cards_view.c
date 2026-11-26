/*
 * aux_cards_view.c —— BS7535 方案A 互斥辅助浮层实现。
 */
#include "ui/products/bs7535/views/aux_cards_view.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

static lv_obj_t * make_card_line(lv_obj_t * parent, int32_t y, const lv_font_t * font, uint32_t hex)
{
    lv_obj_t * lbl = lv_label_create(parent);
    lv_obj_set_style_text_font(lbl, font, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(hex), 0);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
    lv_obj_set_width(lbl, 460);
    lv_obj_set_pos(lbl, 24, y);
    return lbl;
}

void bs_aux_cards_view_init(bs_aux_cards_view_t * v, lv_obj_t * main_screen)
{
    if(v == NULL || main_screen == NULL) return;
    memset(v, 0, sizeof(*v));
    const bs_fonts_t * f = bs_fonts();

    /* 1. NucStatusCard (A21) */
    v->nuc_card = bs_glass_box_create(main_screen, BS_AUX_CARD_W, 250,
                                      BS_COL_CARD_BG, BS_OPA_CARD_BG, BS_RADIUS_CARD);
    lv_obj_set_pos(v->nuc_card, BS_AUX_CARD_X, BS_AUX_CARD_Y);
    v->nuc_title = make_card_line(v->nuc_card, 20, f->semi_20, BS_COL_ACCENT);
    v->nuc_bp_cnt = make_card_line(v->nuc_card, 68, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->nuc_bp_thresh = make_card_line(v->nuc_card, 108, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->nuc_hp_val = make_card_line(v->nuc_card, 148, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->nuc_status = make_card_line(v->nuc_card, 192, f->med_18, BS_COL_AMBER);
    lv_obj_set_hidden(v->nuc_card, true);

    /* 2. CalibCard (A17, 屏幕居中) */
    v->calib_card = bs_glass_box_create(main_screen, BS_AUX_CALIB_W, BS_AUX_CALIB_H,
                                        BS_COL_CARD_BG, BS_OPA_CARD_BG, BS_RADIUS_PANEL);
    lv_obj_center(v->calib_card);
    lv_obj_set_style_border_color(v->calib_card, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_style_border_width(v->calib_card, BS_BORDER_FOCUS, 0);

    v->calib_title = lv_label_create(v->calib_card);
    lv_obj_set_style_text_font(v->calib_title, f->semi_24, 0);
    lv_obj_set_style_text_color(v->calib_title, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_align(v->calib_title, LV_ALIGN_TOP_MID, 0, 26);

    v->calib_guide = lv_label_create(v->calib_card);
    lv_obj_set_style_text_font(v->calib_guide, f->reg_18, 0);
    lv_obj_set_style_text_color(v->calib_guide, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_long_mode(v->calib_guide, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(v->calib_guide, 480);
    lv_obj_set_style_text_align(v->calib_guide, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(v->calib_guide, LV_ALIGN_TOP_MID, 0, 86);

    v->calib_bar = lv_bar_create(v->calib_card);
    lv_obj_set_size(v->calib_bar, 460, 20);
    lv_obj_align(v->calib_bar, LV_ALIGN_CENTER, 0, 12);
    lv_bar_set_range(v->calib_bar, 0, 24);
    lv_obj_set_style_bg_color(v->calib_bar, lv_color_hex(BS_COL_SURFACE_DARK), LV_PART_MAIN);
    lv_obj_set_style_bg_color(v->calib_bar, lv_color_hex(BS_COL_ACCENT), LV_PART_INDICATOR);

    v->calib_stats = lv_label_create(v->calib_card);
    lv_obj_set_style_text_font(v->calib_stats, f->med_20, 0);
    lv_obj_set_style_text_color(v->calib_stats, lv_color_hex(BS_COL_AMBER), 0);
    lv_obj_align(v->calib_stats, LV_ALIGN_CENTER, 0, 60);

    v->calib_hint = lv_label_create(v->calib_card);
    lv_obj_set_style_text_font(v->calib_hint, f->reg_16, 0);
    lv_obj_set_style_text_color(v->calib_hint, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
    lv_obj_align(v->calib_hint, LV_ALIGN_BOTTOM_MID, 0, -24);
    lv_obj_set_hidden(v->calib_card, true);

    /* 3. DeviceInfoCard (A23) */
    v->info_card = bs_glass_box_create(main_screen, BS_AUX_INFO_W, 260,
                                       BS_COL_CARD_BG, BS_OPA_CARD_BG, BS_RADIUS_CARD);
    lv_obj_set_pos(v->info_card, BS_AUX_CARD_X, BS_AUX_CARD_Y);
    v->info_title = make_card_line(v->info_card, 20, f->semi_20, BS_COL_ACCENT);
    v->info_ver = make_card_line(v->info_card, 68, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->info_ssid = make_card_line(v->info_card, 110, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->info_pwd = make_card_line(v->info_card, 152, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->info_url = make_card_line(v->info_card, 194, f->reg_16, BS_COL_TEXT_SECONDARY);
    lv_obj_set_hidden(v->info_card, true);

    /* 4. DistanceEditorCard (A11) */
    v->dist_card = bs_glass_box_create(main_screen, BS_AUX_DIST_W, BS_AUX_DIST_H,
                                       BS_COL_CARD_BG, BS_OPA_CARD_BG, BS_RADIUS_CARD);
    lv_obj_set_pos(v->dist_card, BS_AUX_CARD_X, BS_AUX_CARD_Y);
    lv_obj_set_style_border_color(v->dist_card, lv_color_hex(BS_COL_AMBER), 0);
    lv_obj_set_style_border_width(v->dist_card, BS_BORDER_FOCUS, 0);

    v->dist_title = lv_label_create(v->dist_card);
    lv_obj_set_style_text_font(v->dist_title, f->semi_20, 0);
    lv_obj_set_style_text_color(v->dist_title, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_align(v->dist_title, LV_ALIGN_TOP_MID, 0, 22);

    for(uint8_t i = 0; i < 4U; i++) {
        lv_obj_t * box = bs_glass_box_create(v->dist_card, 64, 82,
                                             BS_COL_SURFACE_DARK, LV_OPA_COVER, BS_RADIUS_ROW);
        lv_obj_set_pos(box, 58 + (int32_t)i * 80, 86);
        lv_obj_t * lbl = lv_label_create(box);
        lv_obj_set_style_text_font(lbl, f->semi_32, 0);
        lv_obj_set_style_text_color(lbl, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
        lv_obj_center(lbl);
        lv_label_set_text(lbl, "0");
        v->dist_digit_boxes[i] = box;
        v->dist_digit_labels[i] = lbl;
    }

    v->dist_hint = lv_label_create(v->dist_card);
    lv_obj_set_style_text_font(v->dist_hint, f->reg_16, 0);
    lv_obj_set_style_text_color(v->dist_hint, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
    lv_obj_align(v->dist_hint, LV_ALIGN_BOTTOM_MID, 0, -24);
    lv_obj_set_hidden(v->dist_card, true);

    /* 5. BadPixelCursorOverlay (A21 手动标记坏点十字准星) */
    v->bp_cursor_layer = bs_panel_create(main_screen);
    lv_obj_set_size(v->bp_cursor_layer, BS_SCREEN_W, BS_SCREEN_H);
    lv_obj_set_pos(v->bp_cursor_layer, 0, 0);

    v->bp_cross_h = bs_panel_create(v->bp_cursor_layer);
    lv_obj_set_size(v->bp_cross_h, 64, 2);
    lv_obj_set_style_bg_color(v->bp_cross_h, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_style_bg_opa(v->bp_cross_h, LV_OPA_COVER, 0);
    lv_obj_align(v->bp_cross_h, LV_ALIGN_CENTER, 0, 0);

    v->bp_cross_v = bs_panel_create(v->bp_cursor_layer);
    lv_obj_set_size(v->bp_cross_v, 2, 64);
    lv_obj_set_style_bg_color(v->bp_cross_v, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_style_bg_opa(v->bp_cross_v, LV_OPA_COVER, 0);
    lv_obj_align(v->bp_cross_v, LV_ALIGN_CENTER, 0, 0);

    v->bp_cursor_hint = lv_label_create(v->bp_cursor_layer);
    lv_obj_set_style_text_font(v->bp_cursor_hint, f->med_18, 0);
    lv_obj_set_style_text_color(v->bp_cursor_hint, lv_color_hex(BS_COL_AMBER), 0);
    lv_obj_align(v->bp_cursor_hint, LV_ALIGN_BOTTOM_MID, 0, -90);
    lv_obj_set_hidden(v->bp_cursor_layer, true);
}

void bs_aux_cards_view_deinit(bs_aux_cards_view_t * v)
{
    if(v == NULL) return;
    memset(v, 0, sizeof(*v));
}

void bs_aux_cards_show(bs_aux_cards_view_t * v, bs_aux_card_kind_t kind)
{
    if(v == NULL) return;
    if(v->nuc_card != NULL) lv_obj_set_hidden(v->nuc_card, kind != BS_AUX_NUC_STATUS);
    if(v->calib_card != NULL) lv_obj_set_hidden(v->calib_card, kind != BS_AUX_COMPASS_CAL);
    if(v->info_card != NULL) lv_obj_set_hidden(v->info_card, kind != BS_AUX_DEVICE_INFO);
    if(v->dist_card != NULL) lv_obj_set_hidden(v->dist_card, kind != BS_AUX_DIST_EDITOR);
    if(v->bp_cursor_layer != NULL) lv_obj_set_hidden(v->bp_cursor_layer, kind != BS_AUX_BADPIXEL_CURSOR);
}

void bs_aux_cards_sync(bs_aux_cards_view_t * v, const bs_state_t * st,
                       const int dist_digits[4], uint8_t dist_active_digit)
{
    if(v == NULL || st == NULL) return;

    bs_aux_cards_show(v, st->aux_card);

    if(st->aux_card == BS_AUX_NUC_STATUS) {
        lv_label_set_text(v->nuc_title, ui_i18n_text("nucCardTitle"));
        lv_label_set_text_fmt(v->nuc_bp_cnt, "Bad Pixels: %u", (unsigned)st->bad_pixel_count);
        lv_label_set_text_fmt(v->nuc_bp_thresh, "%s: %u (%u..%u)",
                              ui_i18n_text("bpThreshold"),
                              (unsigned)st->bad_pixel_threshold,
                              (unsigned)st->bad_pixel_min,
                              (unsigned)st->bad_pixel_max);
        lv_label_set_text_fmt(v->nuc_hp_val, "Hot Pixel Corr: %u", (unsigned)st->hot_pixel_correction);
        const char * nuc_k = (st->nuc_status == 1U) ? "toastNucOk" : bs_nuc_mode_key(st->nuc_mode);
        lv_label_set_text(v->nuc_status, ui_i18n_text(nuc_k));
    } else if(st->aux_card == BS_AUX_COMPASS_CAL) {
        lv_label_set_text(v->calib_title, ui_i18n_text("calibTitle"));
        lv_label_set_text(v->calib_guide, ui_i18n_text("calibGuide"));
        uint32_t tot = (st->compass_calib_total > 0U) ? st->compass_calib_total : 24U;
        lv_bar_set_range(v->calib_bar, 0, (int32_t)tot);
        lv_bar_set_value(v->calib_bar, (int32_t)st->compass_calib_pts, LV_ANIM_OFF);
        lv_label_set_text_fmt(v->calib_stats, ui_i18n_text("calibProgress"),
                              (unsigned)st->compass_calib_pts,
                              (unsigned)tot,
                              (unsigned)st->compass_calib_score);
        lv_label_set_text(v->calib_hint, ui_i18n_text("hintBrowse"));
    } else if(st->aux_card == BS_AUX_DEVICE_INFO) {
        lv_label_set_text(v->info_title, ui_i18n_text("infoCardTitle"));
        lv_label_set_text_fmt(v->info_ver, "FW: %s",
                              st->app_version[0] ? st->app_version : "--");
        lv_label_set_text_fmt(v->info_ssid, "SSID: %s",
                              st->wifi_ssid[0] ? st->wifi_ssid : "--");
        lv_label_set_text_fmt(v->info_pwd, "PWD: %s",
                              st->wifi_password[0] ? st->wifi_password : "--");
        lv_label_set_text_fmt(v->info_url, "RTSP: %s",
                              st->wifi_video_url[0] ? st->wifi_video_url : "--");
    } else if(st->aux_card == BS_AUX_DIST_EDITOR && dist_digits != NULL) {
        lv_label_set_text(v->dist_title, ui_i18n_text("distEditorTitle"));
        for(uint8_t i = 0; i < 4U; i++) {
            bool act = (i == dist_active_digit);
            lv_label_set_text_fmt(v->dist_digit_labels[i], "%d", dist_digits[i]);
            lv_obj_set_style_border_color(v->dist_digit_boxes[i],
                                          lv_color_hex(act ? BS_COL_AMBER : BS_COL_BORDER_SUBTLE), 0);
            lv_obj_set_style_border_width(v->dist_digit_boxes[i],
                                          act ? BS_BORDER_FOCUS : BS_BORDER_THIN, 0);
            lv_obj_set_style_text_color(v->dist_digit_labels[i],
                                        lv_color_hex(act ? BS_COL_AMBER : BS_COL_TEXT_PRIMARY), 0);
        }
        lv_label_set_text(v->dist_hint, ui_i18n_text("hintLock"));
    } else if(st->aux_card == BS_AUX_BADPIXEL_CURSOR) {
        lv_label_set_text(v->bp_cursor_hint, ui_i18n_text("bpCursorHint"));
    }
}

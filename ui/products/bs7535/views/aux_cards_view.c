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
    v->nuc_card = bs_glass_box_create(main_screen, BS_AUX_CARD_W, 210,
                                      BS_COL_CARD_BG, BS_OPA_CARD_BG, BS_RADIUS_CARD);
    lv_obj_set_pos(v->nuc_card, BS_AUX_CARD_X, BS_AUX_CARD_Y);
    v->nuc_title = make_card_line(v->nuc_card, 20, f->semi_20, BS_COL_ACCENT);
    v->nuc_bp_cnt = make_card_line(v->nuc_card, 68, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->nuc_bp_thresh = make_card_line(v->nuc_card, 108, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->nuc_status = make_card_line(v->nuc_card, 152, f->med_18, BS_COL_AMBER);
    lv_obj_set_hidden(v->nuc_card, true);

    /* 2. CalibCard (A17, 左侧 680x660 三步向导 + 进度 + 双按钮) */
    v->calib_card = bs_glass_box_create(main_screen, BS_AUX_CALIB_W, BS_AUX_CALIB_H,
                                        BS_COL_CARD_BG, BS_OPA_CARD_BG, BS_RADIUS_PANEL);
    lv_obj_set_pos(v->calib_card, BS_AUX_CALIB_X, BS_AUX_CALIB_Y);

    v->calib_icon = bs_icon_create(v->calib_card, BS_ICON_CALIB_RING, 28, 28, lv_color_hex(BS_COL_ACCENT));
    lv_obj_set_pos(v->calib_icon, 24, 24);

    v->calib_title = lv_label_create(v->calib_card);
    lv_obj_set_style_text_font(v->calib_title, f->semi_28, 0);
    lv_obj_set_style_text_color(v->calib_title, lv_color_hex(BS_COL_ACCENT), 0);
    lv_label_set_long_mode(v->calib_title, LV_LABEL_LONG_DOT);
    lv_obj_set_width(v->calib_title, 580);
    lv_obj_set_pos(v->calib_title, 60, 20);

    for(uint32_t i = 0; i < 3U; i++) {
        lv_obj_t * sb = bs_glass_box_create(v->calib_card, 630, 72,
                                            BS_COL_SURFACE_DARK, LV_OPA_COVER, BS_RADIUS_ROW);
        lv_obj_set_pos(sb, 24, 79 + (int32_t)i * 90);
        v->calib_step_box[i] = sb;

        v->calib_step_icon[i] = bs_icon_create(sb, BS_ICON_CIRCLE, 22, 22, lv_color_hex(BS_COL_TEXT_SECONDARY));
        lv_obj_align(v->calib_step_icon[i], LV_ALIGN_LEFT_MID, 18, 0);

        v->calib_step_lbl[i] = lv_label_create(sb);
        lv_obj_set_style_text_font(v->calib_step_lbl[i], f->med_20, 0);
        lv_obj_set_style_text_color(v->calib_step_lbl[i], lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
        lv_label_set_long_mode(v->calib_step_lbl[i], LV_LABEL_LONG_WRAP);
        lv_obj_set_width(v->calib_step_lbl[i], 396);
        lv_obj_align(v->calib_step_lbl[i], LV_ALIGN_LEFT_MID, 48, 0);

        v->calib_step_status[i] = lv_label_create(sb);
        lv_obj_set_style_text_font(v->calib_step_status[i], f->semi_18, 0);
        lv_obj_set_style_text_color(v->calib_step_status[i], lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
        lv_obj_align(v->calib_step_status[i], LV_ALIGN_RIGHT_MID, -18, 0);
    }

    v->calib_prog_box = bs_glass_box_create(v->calib_card, 630, 96,
                                            BS_COL_SURFACE_DARK, LV_OPA_COVER, BS_RADIUS_ROW);
    lv_obj_set_pos(v->calib_prog_box, 24, 349);

    v->calib_stats = lv_label_create(v->calib_prog_box);
    lv_obj_set_style_text_font(v->calib_stats, f->semi_20, 0);
    lv_obj_set_style_text_color(v->calib_stats, lv_color_hex(BS_COL_AMBER), 0);
    lv_label_set_long_mode(v->calib_stats, LV_LABEL_LONG_DOT);
    lv_obj_set_width(v->calib_stats, 590);
    lv_obj_set_pos(v->calib_stats, 18, 16);

    v->calib_bar = lv_bar_create(v->calib_prog_box);
    lv_obj_set_size(v->calib_bar, 590, 16);
    lv_obj_set_pos(v->calib_bar, 18, 56);
    lv_bar_set_range(v->calib_bar, 0, 24);
    lv_obj_set_style_radius(v->calib_bar, 4, LV_PART_MAIN);
    lv_obj_set_style_radius(v->calib_bar, 4, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(v->calib_bar, lv_color_hex(BS_COL_HUD_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(v->calib_bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(v->calib_bar, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(v->calib_bar, lv_color_hex(BS_COL_BORDER_SUBTLE), LV_PART_MAIN);
    lv_obj_set_style_bg_color(v->calib_bar, lv_color_hex(BS_COL_ACCENT), LV_PART_INDICATOR);

    v->calib_guide = lv_label_create(v->calib_card);
    lv_obj_set_style_text_font(v->calib_guide, f->reg_18, 0);
    lv_obj_set_style_text_color(v->calib_guide, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
    lv_label_set_long_mode(v->calib_guide, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(v->calib_guide, 630);
    lv_obj_set_style_text_align(v->calib_guide, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_pos(v->calib_guide, 24, 459);

    v->calib_btn_cancel = bs_button_create(v->calib_card, 140, 50, ui_i18n_text("cancel"), false);
    lv_obj_set_style_radius(v->calib_btn_cancel.root, BS_RADIUS_CARD, 0);
    lv_obj_set_pos(v->calib_btn_cancel.root, 306, 584);
    bs_button_set_primary(&v->calib_btn_cancel, false);

    v->calib_btn_finish = bs_button_create(v->calib_card, 190, 50, ui_i18n_text("calFinishSave"), false);
    lv_obj_set_style_radius(v->calib_btn_finish.root, BS_RADIUS_CARD, 0);
    lv_obj_set_pos(v->calib_btn_finish.root, 464, 584);
    bs_button_set_primary(&v->calib_btn_finish, true);
    lv_obj_set_hidden(v->calib_card, true);

    /* 2b. SaveCalModal (A17 右侧并列保存确认卡片 490x280 @ 744,280) */
    v->calib_save_card = bs_glass_box_create(main_screen, BS_AUX_CAL_SAVE_W, BS_AUX_CAL_SAVE_H,
                                             BS_COL_CARD_BG, BS_OPA_CARD_BG, 14);
    lv_obj_set_pos(v->calib_save_card, BS_AUX_CAL_SAVE_X, BS_AUX_CAL_SAVE_Y);
    lv_obj_set_style_border_color(v->calib_save_card, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_style_border_width(v->calib_save_card, BS_BORDER_FOCUS, 0);

    v->calib_save_icon = bs_icon_create(v->calib_save_card, BS_ICON_CHECK, 28, 28, lv_color_hex(BS_COL_ACCENT));
    lv_obj_set_pos(v->calib_save_icon, 26, 26);

    v->calib_save_title = lv_label_create(v->calib_save_card);
    lv_obj_set_style_text_font(v->calib_save_title, f->semi_24, 0);
    lv_obj_set_style_text_color(v->calib_save_title, lv_color_hex(BS_COL_ACCENT), 0);
    lv_label_set_long_mode(v->calib_save_title, LV_LABEL_LONG_DOT);
    lv_obj_set_width(v->calib_save_title, 398);
    lv_obj_set_pos(v->calib_save_title, 62, 24);

    v->calib_save_body = lv_label_create(v->calib_save_card);
    lv_obj_set_style_text_font(v->calib_save_body, f->reg_20, 0);
    lv_obj_set_style_text_color(v->calib_save_body, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_long_mode(v->calib_save_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(v->calib_save_body, 434);
    lv_obj_set_pos(v->calib_save_body, 26, 82);

    v->calib_btn_discard = bs_button_create(v->calib_save_card, 130, 48, ui_i18n_text("calDiscard"), false);
    lv_obj_set_style_radius(v->calib_btn_discard.root, BS_RADIUS_CARD, 0);
    lv_obj_set_pos(v->calib_btn_discard.root, 142, 190);
    bs_button_set_primary(&v->calib_btn_discard, false);

    v->calib_btn_save = bs_button_create(v->calib_save_card, 168, 48, ui_i18n_text("calWriteSave"), false);
    lv_obj_set_style_radius(v->calib_btn_save.root, BS_RADIUS_CARD, 0);
    lv_obj_set_pos(v->calib_btn_save.root, 288, 190);
    bs_button_set_primary(&v->calib_btn_save, true);

    v->calib_save_popup.root = v->calib_save_card;
    v->calib_save_popup.group = lv_group_create();
    lv_group_set_wrap(v->calib_save_popup.group, true);
    lv_group_add_obj(v->calib_save_popup.group, v->calib_btn_discard.root);
    lv_group_add_obj(v->calib_save_popup.group, v->calib_btn_save.root);
    v->calib_save_popup.default_focus = v->calib_btn_save.root;
    lv_obj_set_hidden(v->calib_save_card, true);

    /* 3. DeviceInfoCard (A23) */
    v->info_card = bs_glass_box_create(main_screen, BS_AUX_INFO_W, 300,
                                       BS_COL_CARD_BG, BS_OPA_CARD_BG, BS_RADIUS_CARD);
    lv_obj_set_pos(v->info_card, BS_AUX_CARD_X, BS_AUX_CARD_Y);
    v->info_title = make_card_line(v->info_card, 20, f->semi_20, BS_COL_ACCENT);
    v->info_model = make_card_line(v->info_card, 64, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->info_ver = make_card_line(v->info_card, 104, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->info_ssid = make_card_line(v->info_card, 144, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->info_pwd = make_card_line(v->info_card, 184, f->reg_18, BS_COL_TEXT_PRIMARY);
    v->info_url = make_card_line(v->info_card, 224, f->reg_16, BS_COL_TEXT_SECONDARY);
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
    lv_obj_set_hidden(v->dist_card, true);
}

void bs_aux_cards_view_deinit(bs_aux_cards_view_t * v)
{
    if(v == NULL) return;
    if(v->calib_save_popup.group != NULL) {
        lv_group_delete(v->calib_save_popup.group);
        v->calib_save_popup.group = NULL;
    }
    memset(v, 0, sizeof(*v));
}

void bs_aux_cards_show(bs_aux_cards_view_t * v, bs_aux_card_kind_t kind)
{
    if(v == NULL) return;
    if(v->nuc_card != NULL) lv_obj_set_hidden(v->nuc_card, kind != BS_AUX_NUC_STATUS);
    if(v->calib_card != NULL) lv_obj_set_hidden(v->calib_card, kind != BS_AUX_COMPASS_CAL);
    if(v->calib_save_card != NULL && kind != BS_AUX_COMPASS_CAL) lv_obj_set_hidden(v->calib_save_card, true);
    if(v->info_card != NULL) lv_obj_set_hidden(v->info_card, kind != BS_AUX_DEVICE_INFO);
    if(v->dist_card != NULL) lv_obj_set_hidden(v->dist_card, kind != BS_AUX_DIST_EDITOR);
}

static void apply_cal_step_style(lv_obj_t * box, lv_obj_t * icon, lv_obj_t * lbl, lv_obj_t * st_lbl,
                                 bs_icon_id_t ico_id, uint32_t ico_col,
                                 uint32_t bg_hex, lv_opa_t bg_opa,
                                 uint32_t bd_hex, int32_t bd_w,
                                 uint32_t lbl_col, uint32_t st_col)
{
    lv_obj_set_style_bg_color(box, lv_color_hex(bg_hex), 0);
    lv_obj_set_style_bg_opa(box, bg_opa, 0);
    lv_obj_set_style_border_color(box, lv_color_hex(bd_hex), 0);
    lv_obj_set_style_border_width(box, bd_w, 0);
    bs_icon_set_id(icon, ico_id);
    bs_icon_set_color(icon, lv_color_hex(ico_col));
    lv_obj_set_style_text_color(lbl, lv_color_hex(lbl_col), 0);
    lv_obj_set_style_text_color(st_lbl, lv_color_hex(st_col), 0);
}

void bs_aux_cards_sync(bs_aux_cards_view_t * v, const bs_state_t * st,
                       const int dist_digits[4], uint8_t dist_active_digit)
{
    if(v == NULL || st == NULL) return;

    bs_aux_cards_show(v, st->aux_card);

    if(st->aux_card == BS_AUX_NUC_STATUS) {
        lv_label_set_text(v->nuc_title, ui_i18n_text("nucCardTitle"));
        lv_label_set_text_fmt(v->nuc_bp_cnt, ui_i18n_text("badPixelCount"),
                              (unsigned)st->bad_pixel_count);
        lv_label_set_text_fmt(v->nuc_bp_thresh, "%s: %u (%u..%u)",
                              ui_i18n_text("bpThreshold"),
                              (unsigned)st->bad_pixel_threshold,
                              (unsigned)st->bad_pixel_min,
                              (unsigned)st->bad_pixel_max);
        const char * nuc_k = (st->nuc_status == 1U) ? "toastNucOk" : bs_nuc_mode_key(st->nuc_mode);
        lv_label_set_text(v->nuc_status, ui_i18n_text(nuc_k));
    } else if(st->aux_card == BS_AUX_COMPASS_CAL) {
        uint32_t tot = (st->compass_calib_total > 0U) ? st->compass_calib_total : 24U;
        uint32_t pts = (st->compass_calib_pts <= tot) ? st->compass_calib_pts : tot;
        uint32_t pct = (tot > 0U) ? ((pts * 100U) / tot) : 0U;
        bool done = (pts >= tot);
        bool has_score = (st->compass_calib_score <= 100U);
        bool score_valid = done && has_score && (st->compass_calib_score >= 10U);
        bool score_invalid = done && has_score && (st->compass_calib_score < 10U);

        const char * title_key = score_invalid ? "calTitleRetry" : (done ? "calTitleDone" : "calTitleRun");
        uint32_t title_col = score_invalid ? BS_COL_DANGER : BS_COL_ACCENT;
        lv_label_set_text(v->calib_title, ui_i18n_text(title_key));
        lv_obj_set_style_text_color(v->calib_title, lv_color_hex(title_col), 0);
        bs_icon_set_color(v->calib_icon, lv_color_hex(title_col));

        /* Step 1: 始终就绪 */
        lv_label_set_text(v->calib_step_lbl[0], ui_i18n_text("calStep1"));
        lv_label_set_text(v->calib_step_status[0], ui_i18n_text("calStReady"));
        apply_cal_step_style(v->calib_step_box[0], v->calib_step_icon[0],
                             v->calib_step_lbl[0], v->calib_step_status[0],
                             BS_ICON_CHECK, BS_COL_TEXT_PRIMARY,
                             BS_COL_SURFACE_DARK, LV_OPA_COVER,
                             BS_COL_BORDER_SUBTLE, BS_BORDER_THIN,
                             BS_COL_TEXT_PRIMARY, BS_COL_ACCENT);

        /* Step 2: 采集中绿色高亮，采满后转已采满 */
        lv_label_set_text(v->calib_step_lbl[1], ui_i18n_text("calStep2"));
        if(done) {
            lv_label_set_text_fmt(v->calib_step_status[1], ui_i18n_text("calStSampled"),
                                  (unsigned)pts, (unsigned)tot);
            apply_cal_step_style(v->calib_step_box[1], v->calib_step_icon[1],
                                 v->calib_step_lbl[1], v->calib_step_status[1],
                                 BS_ICON_CHECK, BS_COL_ACCENT,
                                 BS_COL_SURFACE_DARK, LV_OPA_COVER,
                                 BS_COL_BORDER_SUBTLE, BS_BORDER_THIN,
                                 BS_COL_TEXT_PRIMARY, BS_COL_ACCENT);
        } else {
            lv_label_set_text_fmt(v->calib_step_status[1], ui_i18n_text("calStSampling"),
                                  (unsigned)pts, (unsigned)tot);
            apply_cal_step_style(v->calib_step_box[1], v->calib_step_icon[1],
                                 v->calib_step_lbl[1], v->calib_step_status[1],
                                 BS_ICON_STEP_PLAY, BS_COL_CYAN,
                                 BS_COL_ACCENT, 52U,
                                 BS_COL_ACCENT, BS_BORDER_FOCUS,
                                 BS_COL_TEXT_PRIMARY, BS_COL_AMBER);
        }

        /* Step 3: 待完成 -> 有效(绿) / 需重校(红) */
        lv_label_set_text_fmt(v->calib_step_lbl[2], ui_i18n_text("calStep3"), (unsigned)tot, (unsigned)tot);
        if(score_invalid) {
            lv_label_set_text_fmt(v->calib_step_status[2], ui_i18n_text("calStRetry"),
                                  (unsigned)st->compass_calib_score);
            apply_cal_step_style(v->calib_step_box[2], v->calib_step_icon[2],
                                 v->calib_step_lbl[2], v->calib_step_status[2],
                                 BS_ICON_WARN, BS_COL_DANGER,
                                 BS_COL_DANGER, 36U,
                                 BS_COL_DANGER, BS_BORDER_FOCUS,
                                 BS_COL_TEXT_PRIMARY, BS_COL_DANGER);
        } else if(done) {
            if(score_valid) {
                lv_label_set_text_fmt(v->calib_step_status[2], ui_i18n_text("calStValid"),
                                      (unsigned)st->compass_calib_score);
            } else {
                lv_label_set_text(v->calib_step_status[2], ui_i18n_text("calStPending"));
            }
            apply_cal_step_style(v->calib_step_box[2], v->calib_step_icon[2],
                                 v->calib_step_lbl[2], v->calib_step_status[2],
                                 score_valid ? BS_ICON_CHECK : BS_ICON_STEP_PLAY, BS_COL_ACCENT,
                                 BS_COL_ACCENT, 52U,
                                 BS_COL_ACCENT, BS_BORDER_FOCUS,
                                 BS_COL_TEXT_PRIMARY, BS_COL_ACCENT);
        } else {
            lv_label_set_text(v->calib_step_status[2], ui_i18n_text("calStPending"));
            apply_cal_step_style(v->calib_step_box[2], v->calib_step_icon[2],
                                 v->calib_step_lbl[2], v->calib_step_status[2],
                                 BS_ICON_CIRCLE, BS_COL_TEXT_SECONDARY,
                                 BS_COL_SURFACE_DARK, LV_OPA_COVER,
                                 BS_COL_BORDER_SUBTLE, BS_BORDER_THIN,
                                 BS_COL_TEXT_PRIMARY, BS_COL_TEXT_PRIMARY);
        }

        lv_bar_set_range(v->calib_bar, 0, (int32_t)tot);
        lv_bar_set_value(v->calib_bar, (int32_t)pts, LV_ANIM_OFF);
        lv_obj_set_style_bg_color(v->calib_bar,
                                  lv_color_hex(score_invalid ? BS_COL_DANGER : BS_COL_ACCENT),
                                  LV_PART_INDICATOR);

        if(score_invalid) {
            lv_label_set_text_fmt(v->calib_stats, ui_i18n_text("calProgRetry"),
                                  (unsigned)pts, (unsigned)tot, (unsigned)st->compass_calib_score);
            lv_obj_set_style_text_color(v->calib_stats, lv_color_hex(BS_COL_DANGER), 0);
        } else if(score_valid) {
            lv_label_set_text_fmt(v->calib_stats, ui_i18n_text("calProgValid"),
                                  (unsigned)pts, (unsigned)tot, (unsigned)st->compass_calib_score);
            lv_obj_set_style_text_color(v->calib_stats, lv_color_hex(BS_COL_ACCENT), 0);
        } else {
            lv_label_set_text_fmt(v->calib_stats, ui_i18n_text("calProgRun"),
                                  (unsigned)pct, (unsigned)pts, (unsigned)tot,
                                  (unsigned)tot, (unsigned)tot);
            lv_obj_set_style_text_color(v->calib_stats, lv_color_hex(BS_COL_AMBER), 0);
        }

        lv_label_set_text(v->calib_guide, ui_i18n_text("calNote"));
        lv_label_set_text(v->calib_btn_cancel.label, ui_i18n_text("cancel"));
        lv_label_set_text(v->calib_btn_finish.label, ui_i18n_text("calFinishSave"));

        /* 右侧 SaveCalModal 内容同步 */
        uint32_t modal_col = score_invalid ? BS_COL_DANGER : (done ? BS_COL_ACCENT : BS_COL_AMBER);
        lv_obj_set_style_border_color(v->calib_save_card, lv_color_hex(modal_col), 0);
        bs_icon_set_id(v->calib_save_icon, (done && !score_invalid) ? BS_ICON_CHECK : BS_ICON_WARN);
        bs_icon_set_color(v->calib_save_icon, lv_color_hex(modal_col));
        lv_obj_set_style_text_color(v->calib_save_title, lv_color_hex(modal_col), 0);

        if(!done) {
            lv_label_set_text_fmt(v->calib_save_title, ui_i18n_text("calSaveTitleEarly"),
                                  (unsigned)pts, (unsigned)tot);
            lv_label_set_text_fmt(v->calib_save_body, ui_i18n_text("calSaveBodyEarly"),
                                  (unsigned)pts, (unsigned)tot);
        } else if(score_invalid) {
            lv_label_set_text_fmt(v->calib_save_title, ui_i18n_text("calSaveTitleRetry"),
                                  (unsigned)pts, (unsigned)tot);
            lv_label_set_text_fmt(v->calib_save_body, ui_i18n_text("calSaveBodyRetry"),
                                  (unsigned)st->compass_calib_score);
        } else {
            uint32_t show_score = has_score ? (uint32_t)st->compass_calib_score : 0U;
            lv_label_set_text_fmt(v->calib_save_title, ui_i18n_text("calSaveTitleDone"),
                                  (unsigned)pts, (unsigned)tot);
            lv_label_set_text_fmt(v->calib_save_body, ui_i18n_text("calSaveBodyValid"),
                                  (unsigned)pts, (unsigned)tot, (unsigned)show_score);
        }
        lv_label_set_text(v->calib_btn_discard.label, ui_i18n_text("calDiscard"));
        lv_label_set_text(v->calib_btn_save.label, ui_i18n_text("calWriteSave"));
    } else if(st->aux_card == BS_AUX_DEVICE_INFO) {
        lv_label_set_text(v->info_title, ui_i18n_text("infoCardTitle"));
        lv_label_set_text_fmt(v->info_model, ui_i18n_text("infoModel"), "BS7535");
        lv_label_set_text_fmt(v->info_ver, ui_i18n_text("infoVersion"),
                              st->app_version[0] ? st->app_version : "--");
        lv_label_set_text_fmt(v->info_ssid, ui_i18n_text("infoSsid"),
                              st->wifi_ssid[0] ? st->wifi_ssid : "--");
        lv_label_set_text_fmt(v->info_pwd, ui_i18n_text("infoPassword"),
                              st->wifi_password[0] ? st->wifi_password : "--");
        lv_label_set_text_fmt(v->info_url, ui_i18n_text("infoStreamUrl"),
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
    }
}

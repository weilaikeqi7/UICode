#include "ui/products/bs7535/views/menu_view.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>

static const char * const k_pseudo_names[8] = {
    "White Hot", "Black Hot", "Iron Red", "Desert Yellow",
    "Green Hot", "Red Hot",   "Highlight", "Outline",
};

const char * bs_pseudo_color_name(uint8_t mode)
{
    return (mode < 8U) ? k_pseudo_names[mode] : k_pseudo_names[0];
}

static lv_obj_t * create_menu_title(lv_obj_t * main_screen, int32_t x, int32_t y)
{
    lv_obj_t * lbl = lv_label_create(main_screen);
    lv_obj_set_size(lbl, BS_MENU_TITLE_W, LV_SIZE_CONTENT);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_align(lbl, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(lbl, x, y);
    lv_obj_set_style_text_color(lbl, lv_color_hex(BS_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_opa(lbl, 255, 0);
    lv_obj_set_style_text_font(lbl, bs_fonts()->italic_24, 0);
    lv_label_set_text(lbl, "");
    lv_obj_set_hidden(lbl, true);
    return lbl;
}

static void create_titled_layer(lv_obj_t * main_screen,
                                int32_t x,
                                int32_t width,
                                int32_t rows_width,
                                lv_obj_t ** out_container,
                                lv_obj_t ** out_title,
                                lv_obj_t ** out_rows_box)
{
    lv_obj_t * cont = bs_panel_create(main_screen);
    lv_obj_set_size(cont, width, LV_SIZE_CONTENT);
    lv_obj_set_align(cont, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(cont, x, BS_MENU_TOP_Y);
    lv_obj_set_hidden(cont, true);

    lv_obj_t * title = create_menu_title(main_screen, x, BS_MENU_TOP_Y + BS_MENU_TITLE_DY);

    lv_obj_t * rows = bs_menu_box_create(cont, rows_width);
    lv_obj_set_align(rows, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(rows, 0, BS_MENU_ROWS_Y);

    *out_container = cont;
    *out_title = title;
    *out_rows_box = rows;
}

static void recolor_icon(lv_obj_t * icon, uint32_t hex_color, uint8_t opa)
{
    if(icon == NULL) return;
    lv_obj_set_style_image_recolor(icon, lv_color_hex(hex_color), 0);
    lv_obj_set_style_image_recolor_opa(icon, opa, 0);
}

void bs_menu_view_set_title(lv_obj_t * title_lbl, char * src_buf, size_t buf_sz, const char * english_source)
{
    if(title_lbl == NULL || english_source == NULL) return;
    if(src_buf != NULL && buf_sz > 0U && src_buf != english_source) {
        snprintf(src_buf, buf_sz, "%s", english_source);
    }
    lv_label_set_text(title_lbl, ui_i18n_tr(english_source));
}

void bs_menu_view_set_top_item(bs_menu_view_t * v, bs_top_row_id_t id, const char * english_source)
{
    if(v == NULL || english_source == NULL) return;
    if(id == BS_TOP_LRF) {
        if(v->lrf_item_src != english_source) {
            snprintf(v->lrf_item_src, sizeof(v->lrf_item_src), "%s", english_source);
        }
        lv_label_set_text(v->row_lrf.label, ui_i18n_tr(v->lrf_item_src));
    } else if(id == BS_TOP_IMAGE_MODE) {
        if(v->image_mode_item_src != english_source) {
            snprintf(v->image_mode_item_src, sizeof(v->image_mode_item_src), "%s", english_source);
        }
        lv_label_set_text(v->row_image_mode.label, ui_i18n_tr(v->image_mode_item_src));
    }
}

void bs_menu_view_refresh_standby_minutes(const bs_menu_view_t * v, int minutes)
{
    if(v == NULL || v->standby_time.label == NULL) return;
    char buf[32];
    ui_i18n_format_count(buf, sizeof(buf), "standbyMinutesFormat", minutes, "%d minutes");
    lv_label_set_text(v->standby_time.label, buf);
}

bool bs_menu_view_is_top_open(const bs_menu_view_t * v)
{
    if(v == NULL) return false;
    for(int i = 0; i < 3; i++) {
        if(v->l1_windows[i] != NULL && !lv_obj_is_hidden(v->l1_windows[i])) {
            return true;
        }
    }
    return false;
}

void bs_menu_view_init(bs_menu_view_t * v, lv_obj_t * main_screen, const bs_state_t * st)
{
    if(v == NULL || main_screen == NULL || st == NULL) return;
    memset(v, 0, sizeof(*v));
    v->main_screen = main_screen;

    /* ---- 1. 一级主菜单 (L1: 3 窗口 / 21 行) ---- */
    v->l1_container = bs_panel_create(main_screen);
    lv_obj_set_size(v->l1_container, BS_MENU_L1_W, BS_MENU_L1_H);
    lv_obj_set_align(v->l1_container, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->l1_container, BS_MENU_L1_X, BS_MENU_TOP_Y);
    lv_obj_set_overflow_visible(v->l1_container, true);

    v->l1_title = create_menu_title(main_screen, BS_MENU_L1_X, BS_MENU_TOP_Y + BS_MENU_TITLE_DY);
    bs_menu_view_set_title(v->l1_title, v->l1_title_src, sizeof(v->l1_title_src), "LRF");
    lv_obj_set_hidden(v->l1_title, true);

    v->l1_rows_box = bs_panel_create(v->l1_container);
    lv_obj_set_size(v->l1_rows_box, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_align(v->l1_rows_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->l1_rows_box, 0, BS_MENU_ROWS_Y);
    lv_obj_set_flex_flow(v->l1_rows_box, LV_FLEX_FLOW_COLUMN);

    for(int w = 0; w < 3; w++) {
        v->l1_windows[w] = bs_menu_box_create(v->l1_rows_box, BS_MENU_L1_W);
        lv_obj_set_width(v->l1_windows[w], lv_pct(100));
        lv_obj_set_hidden(v->l1_windows[w], true);
    }

    /* Window 0 (Page 1: 0..6) */
    v->row_lrf = bs_row_label_create(v->l1_windows[0], IMAGES_PATH "LRF.png",
                                     IMAGES_PATH "Enter2.png", "OFF");
    bs_menu_view_set_top_item(v, BS_TOP_LRF, "OFF");

    v->row_image_mode = bs_row_label_create(v->l1_windows[0], IMAGES_PATH "ImageMode.png",
                                            IMAGES_PATH "Enter2.png", "White Hot");
    bs_menu_view_set_top_item(v, BS_TOP_IMAGE_MODE, bs_pseudo_color_name(st->pseudo_color));

    char num_buf[16];
    snprintf(num_buf, sizeof(num_buf), "%d", st->brightness);
    v->row_brightness = bs_row_label_create(v->l1_windows[0], IMAGES_PATH "Brightness.png",
                                            IMAGES_PATH "Dots.png", num_buf);
    snprintf(num_buf, sizeof(num_buf), "%d", st->contrast);
    v->row_contrast = bs_row_label_create(v->l1_windows[0], IMAGES_PATH "Contrast.png",
                                          IMAGES_PATH "Dots.png", num_buf);
    snprintf(num_buf, sizeof(num_buf), "%d", st->sharpness);
    v->row_sharpness = bs_row_label_create(v->l1_windows[0], IMAGES_PATH "Sharpness.png",
                                           IMAGES_PATH "Dots.png", num_buf);
    v->row_extend = bs_row_switch_create(v->l1_windows[0], IMAGES_PATH "Extend.png");
    v->row_pip = bs_row_switch_create(v->l1_windows[0], IMAGES_PATH "PIP.png");

    /* Window 1 (Page 2: 7..13) */
    v->row_wifi = bs_row_switch_create(v->l1_windows[1], IMAGES_PATH "Wi-Fi.png");
    v->row_bluetooth = bs_row_switch_create(v->l1_windows[1], IMAGES_PATH "Bluetooth.png");
    lv_obj_set_style_opa(v->row_bluetooth.icon, LV_OPA_60, LV_PART_MAIN);
    v->row_tilt = bs_row_switch_create(v->l1_windows[1], IMAGES_PATH "Tilt.png");
    bs_row_switch_set_checked(&v->row_tilt, st->tilt_on);
    v->row_compass = bs_row_switch_create(v->l1_windows[1], IMAGES_PATH "Compass.png");
    bs_row_switch_set_checked(&v->row_compass, st->compass_on);
    v->row_reticle = bs_row_enter_create(v->l1_windows[1], IMAGES_PATH "Reticle.png");
    v->row_ballistic = bs_row_switch_create(v->l1_windows[1], IMAGES_PATH "Ballistic.png");
    v->row_mic = bs_row_switch_create(v->l1_windows[1], IMAGES_PATH "Microphone.png");

    /* Window 2 (Page 3: 14..20) */
    v->row_rav = bs_row_switch_create(v->l1_windows[2], IMAGES_PATH "RAVRecording.png");
    v->row_standby = bs_row_enter_create(v->l1_windows[2], IMAGES_PATH "StandbyTimer.png");
    v->row_compass_calib = bs_row_enter_create(v->l1_windows[2], IMAGES_PATH "CompassCalibration.png");
    v->row_dead_pixel = bs_row_enter_create(v->l1_windows[2], IMAGES_PATH "DeadPixelRepair.png");
    v->row_status_bar = bs_row_switch_create(v->l1_windows[2], IMAGES_PATH "StatusBar.png");
    bs_row_switch_set_checked(&v->row_status_bar, st->status_bar_on);
    v->row_playback = bs_row_enter_create(v->l1_windows[2], IMAGES_PATH "PlayBack.png");
    v->row_setting = bs_row_enter_create(v->l1_windows[2], IMAGES_PATH "Setting.png");

    v->top_roots[BS_TOP_LRF]           = v->row_lrf.root;
    v->top_roots[BS_TOP_IMAGE_MODE]    = v->row_image_mode.root;
    v->top_roots[BS_TOP_BRIGHTNESS]    = v->row_brightness.root;
    v->top_roots[BS_TOP_CONTRAST]      = v->row_contrast.root;
    v->top_roots[BS_TOP_SHARPNESS]     = v->row_sharpness.root;
    v->top_roots[BS_TOP_EXTEND]        = v->row_extend.root;
    v->top_roots[BS_TOP_PIP]           = v->row_pip.root;
    v->top_roots[BS_TOP_WIFI]          = v->row_wifi.root;
    v->top_roots[BS_TOP_BLUETOOTH]     = v->row_bluetooth.root;
    v->top_roots[BS_TOP_TILT]          = v->row_tilt.root;
    v->top_roots[BS_TOP_COMPASS]       = v->row_compass.root;
    v->top_roots[BS_TOP_RETICLE]       = v->row_reticle.root;
    v->top_roots[BS_TOP_BALLISTIC]     = v->row_ballistic.root;
    v->top_roots[BS_TOP_MIC]           = v->row_mic.root;
    v->top_roots[BS_TOP_RAV]           = v->row_rav.root;
    v->top_roots[BS_TOP_STANDBY]       = v->row_standby.root;
    v->top_roots[BS_TOP_COMPASS_CALIB] = v->row_compass_calib.root;
    v->top_roots[BS_TOP_DEAD_PIXEL]    = v->row_dead_pixel.root;
    v->top_roots[BS_TOP_STATUS_BAR]    = v->row_status_bar.root;
    v->top_roots[BS_TOP_PLAYBACK]      = v->row_playback.root;
    v->top_roots[BS_TOP_SETTING]       = v->row_setting.root;

    /* ---- 2. 二级 LRF (L2) ---- */
    create_titled_layer(main_screen, 210, BS_MENU_L2_LRF_W, BS_MENU_L2_LRF_W,
                        &v->lrf_container, &v->lrf_title, &v->lrf_rows_box);
    bs_menu_view_set_title(v->lrf_title, v->lrf_title_src, sizeof(v->lrf_title_src), "Switch");

    v->lrf_switch = bs_row_switch_create(v->lrf_rows_box, IMAGES_PATH "menu1-1.png");
    v->lrf_single = bs_row_label_create(v->lrf_rows_box, IMAGES_PATH "menu1-2.png",
                                        IMAGES_PATH "Dots.png", "");
    recolor_icon(v->lrf_single.icon, BS_COLOR_ICON_GRAY, 255);
    v->lrf_continuous = bs_row_switch_create(v->lrf_rows_box, IMAGES_PATH "menu1-3.png");
    recolor_icon(v->lrf_continuous.icon, BS_COLOR_ICON_GRAY, 255);
    v->lrf_unit = bs_row_label_create(v->lrf_rows_box, IMAGES_PATH "menu1-4.png",
                                      IMAGES_PATH "Dots.png",
                                      st->distance_unit == 0U ? "M" : "Y");
    v->lrf_return = bs_row_label_create(v->lrf_rows_box, IMAGES_PATH "menu1-5.png", NULL, "");

    /* ---- 3. 二级 图像模式 (L2) ---- */
    v->image_mode_box = bs_menu_box_create(main_screen, BS_MENU_L2_STD_W);
    lv_obj_set_align(v->image_mode_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->image_mode_box, 210, BS_MENU_SUB_Y);
    lv_obj_set_hidden(v->image_mode_box, true);
    for(int i = 0; i < 8; i++) {
        v->image_mode_rows[i] = bs_row_item_create(v->image_mode_box,
                                                   ui_i18n_tr_literal(k_pseudo_names[i]));
    }
    v->image_mode_rows[8] = bs_row_item_create(v->image_mode_box, ui_i18n_tr_literal("Return"));

    /* ---- 4. 二级 待机定时 (L2) ---- */
    v->standby_box = bs_menu_box_create(main_screen, BS_MENU_L2_STD_W);
    lv_obj_set_align(v->standby_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->standby_box, 210, BS_MENU_SUB_Y);
    lv_obj_set_hidden(v->standby_box, true);
    v->standby_switch = bs_row_switch_create(v->standby_box, IMAGES_PATH "StandbyTimer.png");
    bs_row_switch_set_checked(&v->standby_switch, st->standby_on);
    v->standby_time = bs_row_item1_create(v->standby_box, "5 minutes", true);
    bs_menu_view_refresh_standby_minutes(v, st->standby_min);
    v->standby_return = bs_row_item_create(v->standby_box, ui_i18n_tr_literal("Return"));

    /* ---- 5. 二级 罗盘校准 (L2) ---- */
    v->compass_calib_box = bs_menu_box_create(main_screen, BS_MENU_L2_STD_W);
    lv_obj_set_align(v->compass_calib_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->compass_calib_box, 210, BS_MENU_SUB_Y);
    lv_obj_set_hidden(v->compass_calib_box, true);
    v->compass_start = bs_row_item_create(v->compass_calib_box, ui_i18n_tr_literal("Calibration"));
    v->compass_declination = bs_row_item_create(v->compass_calib_box, ui_i18n_tr_literal("Declination"));
    v->compass_return = bs_row_item_create(v->compass_calib_box, ui_i18n_tr_literal("Return"));

    /* ---- 6. 二级 设置 (L2) ---- */
    create_titled_layer(main_screen, 210, BS_MENU_L2_SETTINGS_W, BS_MENU_L2_SETTINGS_W,
                        &v->settings_container, &v->settings_title, &v->settings_rows_box);
    bs_menu_view_set_title(v->settings_title, v->settings_title_src, sizeof(v->settings_title_src), "Date");

    v->settings_date = bs_row_label_create(v->settings_rows_box, IMAGES_PATH "setitem1.png",
                                           IMAGES_PATH "Dots.png", "");
    recolor_icon(v->settings_date.icon, BS_COLOR_ICON_GRAY, 255);
    v->settings_time = bs_row_label_create(v->settings_rows_box, IMAGES_PATH "setitem2.png",
                                           IMAGES_PATH "Dots.png", "");
    v->settings_language = bs_row_label_create(v->settings_rows_box, IMAGES_PATH "setitem3.png",
                                               IMAGES_PATH "Dots.png",
                                               ui_i18n_pack_lang_name(ui_i18n_current_index()));
    v->settings_factory_reset = bs_row_enter_create(v->settings_rows_box, IMAGES_PATH "setitem4.png");
    v->settings_format_sd = bs_row_enter_create(v->settings_rows_box, IMAGES_PATH "setitem6.png");
    v->settings_system_info = bs_row_enter_create(v->settings_rows_box, IMAGES_PATH "setitem5.png");

    /* ---- 7. 二级 分划板 (L2: 8 固定行 + 20 距离行槽) ---- */
    create_titled_layer(main_screen, 210, BS_MENU_L2_RETICLE_W, BS_MENU_L2_RETICLE_W,
                        &v->reticle_container, &v->reticle_title, &v->reticle_rows_box);
    bs_menu_view_set_title(v->reticle_title, v->reticle_title_src, sizeof(v->reticle_title_src), "Display");

    v->reticle_visible = bs_row_switch_create(v->reticle_rows_box, IMAGES_PATH "displayswitch.png");
    recolor_icon(v->reticle_visible.icon, BS_COLOR_ICON_GRAY, 255);
    v->reticle_rotate = bs_row_switch_create(v->reticle_rows_box, IMAGES_PATH "rotationswitch.png");
    recolor_icon(v->reticle_rotate.icon, BS_COLOR_ICON_GRAY, 255);
    v->reticle_profile = bs_row_label_create(v->reticle_rows_box, IMAGES_PATH "guntype.png",
                                             IMAGES_PATH "Dots.png", "G1");
    v->reticle_style = bs_row_label_create(v->reticle_rows_box, IMAGES_PATH "reticlestyle.png",
                                           IMAGES_PATH "Dots.png", "S1");
    v->reticle_color = bs_row_label_create(v->reticle_rows_box, IMAGES_PATH "reticlecolor.png",
                                           IMAGES_PATH "Dots.png", "C1");
    v->reticle_reset = bs_row_label_create(v->reticle_rows_box, IMAGES_PATH "reticlereset.png",
                                           IMAGES_PATH "Dots.png", "");
    v->reticle_add_dist = bs_row_enter_create(v->reticle_rows_box, IMAGES_PATH "adddistance.png");
    v->reticle_save = bs_row_label_create(v->reticle_rows_box, IMAGES_PATH "save.png",
                                          IMAGES_PATH "Dots.png", "");
    recolor_icon(v->reticle_save.icon, 0x000000U, 40U);

    for(uint32_t i = 0; i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
        v->reticle_dist_rows[i] = bs_dist_row_create(v->reticle_rows_box, "100");
        lv_obj_set_scroll_on_focus(v->reticle_dist_rows[i].root, true);
        lv_obj_set_hidden(v->reticle_dist_rows[i].root, true);
    }

    /* ---- 8. 二级 坏点修复入口 (L2) ---- */
    v->bad_pixel_menu_box = bs_menu_box_create(main_screen, BS_MENU_L2_BADPIXEL_W);
    lv_obj_set_align(v->bad_pixel_menu_box, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->bad_pixel_menu_box, 210, BS_MENU_SUB_Y);
    lv_obj_set_hidden(v->bad_pixel_menu_box, true);
    v->bad_pixel_repair_row = bs_row_item_create(v->bad_pixel_menu_box, ui_i18n_tr_literal("Bad Pixel Repair"));
    v->hot_pixel_repair_row = bs_row_item_create(v->bad_pixel_menu_box, ui_i18n_tr_literal("Hot Pixel Repair"));
    v->bad_pixel_menu_return = bs_row_item_create(v->bad_pixel_menu_box, ui_i18n_tr_literal("Return"));

    /* ---- 9. 三级 分划板距离操作 (L3) ---- */
    create_titled_layer(main_screen, 400, BS_MENU_L3_DIST_W, BS_MENU_L3_DIST_ROWS_W,
                        &v->distance_container, &v->distance_title, &v->distance_rows_box);
    bs_menu_view_set_title(v->distance_title, v->distance_title_src,
                           sizeof(v->distance_title_src), "Calibration Setting");

    v->dist_calibration = bs_row_enter_create(v->distance_rows_box, IMAGES_PATH "CalibrationSetting.png");
    v->dist_set_primary = bs_row_label_create(v->distance_rows_box, IMAGES_PATH "SetPrimacyDistance.png",
                                              IMAGES_PATH "Dots.png", "");
    v->dist_modify = bs_row_enter_create(v->distance_rows_box, IMAGES_PATH "ModifyDistance.png");
    v->dist_delete = bs_row_label_create(v->distance_rows_box, IMAGES_PATH "DeleteDistance.png",
                                         IMAGES_PATH "Dots.png", "");

    /* ---- 10. 三级 坏点修复面板 (L3) ---- */
    v->bad_pixel_panel = bs_menu_box_create(main_screen, LV_SIZE_CONTENT);
    lv_obj_set_align(v->bad_pixel_panel, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->bad_pixel_panel, 210, BS_MENU_SUB_Y);
    lv_obj_set_hidden(v->bad_pixel_panel, true);

    snprintf(num_buf, sizeof(num_buf), "%u", (unsigned)st->bad_pixel_threshold);
    v->bp_count = bs_mc_row_create(v->bad_pixel_panel, ui_i18n_tr_literal("Number"), "", false);
    v->bp_threshold = bs_mc_row_create(v->bad_pixel_panel, ui_i18n_tr_literal("Threshold"), num_buf, true);
    v->bp_clear = bs_mc_row_create(v->bad_pixel_panel, ui_i18n_tr_literal("Clear"), "", false);
    v->bp_restore = bs_mc_row_create(v->bad_pixel_panel, ui_i18n_tr_literal("Restore"), "", false);
    v->bp_save = bs_mc_row_create(v->bad_pixel_panel, ui_i18n_tr_literal("Save"), "", false);
    v->bp_return = bs_mc_row_create(v->bad_pixel_panel, ui_i18n_tr_literal("return"), "", false);

    /* ---- 11. 三级 热像素修复面板 (L3) ---- */
    v->hot_pixel_panel = bs_menu_box_create(main_screen, LV_SIZE_CONTENT);
    lv_obj_set_align(v->hot_pixel_panel, LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(v->hot_pixel_panel, 210, BS_MENU_SUB_Y);
    lv_obj_set_hidden(v->hot_pixel_panel, true);

    snprintf(num_buf, sizeof(num_buf), "%u", (unsigned)st->hot_pixel_correction);
    v->hp_correction = bs_mc_row_create(v->hot_pixel_panel, ui_i18n_tr_literal("Correction"), num_buf, false);
    v->hp_clear = bs_mc_row_create(v->hot_pixel_panel, ui_i18n_tr_literal("Clear"), "", false);
    v->hp_restore = bs_mc_row_create(v->hot_pixel_panel, ui_i18n_tr_literal("Restore"), "", false);
    v->hp_save = bs_mc_row_create(v->hot_pixel_panel, ui_i18n_tr_literal("Save"), "", false);
    v->hp_return = bs_mc_row_create(v->hot_pixel_panel, ui_i18n_tr_literal("return"), "", false);

    /* ---- 12. 四级 分划板校准 (L4) ---- */
    create_titled_layer(main_screen, 590, BS_MENU_L4_CALIB_W, BS_MENU_L4_CALIB_W,
                        &v->calibration_container, &v->calibration_title, &v->calibration_rows_box);
    bs_menu_view_set_title(v->calibration_title, v->calibration_title_src,
                           sizeof(v->calibration_title_src), "Zero Modify X");

    v->cal_zero_x = bs_row_label_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow1.png",
                                        IMAGES_PATH "Dots.png", "0");
    v->cal_zero_y = bs_row_label_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow2.png",
                                        IMAGES_PATH "Dots.png", "0");
    v->cal_zero_clear = bs_row_label_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow3.png",
                                            IMAGES_PATH "Dots.png", "");
    v->cal_digital_zoom = bs_row_label_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow4.png",
                                              IMAGES_PATH "Dots.png", "1");
    v->cal_freeze = bs_row_switch_create(v->calibration_rows_box, IMAGES_PATH "calibrationrow5.png");
}

void bs_menu_view_relocalize(bs_menu_view_t * v, const bs_state_t * st)
{
    if(v == NULL || st == NULL) return;

    /* 1. 6 个菜单标题 */
    bs_menu_view_set_title(v->l1_title, v->l1_title_src, sizeof(v->l1_title_src), v->l1_title_src);
    bs_menu_view_set_title(v->lrf_title, v->lrf_title_src, sizeof(v->lrf_title_src), v->lrf_title_src);
    bs_menu_view_set_title(v->settings_title, v->settings_title_src,
                           sizeof(v->settings_title_src), v->settings_title_src);
    bs_menu_view_set_title(v->reticle_title, v->reticle_title_src,
                           sizeof(v->reticle_title_src), v->reticle_title_src);
    bs_menu_view_set_title(v->distance_title, v->distance_title_src,
                           sizeof(v->distance_title_src), v->distance_title_src);
    bs_menu_view_set_title(v->calibration_title, v->calibration_title_src,
                           sizeof(v->calibration_title_src), v->calibration_title_src);

    /* 2. 顶层动态行与全部开关 ON/OFF */
    bs_menu_view_set_top_item(v, BS_TOP_LRF, v->lrf_item_src);
    bs_menu_view_set_top_item(v, BS_TOP_IMAGE_MODE, v->image_mode_item_src);

    const bs_row_switch_t * switches[] = {
        &v->row_extend,      &v->row_pip,         &v->row_wifi,     &v->row_bluetooth,
        &v->row_tilt,        &v->row_compass,     &v->row_ballistic, &v->row_mic,
        &v->row_rav,         &v->row_status_bar,  &v->lrf_switch,   &v->lrf_continuous,
        &v->standby_switch,  &v->reticle_visible, &v->reticle_rotate, &v->cal_freeze,
    };
    for(size_t i = 0; i < sizeof(switches) / sizeof(switches[0]); i++) {
        bs_row_switch_refresh_text(switches[i]);
    }

    /* 3. 子菜单项 */
    for(int i = 0; i < 8; i++) {
        lv_label_set_text(v->image_mode_rows[i].label, ui_i18n_tr_literal(k_pseudo_names[i]));
    }
    lv_label_set_text(v->image_mode_rows[8].label, ui_i18n_tr_literal("Return"));

    bs_menu_view_refresh_standby_minutes(v, st->standby_min);
    lv_label_set_text(v->standby_return.label, ui_i18n_tr_literal("Return"));

    lv_label_set_text(v->compass_start.label, ui_i18n_tr_literal("Calibration"));
    lv_label_set_text(v->compass_declination.label, ui_i18n_tr_literal("Declination"));
    lv_label_set_text(v->compass_return.label, ui_i18n_tr_literal("Return"));

    lv_label_set_text(v->lrf_unit.label, st->distance_unit == 0U ? "M" : "Y");
    lv_label_set_text(v->settings_language.label,
                      ui_i18n_pack_lang_name(ui_i18n_current_index()));

    lv_label_set_text(v->bad_pixel_repair_row.label, ui_i18n_tr_literal("Bad Pixel Repair"));
    lv_label_set_text(v->hot_pixel_repair_row.label, ui_i18n_tr_literal("Hot Pixel Repair"));
    lv_label_set_text(v->bad_pixel_menu_return.label, ui_i18n_tr_literal("Return"));

    lv_label_set_text(v->bp_count.name_label, ui_i18n_tr_literal("Number"));
    lv_label_set_text(v->bp_threshold.name_label, ui_i18n_tr_literal("Threshold"));
    lv_label_set_text(v->bp_clear.name_label, ui_i18n_tr_literal("Clear"));
    lv_label_set_text(v->bp_restore.name_label, ui_i18n_tr_literal("Restore"));
    lv_label_set_text(v->bp_save.name_label, ui_i18n_tr_literal("Save"));
    lv_label_set_text(v->bp_return.name_label, ui_i18n_tr_literal("return"));

    lv_label_set_text(v->hp_correction.name_label, ui_i18n_tr_literal("Correction"));
    lv_label_set_text(v->hp_clear.name_label, ui_i18n_tr_literal("Clear"));
    lv_label_set_text(v->hp_restore.name_label, ui_i18n_tr_literal("Restore"));
    lv_label_set_text(v->hp_save.name_label, ui_i18n_tr_literal("Save"));
    lv_label_set_text(v->hp_return.name_label, ui_i18n_tr_literal("return"));
}

static lv_obj_t * find_first_visible(lv_obj_t * const * objs, size_t count)
{
    for(size_t i = 0; i < count; i++) {
        if(objs[i] != NULL && !lv_obj_is_hidden(objs[i])) {
            return objs[i];
        }
    }
    return NULL;
}

static lv_obj_t * title_for_container(const bs_menu_view_t * v, lv_obj_t * container)
{
    if(container == v->l1_container) return v->l1_title;
    if(container == v->lrf_container) return v->lrf_title;
    if(container == v->settings_container) return v->settings_title;
    if(container == v->reticle_container) return v->reticle_title;
    if(container == v->distance_container) return v->distance_title;
    if(container == v->calibration_container) return v->calibration_title;
    return NULL;
}

static void position_layer(const bs_menu_view_t * v,
                           lv_obj_t * const * candidates,
                           size_t count,
                           int32_t * cursor_right)
{
    lv_obj_t * vis = find_first_visible(candidates, count);
    if(vis == NULL) return;

    int32_t x = *cursor_right + BS_MENU_LAYER_GAP;
    lv_obj_set_x(vis, x);
    lv_obj_update_layout(vis);
    *cursor_right = lv_obj_get_x(vis) + lv_obj_get_width(vis);

    lv_obj_t * title = title_for_container(v, vis);
    if(title != NULL) {
        lv_obj_set_pos(title, x, lv_obj_get_y(vis) + BS_MENU_TITLE_DY);
    }
}

static void sync_all_titles(const bs_menu_view_t * v)
{
    bool top_open = bs_menu_view_is_top_open(v);
    lv_obj_set_hidden(v->l1_title, !top_open);
    lv_obj_set_hidden(v->lrf_title, lv_obj_is_hidden(v->lrf_container));
    lv_obj_set_hidden(v->settings_title, lv_obj_is_hidden(v->settings_container));
    lv_obj_set_hidden(v->reticle_title, lv_obj_is_hidden(v->reticle_container));
    lv_obj_set_hidden(v->distance_title, lv_obj_is_hidden(v->distance_container));
    lv_obj_set_hidden(v->calibration_title, lv_obj_is_hidden(v->calibration_container));
}

void bs_menu_layout_apply(bs_menu_view_t * v,
                          bs_dialogs_view_t * dlgs,
                          bs_attitude_view_t * att,
                          const bs_state_t * st)
{
    if(v == NULL || v->main_screen == NULL) return;

    lv_obj_set_width(v->l1_container, BS_MENU_L1_W);
    lv_obj_set_x(v->l1_container, BS_MENU_L1_X);
    lv_obj_set_pos(v->l1_title, BS_MENU_L1_X, BS_MENU_TOP_Y + BS_MENU_TITLE_DY);

    bool top_open = bs_menu_view_is_top_open(v);
    if(att != NULL && st != NULL) {
        if(top_open) {
            bs_attitude_set_roll_visible(att, false);
        } else if(st->tilt_on) {
            bs_attitude_set_roll_visible(att, true);
        }
    }

    lv_obj_update_layout(v->main_screen);
    int32_t cursor_right = BS_MENU_L1_X + BS_MENU_L1_W;

    lv_obj_t * const layer2[] = {
        v->lrf_container,
        v->image_mode_box,
        v->standby_box,
        v->compass_calib_box,
        v->settings_container,
        v->reticle_container,
        v->bad_pixel_menu_box,
    };
    position_layer(v, layer2, sizeof(layer2) / sizeof(layer2[0]), &cursor_right);

    lv_obj_t * const layer3[] = {
        v->distance_container,
        v->bad_pixel_panel,
        v->hot_pixel_panel,
    };
    position_layer(v, layer3, sizeof(layer3) / sizeof(layer3[0]), &cursor_right);

    lv_obj_t * const layer4[] = {
        v->calibration_container,
    };
    position_layer(v, layer4, sizeof(layer4) / sizeof(layer4[0]), &cursor_right);

    if(dlgs != NULL) {
        lv_obj_t * const follow_dialogs[] = {
            dlgs->date_editor.root,
            dlgs->time_editor.root,
            dlgs->distance_editor.root,
            dlgs->save_reticle.root,
            dlgs->save_changes.root,
            dlgs->info.root,
            dlgs->factory_reset.root,
            dlgs->format_sd.root,
            dlgs->compass_calib.root,
        };
        int32_t dlg_x = cursor_right + BS_MENU_LAYER_GAP;
        for(size_t i = 0; i < sizeof(follow_dialogs) / sizeof(follow_dialogs[0]); i++) {
            if(follow_dialogs[i] != NULL && !lv_obj_is_hidden(follow_dialogs[i])) {
                lv_obj_set_x(follow_dialogs[i], dlg_x);
            }
        }
    }

    sync_all_titles(v);
}

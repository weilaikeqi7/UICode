//
// 子菜单数据表（P4）
//
// 每张表对应生成的 ui_comp_*_create 块，字段与生成代码一一对应；行的创建顺序
// 即为容器内 flex 排列顺序（settingrow 的 4/6/5 顺序与生成代码一致）。
//

#include "menu_subpages.h"
#include "menu_submodel.h"
#include "ui.h"
#include "menu_event_internal.h"
#include "reticle_feature_internal.h"

#include <stddef.h>

/* ============================ LRF 二级 (ui_submenu_lrf) ============================ */
static const sm_row_t kRfRows[] = {
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "menu1-1.png",
      .handler = ui_event_lrf_switch, .pglobal = &ui_lrf_row_switch },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "menu1-2.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ui_event_lrf_single_measure, .pglobal = &ui_lrf_row_single_measure },
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "menu1-3.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ui_event_lrf_continuous_measure, .pglobal = &ui_lrf_row_continuous_measure },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "menu1-4.png",
      .handler = ui_event_lrf_unit, .pglobal = &ui_lrf_row_unit },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "menu1-5.png", .flags = SM_F_SPACER_HIDDEN,
      .handler = ui_event_lrf_return, .pglobal = &ui_lrf_row_return },
};

/* ============================ 图像模式 (ui_submenu_image_mode) ============================ */
static const sm_row_t kModeRows[] = {
    { .kind = SM_ITEM, .handler = ui_event_image_mode_white_hot, .pglobal = &ui_image_mode_row_white_hot },
    { .kind = SM_ITEM, .item = "Black Hot",     .handler = ui_event_image_mode_black_hot, .pglobal = &ui_image_mode_row_black_hot },
    { .kind = SM_ITEM, .item = "Iron Red",      .handler = ui_event_image_mode_iron_red, .pglobal = &ui_image_mode_row_iron_red },
    { .kind = SM_ITEM, .item = "Desert Yellow", .handler = ui_event_image_mode_desert_yellow, .pglobal = &ui_image_mode_row_desert_yellow },
    { .kind = SM_ITEM, .item = "Green Hot",     .handler = ui_event_image_mode_green_hot, .pglobal = &ui_image_mode_row_green_hot },
    { .kind = SM_ITEM, .item = "Red Hot",       .handler = ui_event_image_mode_red_hot, .pglobal = &ui_image_mode_row_red_hot },
    { .kind = SM_ITEM, .item = "Highlight",     .handler = ui_event_image_mode_highlight, .pglobal = &ui_image_mode_row_highlight },
    { .kind = SM_ITEM, .item = "Outline",       .handler = ui_event_image_mode_outline, .pglobal = &ui_image_mode_row_outline },
    { .kind = SM_ITEM, .item = "Return",        .handler = ui_event_image_mode_return, .pglobal = &ui_image_mode_row_return },
};

/* ============================ 待机定时 (ui_submenu_standby) ============================ */
static const sm_row_t kStandbyRows[] = {
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "StandbyTimer.png",
      .handler = ui_event_standby_switch, .pglobal = &ui_standby_row_switch },
    { .kind = SM_ITEM1, .label_w = 80, .label_h = 27, .img_right_x = 110,
      .handler = ui_event_standby_time, .pglobal = &ui_standby_row_time },
    { .kind = SM_ITEM, .item = "Return",
      .handler = ui_event_standby_return, .pglobal = &ui_standby_row_return },
};

/* ============================ 罗盘校准二级 (ui_submenu_compass_calib) ============================ */
static const sm_row_t kCompassCalibRows[] = {
    { .kind = SM_ITEM, .item = "Calibration", .handler = ui_event_compass_calib_start, .pglobal = &ui_compass_calib_row_calibration },
    { .kind = SM_ITEM, .item = "Declination", .handler = ui_event_compass_calib_declination, .pglobal = &ui_compass_calib_row_declination },
    { .kind = SM_ITEM, .item = "Return",      .handler = ui_event_compass_calib_return, .pglobal = &ui_compass_calib_row_return },
};

/* ============================ 设置页 (ui_menu_settings_rows) ============================ */
/* 创建顺序保持原生成代码的 1/2/3/4/6/5（也是焦点组顺序）。 */
static const sm_row_t kSettingRows[] = {
    { .kind = SM_LABEL, .icon = IMAGES_PATH "setitem1.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ui_event_settings_date, .pglobal = &ui_settings_row_date },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "setitem2.png",
      .handler = ui_event_settings_time, .pglobal = &ui_settings_row_time },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "setitem4.png",
      .handler = ui_event_settings_factory_reset, .pglobal = &ui_settings_row_factory_reset },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "setitem6.png",
      .handler = ui_event_settings_format_sd, .pglobal = &ui_settings_row_format_sd },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "setitem5.png",
      .handler = ui_event_settings_system_info, .pglobal = &ui_settings_row_system_info },
};

/* ============================ 分划板二级 (ui_menu_reticle_rows) ============================ */
static const sm_row_t kReticleRows[] = {
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "displayswitch.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ev_visible, .pglobal = &ui_reticle_row_visible },
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "rotationswitch.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ev_rotate, .pglobal = &ui_reticle_row_rotate },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "guntype.png", .item = "G1",
      .handler = ev_gun_type, .pglobal = &ui_reticle_row_profile },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "reticlestyle.png", .item = "S1",
      .handler = ev_style, .pglobal = &ui_reticle_row_style },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "reticlecolor.png", .item = "C1",
      .handler = ev_color, .pglobal = &ui_reticle_row_color },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "reticlereset.png",
      .handler = ev_reset, .pglobal = &ui_reticle_row_reset },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "adddistance.png",
      .handler = ev_add_distance, .pglobal = &ui_reticle_row_add_distance },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "save.png",
      .recolor = 0x000000, .recolor_opa = 40,
      .handler = ev_save, .pglobal = &ui_reticle_row_save },
};

/* ============================ 分划板三级 (ui_menu_distance_rows) ============================ */
static const sm_row_t kDistanceRows[] = {
    { .kind = SM_ENTER, .icon = IMAGES_PATH "CalibrationSetting.png",
      .handler = ev_level3, .pglobal = &ui_distance_row_calibration },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "SetPrimacyDistance.png",
      .handler = ev_level3, .pglobal = &ui_distance_row_set_primary },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "ModifyDistance.png",
      .handler = ev_level3, .pglobal = &ui_distance_row_modify },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "DeleteDistance.png",
      .handler = ev_level3, .pglobal = &ui_distance_row_delete },
};

/* ============================ 分划板四级 (ui_menu_calibration_rows) ============================ */
static const sm_row_t kCalibrationRows[] = {
    { .kind = SM_LABEL, .icon = IMAGES_PATH "calibrationrow1.png", .item = "-512",
      .handler = ev_level4, .pglobal = &ui_calibration_row_zero_x },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "calibrationrow2.png", .item = "-512",
      .handler = ev_level4, .pglobal = &ui_calibration_row_zero_y },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "calibrationrow3.png",
      .handler = ev_level4, .pglobal = &ui_calibration_row_zero_clear },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "calibrationrow4.png", .item = "1",
      .handler = ev_level4, .pglobal = &ui_calibration_row_digital_zoom },
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "calibrationrow5.png",
      .handler = ev_level4, .pglobal = &ui_calibration_row_freeze },
};

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* 构建后应用初始状态（原生成代码里写在 create 之后的动态文本）。 */
static void menu_sub_apply_initial_state(void)
{
    if(ui_lrf_row_unit) {
        lv_label_set_text(ui_comp_get_child(ui_lrf_row_unit, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                          UI_STATE_DISTANCE_UNIT.labels[UI_STATE_DISTANCE_UNIT.index]);
    }
    if(ui_settings_row_language) {
        lv_label_set_text(ui_comp_get_child(ui_settings_row_language, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                          UI_STATE_LANGUAGE.labels[UI_STATE_LANGUAGE.index]);
    }
    if(ui_standby_row_time) {
        lv_label_set_text_fmt(ui_comp_get_child(ui_standby_row_time, UI_COMP_ROWITEM1_LABEL),
                              "%d minutes",
                              UI_STATE_STANDBY_MINUTES);
    }
}

void menu_sub_build_all(void)
{
    const sm_group_t groups[] = {
        { ui_submenu_lrf, kRfRows, (uint16_t)ARRAY_LEN(kRfRows) },
        { ui_submenu_image_mode, kModeRows, (uint16_t)ARRAY_LEN(kModeRows) },
        { ui_submenu_standby, kStandbyRows, (uint16_t)ARRAY_LEN(kStandbyRows) },
        { ui_submenu_compass_calib, kCompassCalibRows, (uint16_t)ARRAY_LEN(kCompassCalibRows) },
        { ui_menu_settings_rows, kSettingRows, (uint16_t)ARRAY_LEN(kSettingRows) },
        { ui_menu_reticle_rows, kReticleRows, (uint16_t)ARRAY_LEN(kReticleRows) },
        { ui_menu_distance_rows, kDistanceRows, (uint16_t)ARRAY_LEN(kDistanceRows) },
        { ui_menu_calibration_rows, kCalibrationRows, (uint16_t)ARRAY_LEN(kCalibrationRows) },
    };

    menu_sub_build(groups, (uint32_t)ARRAY_LEN(groups));
    menu_sub_apply_initial_state();
}

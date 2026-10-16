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

/* ============================ LRF 二级 (ui_contpage) ============================ */
static const sm_row_t kRfRows[] = {
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "menu1-1.png",
      .handler = ui_event_menu1row1, .pglobal = &ui_menu1row1 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "menu1-2.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ui_event_menu1row2, .pglobal = &ui_menu1row2 },
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "menu1-3.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ui_event_menu1row3, .pglobal = &ui_menu1row3 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "menu1-4.png",
      .handler = ui_event_menu1row4, .pglobal = &ui_menu1row4 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "menu1-5.png", .flags = SM_F_SPACER_HIDDEN,
      .handler = ui_event_menu1row5, .pglobal = &ui_menu1row5 },
};

/* ============================ 图像模式 (ui_contitem2) ============================ */
static const sm_row_t kModeRows[] = {
    { .kind = SM_ITEM, .handler = ui_event_rowitem21, .pglobal = &ui_rowitem21 },
    { .kind = SM_ITEM, .item = "Black Hot",     .handler = ui_event_rowitem22, .pglobal = &ui_rowitem22 },
    { .kind = SM_ITEM, .item = "Iron Red",      .handler = ui_event_rowitem23, .pglobal = &ui_rowitem23 },
    { .kind = SM_ITEM, .item = "Desert Yellow", .handler = ui_event_rowitem24, .pglobal = &ui_rowitem24 },
    { .kind = SM_ITEM, .item = "Green Hot",     .handler = ui_event_rowitem25, .pglobal = &ui_rowitem25 },
    { .kind = SM_ITEM, .item = "Red Hot",       .handler = ui_event_rowitem26, .pglobal = &ui_rowitem26 },
    { .kind = SM_ITEM, .item = "Highlight",     .handler = ui_event_rowitem27, .pglobal = &ui_rowitem27 },
    { .kind = SM_ITEM, .item = "Outline",       .handler = ui_event_rowitem28, .pglobal = &ui_rowitem28 },
    { .kind = SM_ITEM, .item = "Return",        .handler = ui_event_rowitem29, .pglobal = &ui_rowitem29 },
};

/* ============================ 待机定时 (ui_page3item1) ============================ */
static const sm_row_t kStandbyRows[] = {
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "StandbyTimer.png",
      .handler = ui_event_rowswitch1, .pglobal = &ui_rowswitch1 },
    { .kind = SM_ITEM1, .label_w = 80, .label_h = 27, .img_right_x = 110,
      .handler = ui_event_rowitem1, .pglobal = &ui_rowitem1 },
    { .kind = SM_ITEM, .item = "Return",
      .handler = ui_event_rowitem2, .pglobal = &ui_rowitem2 },
};

/* ============================ 罗盘校准二级 (ui_page3item2) ============================ */
static const sm_row_t kCompassCalibRows[] = {
    { .kind = SM_ITEM, .item = "Calibration", .handler = ui_event_rowitem3, .pglobal = &ui_rowitem3 },
    { .kind = SM_ITEM, .item = "Declination", .handler = ui_event_rowitem4, .pglobal = &ui_rowitem4 },
    { .kind = SM_ITEM, .item = "Return",      .handler = ui_event_rowitem5, .pglobal = &ui_rowitem5 },
};

/* ============================ 设置页 (ui_contpagesetting) ============================ */
/* 创建顺序保持原生成代码的 1/2/3/4/6/5（也是焦点组顺序）。 */
static const sm_row_t kSettingRows[] = {
    { .kind = SM_LABEL, .icon = IMAGES_PATH "setitem1.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ui_event_settingrow1, .pglobal = &ui_settingrow1 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "setitem2.png",
      .handler = ui_event_settingrow2, .pglobal = &ui_settingrow2 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "setitem3.png",
      .handler = ui_event_settingrow3, .pglobal = &ui_settingrow3 },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "setitem4.png",
      .handler = ui_event_settingrow4, .pglobal = &ui_settingrow4 },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "setitem6.png",
      .handler = ui_event_settingrow6, .pglobal = &ui_settingrow6 },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "setitem5.png",
      .handler = ui_event_settingrow5, .pglobal = &ui_settingrow5 },
};

/* ============================ 分划板二级 (ui_contpagereticle) ============================ */
static const sm_row_t kReticleRows[] = {
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "displayswitch.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ev_visible, .pglobal = &ui_reticlerow1 },
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "rotationswitch.png",
      .recolor = 0xD9D9D9, .recolor_opa = 255,
      .handler = ev_rotate, .pglobal = &ui_reticlerow2 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "guntype.png", .item = "G1",
      .handler = ev_gun_type, .pglobal = &ui_reticlerow3 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "reticlestyle.png", .item = "S1",
      .handler = ev_style, .pglobal = &ui_reticlerow4 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "reticlecolor.png", .item = "C1",
      .handler = ev_color, .pglobal = &ui_reticlerow5 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "reticlereset.png",
      .handler = ev_reset, .pglobal = &ui_reticlerow6 },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "adddistance.png",
      .handler = ev_add_distance, .pglobal = &ui_reticlerow7 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "save.png",
      .recolor = 0x000000, .recolor_opa = 40,
      .handler = ev_save, .pglobal = &ui_reticlerow8 },
};

/* ============================ 分划板三级 (ui_contpagedistance) ============================ */
static const sm_row_t kDistanceRows[] = {
    { .kind = SM_ENTER, .icon = IMAGES_PATH "CalibrationSetting.png",
      .handler = ev_level3, .pglobal = &ui_distancerow1 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "SetPrimacyDistance.png",
      .handler = ev_level3, .pglobal = &ui_distancerow2 },
    { .kind = SM_ENTER, .icon = IMAGES_PATH "ModifyDistance.png",
      .handler = ev_level3, .pglobal = &ui_distancerow3 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "DeleteDistance.png",
      .handler = ev_level3, .pglobal = &ui_distancerow4 },
};

/* ============================ 分划板四级 (ui_contpagecalibration) ============================ */
static const sm_row_t kCalibrationRows[] = {
    { .kind = SM_LABEL, .icon = IMAGES_PATH "calibrationrow1.png", .item = "-512",
      .handler = ev_level4, .pglobal = &ui_calibrationrow1 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "calibrationrow2.png", .item = "-512",
      .handler = ev_level4, .pglobal = &ui_calibrationrow2 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "calibrationrow3.png",
      .handler = ev_level4, .pglobal = &ui_calibrationrow3 },
    { .kind = SM_LABEL, .icon = IMAGES_PATH "calibrationrow4.png", .item = "1",
      .handler = ev_level4, .pglobal = &ui_calibrationrow4 },
    { .kind = SM_SWITCH, .icon = IMAGES_PATH "calibrationrow5.png",
      .handler = ev_level4, .pglobal = &ui_calibrationrow5 },
};

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* 构建后应用初始状态（原生成代码里写在 create 之后的动态文本）。 */
static void menu_sub_apply_initial_state(void)
{
    if(ui_menu1row4) {
        lv_label_set_text(ui_comp_get_child(ui_menu1row4, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                          DistanceUnit.des[DistanceUnit.index]);
    }
    if(ui_settingrow3) {
        lv_label_set_text(ui_comp_get_child(ui_settingrow3, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                          Language.des[Language.index]);
    }
    if(ui_rowitem1) {
        lv_label_set_text_fmt(ui_comp_get_child(ui_rowitem1, UI_COMP_ROWITEM1_LABEL),
                              "%d minutes",
                              StandbyTime);
    }
}

void menu_sub_build_all(void)
{
    const sm_group_t groups[] = {
        { ui_contpage, kRfRows, (uint16_t)ARRAY_LEN(kRfRows) },
        { ui_contitem2, kModeRows, (uint16_t)ARRAY_LEN(kModeRows) },
        { ui_page3item1, kStandbyRows, (uint16_t)ARRAY_LEN(kStandbyRows) },
        { ui_page3item2, kCompassCalibRows, (uint16_t)ARRAY_LEN(kCompassCalibRows) },
        { ui_contpagesetting, kSettingRows, (uint16_t)ARRAY_LEN(kSettingRows) },
        { ui_contpagereticle, kReticleRows, (uint16_t)ARRAY_LEN(kReticleRows) },
        { ui_contpagedistance, kDistanceRows, (uint16_t)ARRAY_LEN(kDistanceRows) },
        { ui_contpagecalibration, kCalibrationRows, (uint16_t)ARRAY_LEN(kCalibrationRows) },
    };

    menu_sub_build(groups, (uint32_t)ARRAY_LEN(groups));
    menu_sub_apply_initial_state();
}

//
// Created by 19108 on 25-7-26.
//

#include <stdio.h>

#include "ui_MenuContent.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
extern int IMAGE_COUNT;
MenuState menu_state = {.current_items = 0, .current_index = 0, .current_item_state = 0};
MenuState menu_state_3 = {.current_items = 0, .current_index = 0, .current_item_state = 0};

ImageModeMenu imageModeMenu = {.dayNight = {.des = {"白天", "黑夜"}, .count = 2, .index = 0},
                               .fusionMode = {.des = {"可见光", "红外", "融合"}, .count = 3, .index = 0},
                               .detectSwitch = {.des = {"开", "关"}, .count = 2, .index = 1}};

VisibleParamMenu visibleParamMenu = {
    .brightness = 4, .contrast = 4, .fogSwitch = {.des = {"开", "关"}, .count = 2, .index = 1}, .fogStrength = 4};

InfraredParamMenu infraredParamMenu = {.brightness = 4, .contrast = 4};

GpsMenu gpsMenu = {
    .power = {.des = {"开", "关"}, .count = 2, .index = 0},
    .mode = {.des = {"BD", "GPS", "GLONASS", "GNSS"}, .count = 4, .index = 0},
};

CompassMenu compassMenu = {
    .power = {.des = {"开", "关"}, .count = 2, .index = 0}, .total = 0, .ui_frac = 0, .ui_int = 0, .neg_zero = false};

SetMenu setMenu = {.language = {.des = {"中文", "英文", "俄文", "阿拉伯语"}, .count = 4, .index = 0},
                   .wifi = {.des = {"开", "关"}, .count = 2, .index = 1}};

PseudoMenu pseudoMenu = {
    .pseudo = {.des = {"白热", "黑热", "铁红", "沙漠黄", "绿热", "红热", "凸显", "勾边"}, .count = 8, .index = 0},
};

RangeMenu rangeMenu = {.power = {.des = {"开", "关"}, .count = 2, .index = 1},
                       .frequency = {.des = {"单次", "1HZ"}, .count = 2, .index = 0},
                       .duration = {.des = {"单次", "10", "30", "60", "一直"}, .count = 5, .index = 0}};

DisplayMenu display = {.pipPower = {.des = {"开", "关"}, .count = 2, .index = 1},
                       .expPower = {.des = {"开", "关"}, .count = 2, .index = 1},
                       .zoom = {.des = {"x1", "x2", "x4", "x8"}, .count = 4, .index = 0},
                       .brightness = 4,
                       .contrast = 4};

Holder holder = {.up = {.des = {"停止", "开始"}, .count = 2, .index = 1},
                 .down = {.des = {"停止", "开始"}, .count = 2, .index = 1},
                 .left = {.des = {"停止", "开始"}, .count = 2, .index = 1},
                 .right = {.des = {"停止", "开始"}, .count = 2, .index = 1},
                 .horizontal = 8,
                 .vertical = 8};

BadPoint badPoint = {.threshold = 0, .bpnum = 0};

static void
set_selected_item_style(lv_obj_t* item) {
    // 设置图像和文本为选中样式 (text2)
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I3),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I3),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1L1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR, _ui_theme_color_text2);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1L2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR, _ui_theme_color_text2);
}

static void
set_navigation_item_style(lv_obj_t* item) {
    // 恢复图像和文本为默认样式 (text1)
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I3),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1I3),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_IMAGE_RECOLOR_OPA,
                                           _ui_theme_alpha_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1L1),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR, _ui_theme_color_text1);
    ui_object_set_themeable_style_property(ui_comp_get_child(item, UI_COMP_MCITEM_MCP2P1L2),
                                           LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR, _ui_theme_color_text1);
}

void
group_add_menu_item(void) {
    menu_state.current_item_state = NAVIGATION_STATE;
    lv_group_remove_all_objs(keypad_group);
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
}

void
ui_MenuContent_1_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            imageModeMenu.dayNight.index =
                                (imageModeMenu.dayNight.index - 1 + imageModeMenu.dayNight.count)
                                % imageModeMenu.dayNight.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(imageModeMenu.dayNight.des[imageModeMenu.dayNight.index]));
                            UiIpcSendDayNightRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustDayNight){.mode = imageModeMenu.dayNight.index});
                        } break;
                        case 1: {
                            imageModeMenu.fusionMode.index =
                                (imageModeMenu.fusionMode.index - 1 + imageModeMenu.fusionMode.count)
                                % imageModeMenu.fusionMode.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(imageModeMenu.fusionMode.des[imageModeMenu.fusionMode.index]));
                            if (imageModeMenu.fusionMode.index == 0) {
                                lv_image_set_src(ui_MI, IMAGES_PATH "mode1.png");
                            } else if (imageModeMenu.fusionMode.index == 1) {
                                lv_image_set_src(ui_MI, IMAGES_PATH "mode2.png");
                            } else if (imageModeMenu.fusionMode.index == 2) {
                                lv_image_set_src(ui_MI, IMAGES_PATH "mode3.png");
                            }
                            UiIpcSendObserveModeRequest(global_parameters.send_msg_queue_id, &(UiRequestSwitchMainObserveMode){.mainObserveMode = imageModeMenu.fusionMode.index});
                        } break;
                        case 2: {
                            imageModeMenu.detectSwitch.index =
                                (imageModeMenu.detectSwitch.index - 1 + imageModeMenu.detectSwitch.count)
                                % imageModeMenu.detectSwitch.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(imageModeMenu.detectSwitch.des[imageModeMenu.detectSwitch.index]));
                            UiIpcSendRecognitionSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRecognitionSwitch){.sw = !imageModeMenu.detectSwitch.index});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            imageModeMenu.dayNight.index =
                                (imageModeMenu.dayNight.index + 1) % imageModeMenu.dayNight.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(imageModeMenu.dayNight.des[imageModeMenu.dayNight.index]));
                            UiIpcSendDayNightRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustDayNight){.mode = imageModeMenu.dayNight.index});
                        } break;
                        case 1: {
                            imageModeMenu.fusionMode.index =
                                (imageModeMenu.fusionMode.index + 1) % imageModeMenu.fusionMode.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(imageModeMenu.fusionMode.des[imageModeMenu.fusionMode.index]));
                            if (imageModeMenu.fusionMode.index == 0) {
                                lv_image_set_src(ui_MI, IMAGES_PATH "mode1.png");
                            } else if (imageModeMenu.fusionMode.index == 1) {
                                lv_image_set_src(ui_MI, IMAGES_PATH "mode2.png");
                            } else if (imageModeMenu.fusionMode.index == 2) {
                                lv_image_set_src(ui_MI, IMAGES_PATH "mode3.png");
                            }
                            UiIpcSendObserveModeRequest(global_parameters.send_msg_queue_id, &(UiRequestSwitchMainObserveMode){.mainObserveMode = imageModeMenu.fusionMode.index});
                        } break;
                        case 2: {
                            imageModeMenu.detectSwitch.index =
                                (imageModeMenu.detectSwitch.index + 1) % imageModeMenu.detectSwitch.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(imageModeMenu.detectSwitch.des[imageModeMenu.detectSwitch.index]));
                            UiIpcSendRecognitionSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRecognitionSwitch){.sw = !imageModeMenu.detectSwitch.index});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        if (imageModeMenu.fusionMode.index == 0) {
                            lv_group_remove_obj(ui_MP1I3);
                        } else if (imageModeMenu.fusionMode.index == 1) {
                            lv_group_remove_obj(ui_MP1I2);
                        }
                        /* 用图标控件指针定位，不要用 ui_MP1I[下标]：下标映射随
                         * gnssCount 变（无 GNSS 时整体前移一位，见 msgNotify.c
                         * set_perpheral_data），下标会落到相邻图标上。 */
                        lv_group_focus_obj(ui_MP1I1);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }
                break;
            default: break;
        }
    }
}

void
ui_MenuContent_1(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 4;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("图像模式"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeitem1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("日夜切换"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                      _(imageModeMenu.dayNight.des[imageModeMenu.dayNight.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("模式切换"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                      _(imageModeMenu.fusionMode.des[imageModeMenu.fusionMode.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeitem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("目标识别"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                      _(imageModeMenu.detectSwitch.des[imageModeMenu.detectSwitch.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));
    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_1_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 1;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I1, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemode-2.png");
}

void
ui_MenuContent_2_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            visibleParamMenu.brightness -= 1;
                            if (visibleParamMenu.brightness < 0) {
                                visibleParamMenu.brightness = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                visibleParamMenu.brightness);
                            UiIpcSendCameraBrightnessRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustCameraBrightness){.brightness = (uint8_t)((float)visibleParamMenu.brightness * 12.5f)});
                        } break;
                        case 1: {
                            visibleParamMenu.contrast -= 1;
                            if (visibleParamMenu.contrast < 0) {
                                visibleParamMenu.contrast = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                visibleParamMenu.contrast);
                            UiIpcSendCameraContrastRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustCameraContrast){.contrast = (uint8_t)((float)visibleParamMenu.contrast * 12.5f)});
                        } break;
                        case 2: {
                            visibleParamMenu.fogSwitch.index =
                                (visibleParamMenu.fogSwitch.index - 1 + visibleParamMenu.fogSwitch.count)
                                % visibleParamMenu.fogSwitch.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(visibleParamMenu.fogSwitch.des[visibleParamMenu.fogSwitch.index]));
                            UiIpcSendFogSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustFogSwitch){.sw = !visibleParamMenu.fogSwitch.index});
                        } break;
                        case 3: {
                            visibleParamMenu.fogStrength -= 1;
                            if (visibleParamMenu.fogStrength < 0) {
                                visibleParamMenu.fogStrength = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                visibleParamMenu.fogStrength);
                            UiIpcSendFogIntensityRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustFogIntensity){.intensity = (uint8_t)((float)visibleParamMenu.fogStrength * 12.5f)});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            visibleParamMenu.brightness += 1;
                            if (visibleParamMenu.brightness > 8) {
                                visibleParamMenu.brightness = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                visibleParamMenu.brightness);
                            UiIpcSendCameraBrightnessRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustCameraBrightness){.brightness = (uint8_t)((float)visibleParamMenu.brightness * 12.5f)});
                        } break;
                        case 1: {
                            visibleParamMenu.contrast += 1;
                            if (visibleParamMenu.contrast > 8) {
                                visibleParamMenu.contrast = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                visibleParamMenu.contrast);
                            UiIpcSendCameraContrastRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustCameraContrast){.contrast = (uint8_t)((float)visibleParamMenu.contrast * 12.5f)});
                        } break;
                        case 2: {
                            visibleParamMenu.fogSwitch.index =
                                (visibleParamMenu.fogSwitch.index + 1) % visibleParamMenu.fogSwitch.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(visibleParamMenu.fogSwitch.des[visibleParamMenu.fogSwitch.index]));
                            UiIpcSendFogSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustFogSwitch){.sw = !visibleParamMenu.fogSwitch.index});
                        } break;
                        case 3: {
                            visibleParamMenu.fogStrength += 1;
                            if (visibleParamMenu.fogStrength > 8) {
                                visibleParamMenu.fogStrength = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                visibleParamMenu.fogStrength);
                            UiIpcSendFogIntensityRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustFogIntensity){.intensity = (uint8_t)((float)visibleParamMenu.fogStrength * 12.5f)});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I2);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }

                break;
            default: break;
        }
    }
}

void
ui_MenuContent_2(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 5;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("图像参数（可见光）"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("亮度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2), "%d", visibleParamMenu.brightness);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("对比度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), "%d", visibleParamMenu.contrast);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem4.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("透雾开关"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                      _(visibleParamMenu.fogSwitch.des[visibleParamMenu.fogSwitch.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem4.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("透雾强度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), "%d", visibleParamMenu.fogStrength);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2), _(""));
    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_2_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 2;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I2, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodelight-2.png");
}

void
ui_MenuContent_3_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            infraredParamMenu.brightness -= 1;
                            if (infraredParamMenu.brightness < 0) {
                                infraredParamMenu.brightness = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                infraredParamMenu.brightness);
                            UiIpcSendInfraredBrightnessRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredBrightness){.brightness = (uint8_t)((float)infraredParamMenu.brightness * 12.5f)});
                        } break;
                        case 1: {
                            infraredParamMenu.contrast -= 1;
                            if (infraredParamMenu.contrast < 0) {
                                infraredParamMenu.contrast = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                infraredParamMenu.contrast);
                            UiIpcSendInfraredContrastRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredContrast){.contrast = (uint8_t)((float)infraredParamMenu.contrast * 12.5f)});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            infraredParamMenu.brightness += 1;
                            if (infraredParamMenu.brightness > 8) {
                                infraredParamMenu.brightness = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                infraredParamMenu.brightness);
                            UiIpcSendInfraredBrightnessRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredBrightness){.brightness = (uint8_t)((float)infraredParamMenu.brightness * 12.5f)});
                        } break;
                        case 1: {
                            infraredParamMenu.contrast += 1;
                            if (infraredParamMenu.contrast > 8) {
                                infraredParamMenu.contrast = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                infraredParamMenu.contrast);
                            UiIpcSendInfraredContrastRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredContrast){.contrast = (uint8_t)((float)infraredParamMenu.contrast * 12.5f)});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (int i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I3);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                        if (menu_state.current_index == 2) {
                            set_ir_image_hint();
                        }
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }

                break;
            default: break;
        }
    }
}

void
ui_MenuContent_3(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 4;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("图像参数（红外）"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("亮度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2), "%d", infraredParamMenu.brightness);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("对比度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), "%d", infraredParamMenu.contrast);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem5.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("坏点清除"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_3_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 3;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I3, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "Imagemodeir-2.png");
}

void
ui_MenuContent_3_1_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state_3.current_item_state == NAVIGATION_STATE) {
                    menu_state_3.current_index =
                        (menu_state_3.current_index - 1 + menu_state_3.current_items) % menu_state_3.current_items;
                    if (menu_state_3.current_index == 0) {
                        menu_state_3.current_index = 5;
                    }
                    lv_group_focus_obj(ui_MCP3P[menu_state_3.current_index]);
                } else {
                    switch (menu_state_3.current_index) {
                        case 1: {
                            if (badPoint.threshold != 0) {
                                badPoint.threshold -= 1;
                            }
                            if (badPoint.threshold < badPoint.threshold_min) {
                                badPoint.threshold = badPoint.threshold_min;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP3P[menu_state_3.current_index], UI_COMP_MCITEM_MCP2P1L2), "%u",
                                badPoint.threshold);
                            UiRequestInfraredSetBadPixelThreshold threshold_st;
                            threshold_st.threshold = badPoint.threshold;
                            UiIpcSendInfraredSetBadPixelThresholdRequest(global_parameters.send_msg_queue_id, &threshold_st);
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state_3.current_item_state == NAVIGATION_STATE) {
                    menu_state_3.current_index = (menu_state_3.current_index + 1) % menu_state_3.current_items;
                    if (menu_state_3.current_index == 0) {
                        menu_state_3.current_index = 1;
                    }
                    lv_group_focus_obj(ui_MCP3P[menu_state_3.current_index]);
                } else {
                    switch (menu_state_3.current_index) {
                        case 1: {
                            badPoint.threshold += 1;
                            if (badPoint.threshold > badPoint.threshold_max) {
                                badPoint.threshold = badPoint.threshold_max;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP3P[menu_state_3.current_index], UI_COMP_MCITEM_MCP2P1L2), "%u",
                                badPoint.threshold);
                            UiRequestInfraredSetBadPixelThreshold threshold_st;
                            threshold_st.threshold = badPoint.threshold;
                            UiIpcSendInfraredSetBadPixelThresholdRequest(global_parameters.send_msg_queue_id, &threshold_st);
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state_3.current_item_state == NAVIGATION_STATE) {
                    if (menu_state_3.current_index == 1) {
                        menu_state_3.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP3P[menu_state_3.current_index]);
                        set_selected_item_style(ui_MCP3P[menu_state_3.current_index]);
                    } else {
                        if (menu_state_3.current_index == menu_state_3.current_items - 1) {
                            lv_obj_set_hidden(ui_MCP3, true);
                            lv_group_remove_all_objs(keypad_group);
                            for (int i = 0; i < (int)menu_state.current_items; i++) {
                                lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                            }
                            lv_group_focus_obj(ui_MCP2P[2]);
                            menu_state.current_item_state = NAVIGATION_STATE;
                            set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                        } else {
                            UiRequestInfraredBadPixelOperate request_type;
                            if (menu_state_3.current_index == 2) {
                                request_type.opType = 0;
                                UiIpcSendInfraredBadPixelOperateRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (menu_state_3.current_index == 3) {
                                request_type.opType = 1;
                                UiIpcSendInfraredBadPixelOperateRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (menu_state_3.current_index == 4) {
                                request_type.opType = 2;
                                UiIpcSendInfraredBadPixelOperateRequest(global_parameters.send_msg_queue_id, &request_type);
                            }
                        }
                    }
                } else {
                    menu_state_3.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 1; i < (int)menu_state_3.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP3P[i]);
                    }
                    lv_group_focus_obj(ui_MCP3P[menu_state_3.current_index]);
                    set_navigation_item_style(ui_MCP3P[menu_state_3.current_index]);
                }

                break;
            default: break;
        }
    }
}

void
ui_MenuContent_3_1(void) {
    menu_state_3.current_items = lv_obj_get_child_count(ui_MCP3);
    for (int i = 0; i < (int)menu_state_3.current_items; i++) {
        lv_obj_delete(ui_MCP3P[i]);
    }
    menu_state_3.current_items = 6;
    for (int i = 0; i < (int)menu_state_3.current_items; i++) {
        ui_MCP3P[i] = ui_MCITEM_create(ui_MCP3);
    }

    lv_label_set_text(ui_comp_get_child(ui_MCP3P[0], UI_COMP_MCITEM_MCP2P1L1), _("坏点数量"));
    lv_label_set_text(ui_comp_get_child(ui_MCP3P[0], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_label_set_text(ui_comp_get_child(ui_MCP3P[1], UI_COMP_MCITEM_MCP2P1L1), _("阈值"));
    lv_image_set_src(ui_comp_get_child(ui_MCP3P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP3P[1], UI_COMP_MCITEM_MCP2P1L2), "%u", badPoint.threshold);
    lv_image_set_src(ui_comp_get_child(ui_MCP3P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_label_set_text(ui_comp_get_child(ui_MCP3P[2], UI_COMP_MCITEM_MCP2P1L1), _("清除"));
    lv_label_set_text(ui_comp_get_child(ui_MCP3P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_label_set_text(ui_comp_get_child(ui_MCP3P[3], UI_COMP_MCITEM_MCP2P1L1), _("恢复"));
    lv_label_set_text(ui_comp_get_child(ui_MCP3P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_label_set_text(ui_comp_get_child(ui_MCP3P[4], UI_COMP_MCITEM_MCP2P1L1), _("保存"));
    lv_label_set_text(ui_comp_get_child(ui_MCP3P[4], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_label_set_text(ui_comp_get_child(ui_MCP3P[5], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP3P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MCP3);
    lv_obj_align_to(ui_MCP3, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, HINT_X, 0);
    lv_obj_set_hidden(ui_MCP3, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 1; i < (int)menu_state_3.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP3P[i], ui_MenuContent_3_1_event_cb, LV_EVENT_ALL, NULL);
        lv_group_add_obj(keypad_group, ui_MCP3P[i]);
    }
    menu_state_3.current_index = 1;
    menu_state_3.current_item_state = NAVIGATION_STATE;
    UiRequestInfraredSetBadPixelThreshold threshold_st;
    threshold_st.threshold = badPoint.threshold;
    UiIpcSendInfraredSetBadPixelThresholdRequest(global_parameters.send_msg_queue_id, &threshold_st);
}

void
ui_MenuContent_4_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            gpsMenu.power.index = (gpsMenu.power.index - 1 + gpsMenu.power.count) % gpsMenu.power.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(gpsMenu.power.des[gpsMenu.power.index]));
                            UiIpcSendGnssSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustGnssSwitch){.sw = !gpsMenu.power.index});
                            if (gpsMenu.power.index == 0) {
                                gnss_first_flag = 0;
                                lv_obj_set_style_image_recolor(ui_SI2, lv_color_hex(0xFFFFFF),
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                lv_obj_set_style_image_recolor_opa(ui_SI2, LV_OPA_COVER,
                                                                   LV_PART_MAIN | LV_STATE_DEFAULT);
                                lv_label_set_text_fmt(ui_SL2, "%d", 0);
                            } else {
                                lv_obj_set_hidden(ui_LocalCoord, true);
                                lv_obj_set_style_image_recolor(ui_SI2, lv_color_hex(0xADADAD),
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                lv_obj_set_style_image_recolor_opa(ui_SI2, LV_OPA_COVER,
                                                                   LV_PART_MAIN | LV_STATE_DEFAULT);
                                lv_label_set_text(ui_SL2, " ");
                            }
                        } break;
                        case 1: {
                            gpsMenu.mode.index = (gpsMenu.mode.index - 1 + gpsMenu.mode.count) % gpsMenu.mode.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(gpsMenu.mode.des[gpsMenu.mode.index]));
                            UiIpcSendGnssSystemRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustGnssSystem){.system = gpsMenu.mode.index});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            gpsMenu.power.index = (gpsMenu.power.index + 1) % gpsMenu.power.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(gpsMenu.power.des[gpsMenu.power.index]));
                            UiIpcSendGnssSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustGnssSwitch){.sw = !gpsMenu.power.index});
                            if (gpsMenu.power.index == 0) {
                                gnss_first_flag = 0;
                                lv_obj_set_style_image_recolor(ui_SI2, lv_color_hex(0xFFFFFF),
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                lv_obj_set_style_image_recolor_opa(ui_SI2, LV_OPA_COVER,
                                                                   LV_PART_MAIN | LV_STATE_DEFAULT);
                                lv_label_set_text_fmt(ui_SL2, "%d", 0);
                            } else {
                                lv_obj_set_hidden(ui_LocalCoord, true);
                                lv_obj_set_style_image_recolor(ui_SI2, lv_color_hex(0xADADAD),
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                lv_obj_set_style_image_recolor_opa(ui_SI2, LV_OPA_COVER,
                                                                   LV_PART_MAIN | LV_STATE_DEFAULT);
                                lv_label_set_text(ui_SL2, " ");
                            }
                        } break;
                        case 1: {
                            gpsMenu.mode.index = (gpsMenu.mode.index + 1) % gpsMenu.mode.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(gpsMenu.mode.des[gpsMenu.mode.index]));
                            UiIpcSendGnssSystemRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustGnssSystem){.system = gpsMenu.mode.index});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I4);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }

                break;
            default: break;
        }
    }
}

void
ui_MenuContent_4(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 3;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("卫星定位"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modegpsitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("开关"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                      _(gpsMenu.power.des[gpsMenu.power.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modegpsitem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("定位系统"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(gpsMenu.mode.des[gpsMenu.mode.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_4_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 4;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I4, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modegps-2.png");
}

void
update_from_total(void) {
    int t = compassMenu.total;

    int sign = (t < 0) ? -1 : 1;
    int abs_t = (t < 0) ? -t : t;
    int mag_i = abs_t / 100;
    int frac = abs_t % 100;

    if (abs_t < 100 && t < 0) {
        compassMenu.ui_int = 0;
        compassMenu.ui_frac = frac;
        compassMenu.neg_zero = true;
    } else {
        compassMenu.ui_int = sign * mag_i;
        compassMenu.ui_frac = frac;
        compassMenu.neg_zero = false;
    }

    /* buf was 8 bytes: an int needs up to 11 chars incl. sign, so widen it
       and bound the writes (previously -Wformat-overflow). */
    char buf[16];
    if (compassMenu.ui_int == 0 && compassMenu.neg_zero) {
        strcpy(buf, "-0");
    } else {
        snprintf(buf, sizeof(buf), "%d", compassMenu.ui_int);
    }
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), buf);

    snprintf(buf, sizeof(buf), ". %02d", compassMenu.ui_frac);
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), buf);
}

void
ui_MenuContent_5_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            compassMenu.power.index =
                                (compassMenu.power.index - 1 + compassMenu.power.count) % compassMenu.power.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(compassMenu.power.des[compassMenu.power.index]));
                            UiIpcSendCompassSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustCompassSwitch){.sw = !compassMenu.power.index});
                            if (compassMenu.power.index == 0) {
                                lv_obj_set_hidden(ui_Pitch, false);
                                lv_obj_set_hidden(ui_Dir, false);
                                lv_obj_set_hidden(ui_Azimuth, false);
                                lv_obj_set_hidden(ui_ROL1, false);
                                lv_obj_set_hidden(ui_PL1, false);
                            } else {
                                lv_obj_set_hidden(ui_Pitch, true);
                                lv_obj_set_hidden(ui_Dir, true);
                                lv_obj_set_hidden(ui_Azimuth, true);
                                lv_obj_set_hidden(ui_ROL1, true);
                                lv_obj_set_hidden(ui_PL1, true);
                            }
                        } break;
                        case 2: {
                            if (compassMenu.total <= 18000 - 100) {
                                compassMenu.total += 100;
                            }
                            update_from_total();
                            UiIpcSendSetCompassDeclinationRequest(global_parameters.send_msg_queue_id, &(UiRequestSetCompassDeclination){.declination = (float)compassMenu.total / 100.0f});
                        } break;
                        case 3: {
                            if (compassMenu.total < 18000) {
                                compassMenu.total += 1;
                            }
                            update_from_total();
                            UiIpcSendSetCompassDeclinationRequest(global_parameters.send_msg_queue_id, &(UiRequestSetCompassDeclination){.declination = (float)compassMenu.total / 100.0f});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            compassMenu.power.index = (compassMenu.power.index + 1) % compassMenu.power.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(compassMenu.power.des[compassMenu.power.index]));
                            UiIpcSendCompassSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustCompassSwitch){.sw = !compassMenu.power.index});
                            if (compassMenu.power.index == 0) {
                                lv_obj_set_hidden(ui_Pitch, false);
                                lv_obj_set_hidden(ui_Dir, false);
                                lv_obj_set_hidden(ui_Azimuth, false);
                                lv_obj_set_hidden(ui_ROL1, false);
                                lv_obj_set_hidden(ui_PL1, false);
                            } else {
                                lv_obj_set_hidden(ui_Pitch, true);
                                lv_obj_set_hidden(ui_Dir, true);
                                lv_obj_set_hidden(ui_Azimuth, true);
                                lv_obj_set_hidden(ui_ROL1, true);
                                lv_obj_set_hidden(ui_PL1, true);
                            }
                        } break;
                        case 2: {
                            if (compassMenu.total >= -18000 + 100) {
                                compassMenu.total -= 100;
                            }
                            update_from_total();
                            UiIpcSendSetCompassDeclinationRequest(global_parameters.send_msg_queue_id, &(UiRequestSetCompassDeclination){.declination = (float)compassMenu.total / 100.0f});
                        } break;
                        case 3: {
                            if (compassMenu.total > -18000) {
                                compassMenu.total -= 1;
                            }
                            update_from_total();
                            UiIpcSendSetCompassDeclinationRequest(global_parameters.send_msg_queue_id, &(UiRequestSetCompassDeclination){.declination = (float)compassMenu.total / 100.0f});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I5);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);

                        switch (menu_state.current_index) {
                            case 1: compass_calibration_hint(); break;
                            case 4: compass_save_hint(); break;
                            default: break;
                        }
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }
                break;
            default: break;
        }
    }
}

void
ui_MenuContent_5(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 6;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("电子罗盘"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modecompassitem1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("开关"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                      _(compassMenu.power.des[compassMenu.power.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modecompassitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("校正"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modecompassitem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("磁偏角补偿"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modecompassitem3.png");
    lv_obj_set_style_image_opa(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), LV_OPA_TRANSP, LV_PART_MAIN);
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _(""));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");
    update_from_total();

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modecompassitem4.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("保存"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_5_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 5;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I5, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modecompass-2.png");
}

void
ui_MenuContent_7_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        UiRequestSaveLanguageConfig request_type;

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {

                            setMenu.language.index =
                                (setMenu.language.index - 1 + setMenu.language.count) % setMenu.language.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(setMenu.language.des[setMenu.language.index]));
                            if (setMenu.language.index == 0) {
                                lv_i18n_set_locale("zh");
                                request_type.langType = 0;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 1) {
                                lv_i18n_set_locale("en");
                                request_type.langType = 1;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 2) {
                                lv_i18n_set_locale("ru");
                                request_type.langType = 2;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 3) {
                                lv_i18n_set_locale("ar");
                                request_type.langType = 3;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            }
                            ui_self_screen_relocalize();
                            ui_Initial_interface_screen_relocalize();
                            ui_Playback_list_screen_relocalize();
                            ui_Video_playback_screen_relocalize();
                            for (int i = 0; i < (int)menu_state.current_items; i++) {
                                if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0) {
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L1),
                                                               ui_font_MiSansArabicRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L2),
                                                               ui_font_MiSansArabicRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                } else {
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L1),
                                                               ui_font_MiSansRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L2),
                                                               ui_font_MiSansRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                            lv_label_set_text(ui_MCP1L1, _("设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("语言"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                                              _(setMenu.language.des[setMenu.language.index]));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1),
                                              _("恢复出厂设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(""));

                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("格式化"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1),
                                              _("日期时间设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("WIFI开关"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2),
                                              _(setMenu.wifi.des[setMenu.wifi.index]));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1),
                                              _("WIFI信息显示"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L1), _("版本"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L2), _(""));
                        } break;
                        case 4: {
                            setMenu.wifi.index = (setMenu.wifi.index - 1 + setMenu.wifi.count) % setMenu.wifi.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(setMenu.wifi.des[setMenu.wifi.index]));
                            UiIpcSendWifiSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustWifiSwitch){.sw = !setMenu.wifi.index});
                            if (setMenu.wifi.index == 1) {
                                lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-1.png");
                            } else {
                                lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-2.png");
                            }
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            setMenu.language.index = (setMenu.language.index + 1) % setMenu.language.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(setMenu.language.des[setMenu.language.index]));
                            if (setMenu.language.index == 0) {
                                lv_i18n_set_locale("zh");
                                request_type.langType = 0;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 1) {
                                lv_i18n_set_locale("en");
                                request_type.langType = 1;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 2) {
                                lv_i18n_set_locale("ru");
                                request_type.langType = 2;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            } else if (setMenu.language.index == 3) {
                                lv_i18n_set_locale("ar");
                                request_type.langType = 3;
                                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &request_type);
                            }
                            ui_self_screen_relocalize();
                            ui_Initial_interface_screen_relocalize();
                            ui_Playback_list_screen_relocalize();
                            ui_Video_playback_screen_relocalize();
                            for (int i = 0; i < (int)menu_state.current_items; i++) {
                                if (lv_strcmp(lv_i18n_get_current_locale(), "ar") == 0) {
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L1),
                                                               ui_font_MiSansArabicRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L2),
                                                               ui_font_MiSansArabicRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                } else {
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L1),
                                                               ui_font_MiSansRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                    lv_obj_set_style_text_font(ui_comp_get_child(ui_MCP2P[i], UI_COMP_MCITEM_MCP2P1L2),
                                                               ui_font_MiSansRegularttf14,
                                                               LV_PART_MAIN | LV_STATE_DEFAULT);
                                }
                            }
                            lv_label_set_text(ui_MCP1L1, _("设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("语言"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                                              _(setMenu.language.des[setMenu.language.index]));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1),
                                              _("恢复出厂设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("格式化"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1),
                                              _("日期时间设置"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("WIFI开关"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2),
                                              _(setMenu.wifi.des[setMenu.wifi.index]));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1),
                                              _("WIFI信息显示"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L1), _("版本"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L2), _(""));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
                            lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L2), _(""));
                        } break;
                        case 4: {
                            setMenu.wifi.index = (setMenu.wifi.index + 1) % setMenu.wifi.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(setMenu.wifi.des[setMenu.wifi.index]));
                            UiIpcSendWifiSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustWifiSwitch){.sw = !setMenu.wifi.index});
                            if (setMenu.wifi.index == 1) {
                                lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-1.png");
                            } else {
                                lv_image_set_src(ui_SI1, IMAGES_PATH "wifi-2.png");
                            }
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        lv_obj_invalidate(ui_MenuContent);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I7);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);

                        switch (menu_state.current_index) {
                            case 1: set_restore_hint(); break;
                            case 2: set_format_hint(); break;
                            case 3: set_date_hint(); break;
                            case 5: UiIpcSendGetWifiInfoRequest(global_parameters.send_msg_queue_id); break;
                            case 6: UiIpcSendGetAppVersionRequest(global_parameters.send_msg_queue_id); break;
                            default: break;
                        }
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }
                break;
            default: break;
        }
    }
}

void
ui_MenuContent_7(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 8;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("设置"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("语言"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                      _(setMenu.language.des[setMenu.language.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("恢复出厂设置"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("格式化"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem4.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("日期时间设置"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem5.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("WIFI开关"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2), _(setMenu.wifi.des[setMenu.wifi.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem6.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1), _("WIFI信息显示"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modesetitem7.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L1), _("版本"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[7], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_7_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 7;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I7, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeset-2.png");
}

void
ui_MenuContent_9_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            pseudoMenu.pre_index = pseudoMenu.pseudo.index;
                            pseudoMenu.pseudo.index =
                                (pseudoMenu.pseudo.index - 1 + pseudoMenu.pseudo.count) % pseudoMenu.pseudo.count;
                            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredPseudoColor){.mode = pseudoMenu.pseudo.index});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            pseudoMenu.pre_index = pseudoMenu.pseudo.index;
                            pseudoMenu.pseudo.index = (pseudoMenu.pseudo.index + 1) % pseudoMenu.pseudo.count;
                            UiIpcSendInfraredPseudoColorRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustInfraredPseudoColor){.mode = pseudoMenu.pseudo.index});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I9);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }
                break;
            default: break;
        }
    }
}

void
ui_MenuContent_9(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 2;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("伪彩"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "modepseudoitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("类型"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                      _(pseudoMenu.pseudo.des[pseudoMenu.pseudo.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(""));
    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_9_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 9;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I9, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modePseudo-color-2.png");
}

void
ui_MenuContent_11_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            rangeMenu.power.index =
                                (rangeMenu.power.index - 1 + rangeMenu.power.count) % rangeMenu.power.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(rangeMenu.power.des[rangeMenu.power.index]));
                            UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &(UiRequestRangeFinderOperate){.sw = !rangeMenu.power.index});
                            if (rangeMenu.power.index == 1) {
                                lv_obj_set_hidden(ui_Plate1, true);
                                lv_obj_set_hidden(ui_Plate2, true);
                                lv_obj_set_hidden(ui_Range_Icon, true);
                                lv_obj_invalidate(ui_Plate1);
                                lv_obj_invalidate(ui_Plate2);
                                lv_obj_invalidate(ui_Range_Icon);
                            } else {
                                lv_obj_set_hidden(ui_Range_Icon, false);
                            }
                        } break;
                        case 1: {
                            rangeMenu.frequency.index =
                                (rangeMenu.frequency.index - 1 + rangeMenu.frequency.count) % rangeMenu.frequency.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(rangeMenu.frequency.des[rangeMenu.frequency.index]));
                            uint8_t frequency = 0;
                            int8_t duration = 0;
                            switch (rangeMenu.frequency.index) {
                                case 0: {
                                    frequency = 0;
                                    if (rangeMenu.duration.index != 0) {
                                        rangeMenu.duration.index = 0;
                                        lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                                                          _(rangeMenu.duration.des[rangeMenu.duration.index]));
                                        duration = 0;
                                        UiIpcSendAdjustRangeDurationRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeDuration){.duration = duration});
                                    }
                                } break;
                                case 1: {
                                    frequency = 1;
                                    if (rangeMenu.duration.index == 0) {
                                        rangeMenu.duration.index = 4;
                                        lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                                                          _(rangeMenu.duration.des[rangeMenu.duration.index]));
                                        duration = -1;
                                        UiIpcSendAdjustRangeDurationRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeDuration){.duration = duration});
                                    }
                                } break;
                                default: break;
                            }
                            UiIpcSendRangeFrequencyRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeFrequency){.freq = frequency});
                        } break;
                        case 2: {
                            rangeMenu.duration.index =
                                (rangeMenu.duration.index - 1 + rangeMenu.duration.count) % rangeMenu.duration.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(rangeMenu.duration.des[rangeMenu.duration.index]));
                            int8_t duration = 0;
                            uint8_t frequency = 0;
                            switch (rangeMenu.duration.index) {
                                case 0: {
                                    duration = 0;
                                } break;
                                case 1: {
                                    duration = 10;
                                } break;
                                case 2: {
                                    duration = 30;
                                } break;
                                case 3: {
                                    duration = 60;
                                } break;
                                case 4: {
                                    duration = -1;
                                } break;
                                default: break;
                            }
                            if (rangeMenu.duration.index == 0) {
                                if (rangeMenu.frequency.index != 0) {
                                    rangeMenu.frequency.index = 0;
                                    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                                                      _(rangeMenu.frequency.des[rangeMenu.frequency.index]));
                                    frequency = 0;
                                    UiIpcSendRangeFrequencyRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeFrequency){.freq = frequency});
                                }
                            } else {
                                if (rangeMenu.frequency.index == 0) {
                                    rangeMenu.frequency.index = 1;
                                    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                                                      _(rangeMenu.frequency.des[rangeMenu.frequency.index]));
                                    frequency = 1;
                                    UiIpcSendRangeFrequencyRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeFrequency){.freq = frequency});
                                }
                            }
                            UiIpcSendAdjustRangeDurationRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeDuration){.duration = duration});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            rangeMenu.power.index = (rangeMenu.power.index + 1) % rangeMenu.power.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(rangeMenu.power.des[rangeMenu.power.index]));
                            UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &(UiRequestRangeFinderOperate){.sw = !rangeMenu.power.index});
                            if (rangeMenu.power.index == 1) {
                                lv_obj_set_hidden(ui_Plate1, true);
                                lv_obj_set_hidden(ui_Plate2, true);
                                lv_obj_set_hidden(ui_Range_Icon, true);
                                lv_obj_invalidate(ui_Plate1);
                                lv_obj_invalidate(ui_Plate2);
                                lv_obj_invalidate(ui_Range_Icon);
                            } else {
                                lv_obj_set_hidden(ui_Range_Icon, false);
                            }
                        } break;
                        case 1: {
                            rangeMenu.frequency.index = (rangeMenu.frequency.index + 1) % rangeMenu.frequency.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(rangeMenu.frequency.des[rangeMenu.frequency.index]));
                            uint8_t frequency = 0;
                            int8_t duration = 0;
                            switch (rangeMenu.frequency.index) {
                                case 0: {
                                    frequency = 0;
                                    if (rangeMenu.duration.index != 0) {
                                        rangeMenu.duration.index = 0;
                                        lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                                                          _(rangeMenu.duration.des[rangeMenu.duration.index]));
                                        duration = 0;
                                        UiIpcSendAdjustRangeDurationRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeDuration){.duration = duration});
                                    }
                                } break;
                                case 1: {
                                    frequency = 1;
                                    if (rangeMenu.duration.index == 0) {
                                        rangeMenu.duration.index = 4;
                                        lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                                                          _(rangeMenu.duration.des[rangeMenu.duration.index]));
                                        duration = -1;
                                        UiIpcSendAdjustRangeDurationRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeDuration){.duration = duration});
                                    }
                                } break;
                                default: break;
                            }
                            UiIpcSendRangeFrequencyRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeFrequency){.freq = frequency});
                        } break;
                        case 2: {
                            rangeMenu.duration.index = (rangeMenu.duration.index + 1) % rangeMenu.duration.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(rangeMenu.duration.des[rangeMenu.duration.index]));
                            int8_t duration = 0;
                            uint8_t frequency = 0;
                            switch (rangeMenu.duration.index) {
                                case 0: {
                                    duration = 0;
                                } break;
                                case 1: {
                                    duration = 10;
                                } break;
                                case 2: {
                                    duration = 30;
                                } break;
                                case 3: {
                                    duration = 60;
                                } break;
                                case 4: {
                                    duration = -1;
                                } break;
                                default: break;
                            }
                            if (rangeMenu.duration.index == 0) {
                                if (rangeMenu.frequency.index != 0) {
                                    rangeMenu.frequency.index = 0;
                                    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                                                      _(rangeMenu.frequency.des[rangeMenu.frequency.index]));
                                    frequency = 0;
                                    UiIpcSendRangeFrequencyRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeFrequency){.freq = frequency});
                                }
                            } else {
                                if (rangeMenu.frequency.index == 0) {
                                    rangeMenu.frequency.index = 1;
                                    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                                                      _(rangeMenu.frequency.des[rangeMenu.frequency.index]));
                                    frequency = 1;
                                    UiIpcSendRangeFrequencyRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeFrequency){.freq = frequency});
                                }
                            }
                            UiIpcSendAdjustRangeDurationRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustRangeDuration){.duration = duration});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I11);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }
                break;
            default: break;
        }
    }
}

void
ui_MenuContent_11(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 4;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("测距机"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "Rangefinderitem1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("开关"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                      _(rangeMenu.power.des[rangeMenu.power.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "Rangefinderitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("测距频率"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                      _(rangeMenu.frequency.des[rangeMenu.frequency.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "Rangefinderitem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("测距时长（分钟）"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                      _(rangeMenu.duration.des[rangeMenu.duration.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_11_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 11;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I11, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeRangefinder-2.png");
}

void
ui_MenuContent_12_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            display.pipPower.index =
                                (display.pipPower.index - 1 + display.pipPower.count) % display.pipPower.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(display.pipPower.des[display.pipPower.index]));
                            UiIpcSendPipSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustPipSwitch){.sw = !display.pipPower.index});
                        } break;
                        case 1: {
                            display.expPower.index =
                                (display.expPower.index - 1 + display.expPower.count) % display.expPower.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(display.expPower.des[display.expPower.index]));
                            UiIpcSendExtendDisplaySwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustExtendDisplaySwitch){.sw = !display.expPower.index});
                        } break;
                        case 2: {
                            // int curRatio = 0;
                            // display.zoom.index = (display.zoom.index - 1 + display.zoom.count) % display.zoom.count;
                            // lv_label_set_text(
                            //     ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                            //     _(display.zoom.des[display.zoom.index]));
                            // switch (display.zoom.index) {
                            //     case 0: curRatio = 1; break;
                            //     case 1: curRatio = 2; break;
                            //     case 2: curRatio = 4; break;
                            //     case 3: curRatio = 8; break;
                            //     default: break;
                            // }
                            // lv_label_set_text_fmt(ui_SL1, "X%d", curRatio);
                            UiIpcSendVideoZoomRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustVideoZoom){.direction = 0});
                        } break;
                        case 3: {
                            display.brightness -= 1;
                            if (display.brightness < 0) {
                                display.brightness = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                display.brightness);
                            UiIpcSendMainDisplayBrightnessRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustMainDisplayBrightness){.brightness = (uint8_t)((float)display.brightness * 12.5f)});
                        } break;
                        case 4: {
                            display.contrast -= 1;
                            if (display.contrast < 0) {
                                display.contrast = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                display.contrast);
                            UiIpcSendMainDisplayContrastRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustMainDisplayContrast){.contrast = (uint8_t)((float)display.contrast * 12.5f)});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            display.pipPower.index = (display.pipPower.index + 1) % display.pipPower.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(display.pipPower.des[display.pipPower.index]));
                            UiIpcSendPipSwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustPipSwitch){.sw = !display.pipPower.index});
                        } break;
                        case 1: {
                            display.expPower.index = (display.expPower.index + 1) % display.expPower.count;
                            lv_label_set_text(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                                _(display.expPower.des[display.expPower.index]));
                            UiIpcSendExtendDisplaySwitchRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustExtendDisplaySwitch){.sw = !display.expPower.index});
                        } break;
                        case 2: {
                            // int curRatio = 0;
                            // display.zoom.index = (display.zoom.index + 1) % display.zoom.count;
                            // lv_label_set_text(
                            //     ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2),
                            //     _(display.zoom.des[display.zoom.index]));
                            // switch (display.zoom.index) {
                            //     case 0: curRatio = 1; break;
                            //     case 1: curRatio = 2; break;
                            //     case 2: curRatio = 4; break;
                            //     case 3: curRatio = 8; break;
                            //     default: break;
                            // }
                            // lv_label_set_text_fmt(ui_SL1, "X%d", curRatio);
                            UiIpcSendVideoZoomRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustVideoZoom){.direction = 1});
                        } break;
                        case 3: {
                            display.brightness += 1;
                            if (display.brightness > 8) {
                                display.brightness = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                display.brightness);
                            UiIpcSendMainDisplayBrightnessRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustMainDisplayBrightness){.brightness = (uint8_t)((float)display.brightness * 12.5f)});
                        } break;
                        case 4: {
                            display.contrast += 1;
                            if (display.contrast > 8) {
                                display.contrast = 0;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                display.contrast);
                            UiIpcSendMainDisplayContrastRequest(global_parameters.send_msg_queue_id, &(UiRequestAdjustMainDisplayContrast){.contrast = (uint8_t)((float)display.contrast * 12.5f)});
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I12);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }
                break;
            default: break;
        }
    }
}

void
ui_MenuContent_12(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 6;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("显示"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "displayitem1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("画中画"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                      _(display.pipPower.des[display.pipPower.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "displayitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("扩展"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                      _(display.expPower.des[display.expPower.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("放大倍率"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(display.zoom.des[display.zoom.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("亮度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), "%d", display.brightness);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "imagemodeiritem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("对比度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2), "%d", display.contrast);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_12_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 12;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I12, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeDisplay-2.png");
}

void
ui_MenuContent_13_event_cb(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index =
                        (menu_state.current_index - 1 + menu_state.current_items) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            holder.up.index = (holder.up.index - 1 + holder.up.count) % holder.up.count;
                            if (holder.up.index == 0) {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 1;
                                requestHolderRunStatus.ctrlType = 1;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            } else {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 1;
                                requestHolderRunStatus.ctrlType = 0;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            }
                            holder.up.index = (holder.up.index - 1 + holder.up.count) % holder.up.count;
                        } break;
                        case 1: {
                            holder.down.index = (holder.down.index - 1 + holder.down.count) % holder.down.count;
                            if (holder.down.index == 0) {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 1;
                                requestHolderRunStatus.ctrlType = 2;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            } else {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 1;
                                requestHolderRunStatus.ctrlType = 0;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            }
                            holder.down.index = (holder.down.index - 1 + holder.down.count) % holder.down.count;
                        } break;
                        case 2: {
                            holder.left.index = (holder.left.index - 1 + holder.left.count) % holder.left.count;
                            if (holder.left.index == 0) {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 0;
                                requestHolderRunStatus.ctrlType = 2;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            } else {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 0;
                                requestHolderRunStatus.ctrlType = 0;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            }
                            holder.left.index = (holder.left.index - 1 + holder.left.count) % holder.left.count;
                        } break;
                        case 3: {
                            holder.right.index = (holder.right.index - 1 + holder.right.count) % holder.right.count;
                            if (holder.right.index == 0) {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 0;
                                requestHolderRunStatus.ctrlType = 1;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            } else {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 0;
                                requestHolderRunStatus.ctrlType = 0;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            }
                            holder.right.index = (holder.right.index - 1 + holder.right.count) % holder.right.count;
                        } break;
                        case 4: {
                            holder.horizontal -= 1;
                            if (holder.horizontal < 1) {
                                holder.horizontal = 1;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                holder.horizontal);
                            UiRequestPanTiltSpeedControl requestHolderSpeedStatus;
                            requestHolderSpeedStatus.direction = 0;
                            requestHolderSpeedStatus.ctrlType = holder.horizontal * 13 - 1;
                            UiIpcSendPanTiltSpeedControlRequest(global_parameters.send_msg_queue_id, &requestHolderSpeedStatus);
                            LV_LOG_USER("horizontal speed = %d", requestHolderSpeedStatus.ctrlType);
                        } break;
                        case 5: {
                            holder.vertical -= 1;
                            if (holder.vertical < 1) {
                                holder.vertical = 1;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                holder.vertical);
                            UiRequestPanTiltSpeedControl requestHolderSpeedStatus;
                            requestHolderSpeedStatus.direction = 1;
                            requestHolderSpeedStatus.ctrlType = holder.vertical * 13 - 1;
                            UiIpcSendPanTiltSpeedControlRequest(global_parameters.send_msg_queue_id, &requestHolderSpeedStatus);
                            LV_LOG_USER("vertical speed = %d", requestHolderSpeedStatus.ctrlType);
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    menu_state.current_index = (menu_state.current_index + 1) % menu_state.current_items;
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                } else {
                    switch (menu_state.current_index) {
                        case 0: {
                            holder.up.index = (holder.up.index - 1 + holder.up.count) % holder.up.count;
                            if (holder.up.index == 0) {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 1;
                                requestHolderRunStatus.ctrlType = 1;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            } else {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 1;
                                requestHolderRunStatus.ctrlType = 0;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            }
                            holder.up.index = (holder.up.index - 1 + holder.up.count) % holder.up.count;
                        } break;
                        case 1: {
                            holder.down.index = (holder.down.index - 1 + holder.down.count) % holder.down.count;
                            if (holder.down.index == 0) {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 1;
                                requestHolderRunStatus.ctrlType = 2;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            } else {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 1;
                                requestHolderRunStatus.ctrlType = 0;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            }
                            holder.down.index = (holder.down.index - 1 + holder.down.count) % holder.down.count;
                        } break;
                        case 2: {
                            holder.left.index = (holder.left.index - 1 + holder.left.count) % holder.left.count;
                            if (holder.left.index == 0) {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 0;
                                requestHolderRunStatus.ctrlType = 2;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            } else {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 0;
                                requestHolderRunStatus.ctrlType = 0;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            }
                            holder.left.index = (holder.left.index - 1 + holder.left.count) % holder.left.count;
                        } break;
                        case 3: {
                            holder.right.index = (holder.right.index - 1 + holder.right.count) % holder.right.count;
                            if (holder.right.index == 0) {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 0;
                                requestHolderRunStatus.ctrlType = 1;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            } else {
                                UiRequestPanTiltMoveControl requestHolderRunStatus;
                                requestHolderRunStatus.direction = 0;
                                requestHolderRunStatus.ctrlType = 0;
                                UiIpcSendPanTiltMoveControlRequest(global_parameters.send_msg_queue_id, &requestHolderRunStatus);
                            }
                            holder.right.index = (holder.right.index - 1 + holder.right.count) % holder.right.count;
                        } break;
                        case 4: {
                            holder.horizontal += 1;
                            if (holder.horizontal > 8) {
                                holder.horizontal = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                holder.horizontal);
                            UiRequestPanTiltSpeedControl requestHolderSpeedStatus;
                            requestHolderSpeedStatus.direction = 0;
                            requestHolderSpeedStatus.ctrlType = holder.horizontal * 13 - 1;
                            UiIpcSendPanTiltSpeedControlRequest(global_parameters.send_msg_queue_id, &requestHolderSpeedStatus);
                            LV_LOG_USER("horizontal speed = %d", requestHolderSpeedStatus.ctrlType);
                        } break;
                        case 5: {
                            holder.vertical += 1;
                            if (holder.vertical > 8) {
                                holder.vertical = 8;
                            }
                            lv_label_set_text_fmt(
                                ui_comp_get_child(ui_MCP2P[menu_state.current_index], UI_COMP_MCITEM_MCP2P1L2), "%d",
                                holder.vertical);
                            UiRequestPanTiltSpeedControl requestHolderSpeedStatus;
                            requestHolderSpeedStatus.direction = 1;
                            requestHolderSpeedStatus.ctrlType = holder.vertical * 13 - 1;
                            UiIpcSendPanTiltSpeedControlRequest(global_parameters.send_msg_queue_id, &requestHolderSpeedStatus);
                            LV_LOG_USER("vertical speed = %d", requestHolderSpeedStatus.ctrlType);
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (menu_state.current_item_state == NAVIGATION_STATE) {
                    if (menu_state.current_index == menu_state.current_items - 1) {
                        lv_obj_set_hidden(ui_MenuContent, true);
                        lv_group_remove_all_objs(keypad_group);
                        for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                            lv_group_add_obj(keypad_group, ui_MP1I[i]);
                        }
                        lv_group_focus_obj(ui_MP1I13);
                        menu_state.current_menu_state = 0;
                    } else {
                        menu_state.current_item_state = SELECT_STATE;
                        lv_group_remove_all_objs(keypad_group);
                        lv_group_add_obj(keypad_group, ui_MCP2P[menu_state.current_index]);
                        set_selected_item_style(ui_MCP2P[menu_state.current_index]);
                    }
                } else {
                    menu_state.current_item_state = NAVIGATION_STATE;
                    lv_group_remove_all_objs(keypad_group);
                    for (int i = 0; i < (int)menu_state.current_items; i++) {
                        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
                    }
                    lv_group_focus_obj(ui_MCP2P[menu_state.current_index]);
                    set_navigation_item_style(ui_MCP2P[menu_state.current_index]);
                }
                break;
            default: break;
        }
    }
}

void
ui_MenuContent_13(void) {
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_delete(ui_MCP2P[i]);
    }
    menu_state.current_items = 7;
    for (int i = 0; i < (int)menu_state.current_items; i++) {
        ui_MCP2P[i] = ui_MCITEM_create(ui_MCP2);
    }

    lv_label_set_text(ui_MCP1L1, _("云台"));

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "holderitem1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L1), _("上"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2), _(holder.up.des[holder.up.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "holderitem2.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L1), _("下"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2), _(holder.down.des[holder.down.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "holderitem3.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L1), _("左"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), _(holder.left.des[holder.left.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "holderitem4.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L1), _("右"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2), _(holder.right.des[holder.right.index]));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "holderitem5.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L1), _("水平速度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1L2), "%d", holder.horizontal);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[4], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "holderitem6.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L1), _("垂直速度"));
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1I2), IMAGES_PATH "menuitemleft-1.png");
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1L2), "%d", holder.vertical);
    lv_image_set_src(ui_comp_get_child(ui_MCP2P[5], UI_COMP_MCITEM_MCP2P1I3), IMAGES_PATH "menuitemright-1.png");

    lv_image_set_src(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1I1), IMAGES_PATH "menuitenback1.png");
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L1), _("返回"));
    lv_label_set_text(ui_comp_get_child(ui_MCP2P[6], UI_COMP_MCITEM_MCP2P1L2), _(""));

    lv_obj_update_layout(ui_MenuContent);
    lv_obj_set_hidden(ui_MenuContent, false);
    lv_group_remove_all_objs(keypad_group);

    for (int i = 0; i < (int)menu_state.current_items; i++) {
        lv_obj_add_event_cb(ui_MCP2P[i], ui_MenuContent_13_event_cb, LV_EVENT_ALL, NULL);
        lv_obj_set_width(ui_MCP2P[i], lv_obj_get_width(ui_MenuContent));
        lv_group_add_obj(keypad_group, ui_MCP2P[i]);
    }
    lv_obj_set_width(ui_MCP1, lv_obj_get_width(ui_MenuContent));
    menu_state.current_index = 0;
    menu_state.current_menu_state = 13;
    menu_state.current_item_state = NAVIGATION_STATE;
    _ui_image_set_property(ui_MP1I13, _UI_IMAGE_PROPERTY_IMAGE, IMAGES_PATH "modeholder-2.png");
}

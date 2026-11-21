#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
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


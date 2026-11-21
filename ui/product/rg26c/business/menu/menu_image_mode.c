#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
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


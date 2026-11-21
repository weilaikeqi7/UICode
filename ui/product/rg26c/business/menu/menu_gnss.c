#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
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


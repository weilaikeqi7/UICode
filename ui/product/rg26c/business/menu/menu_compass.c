#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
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


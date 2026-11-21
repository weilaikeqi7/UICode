#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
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


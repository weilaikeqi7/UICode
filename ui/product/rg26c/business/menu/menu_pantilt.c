#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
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

#include <stdio.h>

#include "ui_MenuContent.h"
#include "menu_internal.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"

#include "msgNotify.h"
#include "ui_Hint.h"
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


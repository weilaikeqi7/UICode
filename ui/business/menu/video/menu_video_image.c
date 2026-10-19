//
// Created by jinxing on 2026/1/8.
//

#include "reticle_feature.h"
#include "menu_event_registry.h"
#include "menu_event_internal.h"
#include <string.h>
#include "ui_ipc_request_sender.h"
#include "reticle_model.h"

void ui_event_top_row_image_mode(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_page1_title, "Image Mode");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
            show_menu_page1_item2();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page1();
            break;
        default:
            break;
        }
    }
}

void ui_event_lrf_switch(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestRangeFinderOperate range_finder_operation;

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_page2_title, "Switch");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED)) {
                range_finder_operation.sw = OFF;
                range_finder_operation.rangeSwitch = -1;
                UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &range_finder_operation);
            } else {
                range_finder_operation.sw = ON;
                range_finder_operation.rangeSwitch = -1;
                UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &range_finder_operation);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page1_item1();
            break;
        default:
            break;
        }
    }
}

void ui_event_lrf_single_measure(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_page2_title, "Single Measure");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            if(UI_STATE_RANGEFINDER_ON == ON) {
                UiRequestAdjustRangeFrequency range_frequency;
                UiRequestAdjustRangeDuration range_duration;
                UiRequestRangeFinderOperate range_finder_operation;
                range_frequency.freq = 0;
                range_duration.duration = 0;
                range_finder_operation.sw = -1;
                range_finder_operation.rangeSwitch = 1;
                UiIpcSendRangeFrequencyRequest(global_parameters.send_msg_queue_id, &range_frequency);
                UiIpcSendAdjustRangeDurationRequest(global_parameters.send_msg_queue_id, &range_duration);
                UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &range_finder_operation);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page1_item1();
            break;
        default:
            break;
        }
    }
}

void ui_event_lrf_continuous_measure(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestRangeFinderOperate range_finder_operation;

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_page2_title, "Continuous Measure");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            if(UI_STATE_RANGEFINDER_ON == ON) {
                UiRequestAdjustRangeFrequency range_frequency;
                UiRequestAdjustRangeDuration range_duration;
                if(lv_obj_has_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED)) {
                    lv_obj_set_state(
                        ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH),
                        LV_STATE_CHECKED,
                        false);
                    lv_obj_send_event(
                        ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH),
                        LV_EVENT_VALUE_CHANGED,
                        NULL);
                    range_finder_operation.sw = -1;
                    range_finder_operation.rangeSwitch = 0;
                    UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &range_finder_operation);
                } else {
                    lv_obj_set_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED, true);
                    lv_obj_send_event(
                        ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH),
                        LV_EVENT_VALUE_CHANGED,
                        NULL);
                    range_frequency.freq = 1;
                    range_duration.duration = -1;
                    UiIpcSendRangeFrequencyRequest(global_parameters.send_msg_queue_id, &range_frequency);
                    UiIpcSendAdjustRangeDurationRequest(global_parameters.send_msg_queue_id, &range_duration);
                    range_finder_operation.sw = -1;
                    range_finder_operation.rangeSwitch = 1;
                    UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &range_finder_operation);
                }
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page1_item1();
            break;
        default:
            break;
        }
    }
}

//
// Created by jinxing on 2026/1/8.
//

#include "menu/menu_view_port.h"
#include "menu/menu_nav.h"
#include "menu/video/menu_video_events.h"
#include "ui/core/app_state.h"
#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"
#include <string.h>

void ui_event_top_row_image_mode(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Image Mode");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
            menu_show_image_mode_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page1();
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
        menu_view_page2_title_set("Switch");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(menu_view_row_switch(obj), LV_STATE_CHECKED)) {
                range_finder_operation.sw = MENU_OFF;
                range_finder_operation.rangeSwitch = -1;
                UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &range_finder_operation);
            } else {
                range_finder_operation.sw = MENU_ON;
                range_finder_operation.rangeSwitch = -1;
                UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &range_finder_operation);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_lrf_submenu();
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
        menu_view_page2_title_set("Single Measure");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            if(g_app.video.rangefinder_on == MENU_ON) {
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
            menu_hide_lrf_submenu();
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
        menu_view_page2_title_set("Continuous Measure");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_next();
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                menu_view_focus_prev();
            }
            break;
        case LV_KEY_ENTER:
            if(g_app.video.rangefinder_on == MENU_ON) {
                UiRequestAdjustRangeFrequency range_frequency;
                UiRequestAdjustRangeDuration range_duration;
                if(lv_obj_has_state(menu_view_row_switch(obj), LV_STATE_CHECKED)) {
                    lv_obj_set_state(
                        menu_view_row_switch(obj),
                        LV_STATE_CHECKED,
                        false);
                    lv_obj_send_event(
                        menu_view_row_switch(obj),
                        LV_EVENT_VALUE_CHANGED,
                        NULL);
                    range_finder_operation.sw = -1;
                    range_finder_operation.rangeSwitch = 0;
                    UiIpcSendRangeFinderOperateRequest(global_parameters.send_msg_queue_id, &range_finder_operation);
                } else {
                    lv_obj_set_state(menu_view_row_switch(obj), LV_STATE_CHECKED, true);
                    lv_obj_send_event(
                        menu_view_row_switch(obj),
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
            menu_hide_lrf_submenu();
            break;
        default:
            break;
        }
    }
}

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


void ui_event_top_row_wifi(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestAdjustWifiSwitch wifi_switch;

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Wi-Fi");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_ENTER:
            if(lv_obj_has_state(menu_view_row_switch(obj), LV_STATE_CHECKED)) {
                wifi_switch.sw = MENU_OFF;
                UiIpcSendWifiSwitchRequest(global_parameters.send_msg_queue_id, &wifi_switch);
            } else {
                wifi_switch.sw = MENU_ON;
                UiIpcSendWifiSwitchRequest(global_parameters.send_msg_queue_id, &wifi_switch);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page2();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_bluetooth(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestAdjustBluetoothSwitch bluetooth_switch;

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Bluetooth");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_ENTER:
            if(lv_obj_has_state(menu_view_row_switch(obj), LV_STATE_CHECKED)) {
                bluetooth_switch.sw = MENU_OFF;
                UiIpcSendBluetoothSwitchRequest(global_parameters.send_msg_queue_id, &bluetooth_switch);
            } else {
                bluetooth_switch.sw = MENU_ON;
                UiIpcSendBluetoothSwitchRequest(global_parameters.send_msg_queue_id, &bluetooth_switch);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page2();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_tilt(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Tilt");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_ENTER:
            if(lv_obj_has_state(menu_view_row_switch(obj), LV_STATE_CHECKED)) {
                lv_obj_set_state(menu_view_row_switch(obj), LV_STATE_CHECKED, false);
                lv_obj_send_event(
                    menu_view_row_switch(obj),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                menu_view_attitude_show(MENU_ATTITUDE_ROLL, true);
                menu_view_attitude_show(MENU_ATTITUDE_PITCH, true);
                g_app.video.tilt = MENU_OFF;
            } else {
                lv_obj_set_state(menu_view_row_switch(obj), LV_STATE_CHECKED, true);
                lv_obj_send_event(
                    menu_view_row_switch(obj),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                if(menu_view_page1_title_hidden() == true) {
                    menu_view_attitude_show(MENU_ATTITUDE_ROLL, false);
                }
                menu_view_attitude_show(MENU_ATTITUDE_PITCH, false);
                g_app.video.tilt = MENU_ON;
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page2();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_compass(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Compass");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_ENTER:
            if(lv_obj_has_state(menu_view_row_switch(obj), LV_STATE_CHECKED)) {
                lv_obj_set_state(menu_view_row_switch(obj), LV_STATE_CHECKED, false);
                lv_obj_send_event(
                    menu_view_row_switch(obj),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                menu_view_attitude_show(MENU_ATTITUDE_YAW, true);
                g_app.video.compass = MENU_OFF;
            } else {
                lv_obj_set_state(menu_view_row_switch(obj), LV_STATE_CHECKED, true);
                lv_obj_send_event(
                    menu_view_row_switch(obj),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                menu_view_attitude_show(MENU_ATTITUDE_YAW, false);
                g_app.video.compass = MENU_ON;
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page2();
            break;
        default:
            break;
        }
    }
}

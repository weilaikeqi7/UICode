//
// Created by jinxing on 2026/1/8.
//

#include "reticle_feature.h"
#include "menu_event_registry.h"
#include "menu_event_internal.h"
#include <string.h>
#include "ui_ipc_request_sender.h"
#include "reticle_model.h"


void ui_event_rowwifi(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestAdjustWifiSwitch wifi_switch;

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_lbltitle, "Wi-Fi");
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
                lv_obj_set_hidden(ui_contpage2, true);
                lv_obj_set_hidden(ui_lbltitle, true);
                show_menu_page1();
                ui_focus_group_focus(ui_rowpip);
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED)) {
                wifi_switch.sw = OFF;
                UiIpcSendWifiSwitchRequest(global_parameters.sendMsgQueId, &wifi_switch);
            } else {
                wifi_switch.sw = ON;
                UiIpcSendWifiSwitchRequest(global_parameters.sendMsgQueId, &wifi_switch);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page2();
            break;
        default:
            break;
        }
    }
}

void ui_event_rowtilt(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_lbltitle, "Tilt");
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
                lv_obj_set_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED, false);
                lv_obj_send_event(
                    ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                lv_obj_set_hidden(ui_controll, true);
                lv_obj_set_hidden(ui_contpitch, true);
                g_tilt = OFF;
            } else {
                lv_obj_set_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED, true);
                lv_obj_send_event(
                    ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                if(lv_obj_is_hidden(ui_lbltitle) == true) {
                    lv_obj_set_hidden(ui_controll, false);
                }
                lv_obj_set_hidden(ui_contpitch, false);
                g_tilt = ON;
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page2();
            break;
        default:
            break;
        }
    }
}

void ui_event_rowcompass(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_lbltitle, "Compass");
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
                lv_obj_set_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED, false);
                lv_obj_send_event(
                    ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                lv_obj_set_hidden(ui_contyaw, true);
                g_compass = OFF;
            } else {
                lv_obj_set_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED, true);
                lv_obj_send_event(
                    ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                lv_obj_set_hidden(ui_contyaw, false);
                g_compass = ON;
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page2();
            break;
        default:
            break;
        }
    }
}

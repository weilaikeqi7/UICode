//
// Created by jinxing on 2026/1/8.
//

#include "menu/menu_view_port.h"
#include "menu/menu_nav.h"
#include "menu/video/menu_video_events.h"
#include "ui/core/app_state.h"
#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"
#include <stdlib.h>
#include <string.h>

void ui_event_top_row_compass_calib(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Compass Calibration");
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
            menu_show_compass_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page3();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_bad_pixel(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Dead Pixel Repair");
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
            /* 进入第二层：Bad Pixel Repair / Hot Pixel Repair / Return */
            menu_show_bad_pixel_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page3();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_status_bar(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Status Bar");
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
                menu_view_status_bar_show(true);
            } else {
                lv_obj_set_state(menu_view_row_switch(obj), LV_STATE_CHECKED, true);
                lv_obj_send_event(
                    menu_view_row_switch(obj),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                menu_view_status_bar_show(false);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page3();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_playback(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Playback");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }
    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_ENTER:
            menu_view_playback_enter();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page3();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_settings(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Setting");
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
            menu_show_settings_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page3();
            break;
        default:
            break;
        }
    }
}

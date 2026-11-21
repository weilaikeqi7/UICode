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

static UiRequestAdjustInfraredPseudoColor infrared_pseudo_color;

void ui_event_top_row_brightness(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestAdjustInfraredBrightness infrared_brightness;
    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Brightness");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            g_app.ui.brightness += 1;
            if(g_app.ui.brightness > 10) {
                g_app.ui.brightness = 0;
            }
            lv_label_set_text_fmt(
                menu_view_row_label(menu_view_row(MENU_ROW_BRIGHTNESS)),
                "%d",
                g_app.ui.brightness);
            infrared_brightness.brightness = (uint8_t)(g_app.ui.brightness * 10);
            UiIpcSendInfraredBrightnessRequest(global_parameters.send_msg_queue_id, &infrared_brightness);
            break;
        case LV_KEY_DOWN:
            g_app.ui.brightness -= 1;
            if(g_app.ui.brightness < 0) {
                g_app.ui.brightness = 10;
            }
            lv_label_set_text_fmt(
                menu_view_row_label(menu_view_row(MENU_ROW_BRIGHTNESS)),
                "%d",
                g_app.ui.brightness);
            infrared_brightness.brightness = (uint8_t)(g_app.ui.brightness * 10);
            UiIpcSendInfraredBrightnessRequest(global_parameters.send_msg_queue_id, &infrared_brightness);
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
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

void ui_event_top_row_contrast(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestAdjustInfraredContrast infrared_contrast;

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Contrast");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            g_app.ui.contrast += 1;
            if(g_app.ui.contrast > 10) {
                g_app.ui.contrast = 0;
            }
            lv_label_set_text_fmt(
                menu_view_row_label(menu_view_row(MENU_ROW_CONTRAST)),
                "%d",
                g_app.ui.contrast);
            infrared_contrast.contrast = (uint8_t)(g_app.ui.contrast * 10);
            UiIpcSendInfraredContrastRequest(global_parameters.send_msg_queue_id, &infrared_contrast);
            break;
        case LV_KEY_DOWN:
            g_app.ui.contrast -= 1;
            if(g_app.ui.contrast < 0) {
                g_app.ui.contrast = 10;
            }
            lv_label_set_text_fmt(
                menu_view_row_label(menu_view_row(MENU_ROW_CONTRAST)),
                "%d",
                g_app.ui.contrast);
            infrared_contrast.contrast = (uint8_t)(g_app.ui.contrast * 10);
            UiIpcSendInfraredContrastRequest(global_parameters.send_msg_queue_id, &infrared_contrast);
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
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

void ui_event_top_row_sharpness(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestInfraredEnhanceImage infrared_enhance_image;

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Sharpness");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            g_app.ui.sharpness += 1;
            if(g_app.ui.sharpness > 10) {
                g_app.ui.sharpness = 0;
            }
            lv_label_set_text_fmt(
                menu_view_row_label(menu_view_row(MENU_ROW_SHARPNESS)),
                "%d",
                g_app.ui.sharpness);
            infrared_enhance_image.strength = (uint8_t)(g_app.ui.sharpness * 10);
            UiIpcSendInfraredEnhanceImageRequest(global_parameters.send_msg_queue_id, &infrared_enhance_image);
            break;
        case LV_KEY_DOWN:
            g_app.ui.sharpness -= 1;
            if(g_app.ui.sharpness < 0) {
                g_app.ui.sharpness = 10;
            }
            lv_label_set_text_fmt(
                menu_view_row_label(menu_view_row(MENU_ROW_SHARPNESS)),
                "%d",
                g_app.ui.sharpness);
            infrared_enhance_image.strength = (uint8_t)(g_app.ui.sharpness * 10);
            UiIpcSendInfraredEnhanceImageRequest(global_parameters.send_msg_queue_id, &infrared_enhance_image);
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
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

void ui_event_top_row_extend(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("Extend");
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_ENTER: {
            ROE_U8 next_on =
                lv_obj_has_state(menu_view_row_switch(obj), LV_STATE_CHECKED) ? 0 : 1;
            UiRequestAdjustExtendDisplaySwitch sw;
            menu_view_row_set_checked(obj, next_on);
            sw.sw = next_on;
            UiIpcSendExtendDisplaySwitchRequest(global_parameters.send_msg_queue_id, &sw);
            break;
        }
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page1();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_pip(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestAdjustPipSwitch pip_switch;
    if(event_code == LV_EVENT_FOCUSED) {
        menu_view_page1_title_set("PIP");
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
                pip_switch.sw = 0;
                UiIpcSendPipSwitchRequest(global_parameters.send_msg_queue_id, &pip_switch);
            } else {
                lv_obj_set_state(menu_view_row_switch(obj), LV_STATE_CHECKED, true);
                lv_obj_send_event(
                    menu_view_row_switch(obj),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                pip_switch.sw = 1;
                UiIpcSendPipSwitchRequest(global_parameters.send_msg_queue_id, &pip_switch);
            }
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

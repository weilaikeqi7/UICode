//
// Created by jinxing on 2026/1/8.
//

#include "reticle_feature.h"
#include "menu_event_registry.h"
#include "menu_event_internal.h"
#include <string.h>
#include "ui_ipc_request_sender.h"
#include "menu_user_settings_internal.h"
#include "reticle_model.h"

static UiRequestAdjustInfraredPseudoColor infrared_pseudo_color;

void ui_event_top_row_brightness(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestAdjustInfraredBrightness infrared_brightness;
    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_page1_title, "Brightness");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            } else {
                UI_STATE_BRIGHTNESS += 1;
                if(UI_STATE_BRIGHTNESS > 10) {
                    UI_STATE_BRIGHTNESS = 0;
                }
                lv_label_set_text_fmt(
                    ui_comp_get_child(ui_rowbrightness, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                    "%d",
                    UI_STATE_BRIGHTNESS);
                infrared_brightness.brightness = (uint8_t)(UI_STATE_BRIGHTNESS * 10);
                UiIpcSendInfraredBrightnessRequest(global_parameters.send_msg_queue_id, &infrared_brightness);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_BRIGHTNESS -= 1;
                if(UI_STATE_BRIGHTNESS < 0) {
                    UI_STATE_BRIGHTNESS = 10;
                }
                lv_label_set_text_fmt(
                    ui_comp_get_child(ui_rowbrightness, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                    "%d",
                    UI_STATE_BRIGHTNESS);
                infrared_brightness.brightness = (uint8_t)(UI_STATE_BRIGHTNESS * 10);
                UiIpcSendInfraredBrightnessRequest(global_parameters.send_msg_queue_id, &infrared_brightness);
            }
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
            hidden_menu_page1();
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
        lv_label_set_text(ui_menu_page1_title, "Contrast");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            } else {
                UI_STATE_CONTRAST += 1;
                if(UI_STATE_CONTRAST > 10) {
                    UI_STATE_CONTRAST = 0;
                }
                lv_label_set_text_fmt(
                    ui_comp_get_child(ui_rowcontrast, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                    "%d",
                    UI_STATE_CONTRAST);
                infrared_contrast.contrast = (uint8_t)(UI_STATE_CONTRAST * 10);
                UiIpcSendInfraredContrastRequest(global_parameters.send_msg_queue_id, &infrared_contrast);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_CONTRAST -= 1;
                if(UI_STATE_CONTRAST < 0) {
                    UI_STATE_CONTRAST = 10;
                }
                lv_label_set_text_fmt(
                    ui_comp_get_child(ui_rowcontrast, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                    "%d",
                    UI_STATE_CONTRAST);
                infrared_contrast.contrast = (uint8_t)(UI_STATE_CONTRAST * 10);
                UiIpcSendInfraredContrastRequest(global_parameters.send_msg_queue_id, &infrared_contrast);
            }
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
            hidden_menu_page1();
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
        lv_label_set_text(ui_menu_page1_title, "Sharpness");
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            } else {
                UI_STATE_SHARPNESS += 1;
                if(UI_STATE_SHARPNESS > 10) {
                    UI_STATE_SHARPNESS = 0;
                }
                lv_label_set_text_fmt(
                    ui_comp_get_child(ui_rowsharpness, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                    "%d",
                    UI_STATE_SHARPNESS);
                infrared_enhance_image.strength = (uint8_t)(UI_STATE_SHARPNESS * 10);
                UiIpcSendInfraredEnhanceImageRequest(global_parameters.send_msg_queue_id, &infrared_enhance_image);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_SHARPNESS -= 1;
                if(UI_STATE_SHARPNESS < 0) {
                    UI_STATE_SHARPNESS = 10;
                }
                lv_label_set_text_fmt(
                    ui_comp_get_child(ui_rowsharpness, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                    "%d",
                    UI_STATE_SHARPNESS);
                infrared_enhance_image.strength = (uint8_t)(UI_STATE_SHARPNESS * 10);
                UiIpcSendInfraredEnhanceImageRequest(global_parameters.send_msg_queue_id, &infrared_enhance_image);
            }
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
            hidden_menu_page1();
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
        lv_label_set_text(ui_menu_page1_title, "Extend");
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
        case LV_KEY_ENTER: {
            ROE_U8 next_on =
                lv_obj_has_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED) ? 0 : 1;
            UiRequestAdjustExtendDisplaySwitch sw;
            ui_rowswitch_set_checked(obj, next_on);
            sw.sw = next_on;
            UiIpcSendExtendDisplaySwitchRequest(global_parameters.send_msg_queue_id, &sw);
            break;
        }
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page1();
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
        lv_label_set_text(ui_menu_page1_title, "PIP");
    }
    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_hidden(ui_menu_page1_window1, true);
                lv_obj_set_hidden(ui_menu_page1_title, true);
                show_menu_page2();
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
                pip_switch.sw = 0;
                UiIpcSendPipSwitchRequest(global_parameters.send_msg_queue_id, &pip_switch);
            } else {
                lv_obj_set_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED, true);
                lv_obj_send_event(
                    ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH),
                    LV_EVENT_VALUE_CHANGED,
                    NULL);
                pip_switch.sw = 1;
                UiIpcSendPipSwitchRequest(global_parameters.send_msg_queue_id, &pip_switch);
            }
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

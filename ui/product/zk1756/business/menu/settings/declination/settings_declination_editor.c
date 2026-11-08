//
// Created by jinxing on 2026/1/8.
//

#include "event_registry.h"
#include "event_internal.h"
#include "request_sender.h"
#include "reticle_model.h"
#include "event_bind.h"

#include "ui/core/language_manager.h"

void ui_event_number_input_ok(lv_event_t * e)
{
    UiRequestSetCompassDeclination set_compass_declination;
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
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
            menu_hide_declination_editor();
            int integer = UI_STATE_DECLINATION.deg_hundreds * 100 + UI_STATE_DECLINATION.deg_tens * 10 + UI_STATE_DECLINATION.deg_ones;
            int frac = UI_STATE_DECLINATION.frac_tenths * 10 + UI_STATE_DECLINATION.frac_hundredths;
            float value = (float)integer + (float)frac / 100.0f;
            if(UI_STATE_DECLINATION.sign == '-') {
                value = -value;
            }
            if(UI_STATE_DECLINATION.deg_hundreds == 0 && UI_STATE_DECLINATION.deg_tens == 0 && UI_STATE_DECLINATION.deg_ones == 0 && UI_STATE_DECLINATION.frac_tenths == 0 && UI_STATE_DECLINATION.frac_hundredths ==
               0) {
                value = 0.00f;
            }
            UI_STATE_DECLINATION.value_deg = value;
            set_compass_declination.declination = UI_STATE_DECLINATION.value_deg;
            UiIpcSendSetCompassDeclinationRequest(global_parameters.send_msg_queue_id, &set_compass_declination);
            UiIpcSendSaveCompassConfigRequest(global_parameters.send_msg_queue_id);
            break;
        case LV_KEY_ESC:
            menu_hide_declination_editor();
            restore_declination();
            break;
        default:
            break;
        }
    }
}

void ui_event_number_input_cancel(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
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
            menu_hide_declination_editor();
            restore_declination();
            break;
        case LV_KEY_ESC:
            menu_hide_declination_editor();
            restore_declination();
            break;
        default:
            break;
        }
    }
}

void ui_event_settings_date(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_settings_title, "Date");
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
            menu_show_date_editor();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_settings_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_settings_time(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_settings_title, "Time");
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
            menu_show_time_editor();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_settings_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_settings_language(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);
    UiRequestSaveLanguageConfig save_language_config;

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_settings_title, "Langauge");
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
                UI_STATE_LANGUAGE.index = (UI_STATE_LANGUAGE.index + 1) % UI_STATE_LANGUAGE.count;
                lv_label_set_text(ui_comp_get_child(obj, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                                  UI_STATE_LANGUAGE.labels[UI_STATE_LANGUAGE.index]);
                save_language_config.langType = UI_STATE_LANGUAGE.index;
                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &save_language_config);
                /* 载入新语言包并立刻重译界面（LVGL 不会自动热更新标签）。 */
                if(LanguageManager_Load(UI_STATE_LANGUAGE.index) == 0) {
                    LanguageManager_Relocalize();
                }
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_LANGUAGE.index = (UI_STATE_LANGUAGE.index - 1 + UI_STATE_LANGUAGE.count) % UI_STATE_LANGUAGE.count;
                lv_label_set_text(ui_comp_get_child(obj, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                                  UI_STATE_LANGUAGE.labels[UI_STATE_LANGUAGE.index]);
                save_language_config.langType = UI_STATE_LANGUAGE.index;
                UiIpcSendSaveLanguageConfigRequest(global_parameters.send_msg_queue_id, &save_language_config);
                /* 载入新语言包并立刻重译界面（LVGL 不会自动热更新标签）。 */
                if(LanguageManager_Load(UI_STATE_LANGUAGE.index) == 0) {
                    LanguageManager_Relocalize();
                }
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
            menu_hide_settings_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_settings_factory_reset(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_settings_title, "Factory Reset");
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
            menu_show_factory_reset_dialog();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_settings_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_settings_system_info(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_settings_title, "System Info");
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
            UiIpcSendGetAppVersionRequest(global_parameters.send_msg_queue_id);
            UiIpcSendGetWifiInfoRequest(global_parameters.send_msg_queue_id);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_settings_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_settings_format_sd(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        lv_label_set_text(ui_menu_settings_title, "Formatting SD");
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
            menu_show_format_sd_dialog();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_settings_submenu();
            break;
        default:
            break;
        }
    }
}

/* ============================ 事件自注册 ============================ */

void number_input_bind_events(void)
{
    static const lv_event_cb_t digit_handlers[] = {
        ui_event_number_input_digit1,
        ui_event_number_input_digit2,
        ui_event_number_input_digit3,
        ui_event_number_input_digit4,
        ui_event_number_input_digit5,
        ui_event_number_input_digit6,
    };
    lv_obj_t * const digits[] = {
        ui_number_digit1,
        ui_number_digit2,
        ui_number_digit3,
        ui_number_digit4,
        ui_number_digit5,
        ui_number_digit6,
    };

    for(uint32_t i = 0; i < sizeof(digits) / sizeof(digits[0]); i++) {
        if(digits[i] == NULL) continue;
        lv_obj_add_event_cb(ui_comp_get_child(digits[i], UI_COMP_NUM_PANELNUM),
                            digit_handlers[i],
                            LV_EVENT_ALL,
                            digits[i]);
    }

    if(ui_number_input_ok != NULL) {
        lv_obj_add_event_cb(ui_number_input_ok, ui_event_number_input_ok, LV_EVENT_ALL, ui_number_input_ok);
    }
    if(ui_number_input_cancel != NULL) {
        lv_obj_add_event_cb(ui_number_input_cancel, ui_event_number_input_cancel, LV_EVENT_ALL, ui_number_input_cancel);
    }
}

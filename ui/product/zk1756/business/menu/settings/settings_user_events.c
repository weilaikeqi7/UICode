//
// Created by jinxing on 2026/1/8.
//

#include "event_registry.h"
#include "event_internal.h"
#include "request_sender.h"
#include "reticle_model.h"

#include "user_settings_internal.h"
#include "ui/core/language_manager.h"

void ui_event_lrf_unit(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        ui_app_set_title(ui_menu_page2_title, "Unit");
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            } else {
                UI_STATE_DISTANCE_UNIT.index = (UI_STATE_DISTANCE_UNIT.index + 1) % UI_STATE_DISTANCE_UNIT.count;
                UI_STATE_USER_COMMON.distanceUnit = (ROE_U8)UI_STATE_DISTANCE_UNIT.index;

                lv_label_set_text(ui_comp_get_child(ui_lrf_row_unit, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                                  UI_STATE_DISTANCE_UNIT.labels[UI_STATE_DISTANCE_UNIT.index]);
                switch_distance_label_unit(ui_range_readout_label, (target_unit_t)UI_STATE_DISTANCE_UNIT.index);
                switch_distance_label_unit(ui_temp_distance_label, (target_unit_t)UI_STATE_DISTANCE_UNIT.index);
                send_user_common_config_partial(-1, -1, -1, (ROE_S8)UI_STATE_USER_COMMON.distanceUnit, 1);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_DISTANCE_UNIT.index = (UI_STATE_DISTANCE_UNIT.index - 1 + UI_STATE_DISTANCE_UNIT.count) % UI_STATE_DISTANCE_UNIT.count;
                UI_STATE_USER_COMMON.distanceUnit = (ROE_U8)UI_STATE_DISTANCE_UNIT.index;

                lv_label_set_text(ui_comp_get_child(ui_lrf_row_unit, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                                  UI_STATE_DISTANCE_UNIT.labels[UI_STATE_DISTANCE_UNIT.index]);
                switch_distance_label_unit(ui_range_readout_label, (target_unit_t)UI_STATE_DISTANCE_UNIT.index);
                switch_distance_label_unit(ui_temp_distance_label, (target_unit_t)UI_STATE_DISTANCE_UNIT.index);
                send_user_common_config_partial(-1, -1, -1, (ROE_S8)UI_STATE_USER_COMMON.distanceUnit, 1);
            }
            break;
        case LV_KEY_ENTER:
            lv_obj_set_state(obj, LV_STATE_USER_1, !lv_obj_has_state(obj, LV_STATE_USER_1));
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

void ui_event_top_row_microphone(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        ui_app_set_title(ui_menu_page1_title, "Microphone");
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_ENTER: {
            ROE_U8 next_on =
                lv_obj_has_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED) ? 0 : 1;
            send_user_media_config_partial(-1, -1, -1, -1, (ROE_S8)next_on, 1);
            break;
        }
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page2();
            break;
        default:
            break;
        }
    }
}

void ui_event_top_row_rav(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        ui_app_set_title(ui_menu_page1_title, "RAV Recording");
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_ENTER: {
            ROE_U8 next_on =
                lv_obj_has_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED) ? 0 : 1;
            send_user_media_config_partial(-1, -1, (ROE_S8)next_on, -1, -1, 1);
            break;
        }
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_top_page2();
            break;
        default:
            break;
        }
    }
}

void ui_event_standby_switch(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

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
                lv_obj_has_state(ui_comp_get_child(obj, UI_COMP_ROWSWITCH_CONTPILL_SWITCH), LV_STATE_CHECKED)
                    ? OFF
                    : ON;
            UI_STATE_STANDBY_SWITCH = next_on;
            ui_rowswitch_set_checked(obj, next_on);
            UI_STATE_USER_COMMON.standbyTimeout = (next_on == ON) ? ui_min_to_standby_timeout_sec(UI_STATE_STANDBY_MINUTES) : 0;
            send_user_common_config_partial(-1, (ROE_S16)UI_STATE_USER_COMMON.standbyTimeout, -1, -1, 1);
            break;
        }
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_standby_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_standby_time(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            } else {
                int rem;
                if(UI_STATE_STANDBY_MINUTES <= 0) {
                    UI_STATE_STANDBY_MINUTES = 1;
                } else {
                    rem = UI_STATE_STANDBY_MINUTES % 5;
                    if(rem == 0) {
                        UI_STATE_STANDBY_MINUTES += 5;
                    } else {
                        UI_STATE_STANDBY_MINUTES += (5 - rem);
                    }
                    if(UI_STATE_STANDBY_MINUTES > 60) {
                        UI_STATE_STANDBY_MINUTES = 1;
                    }
                }
                {
                    char standby_buf[32];
                    LanguageManager_FormatCount(standby_buf, sizeof(standby_buf),
                                                "standbyMinutesFormat", UI_STATE_STANDBY_MINUTES, "%d minutes");
                    lv_label_set_text(ui_comp_get_child(ui_standby_row_time, UI_COMP_ROWITEM1_LABEL), standby_buf);
                }
                if(UI_STATE_STANDBY_SWITCH == ON) {
                    UI_STATE_USER_COMMON.standbyTimeout = ui_min_to_standby_timeout_sec(UI_STATE_STANDBY_MINUTES);
                    send_user_common_config_partial(-1, (ROE_S16)UI_STATE_USER_COMMON.standbyTimeout, -1, -1, 1);
                }
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                if(UI_STATE_STANDBY_MINUTES == 1) {
                    UI_STATE_STANDBY_MINUTES = 60;
                } else if(UI_STATE_STANDBY_MINUTES % 5 != 0) {
                    UI_STATE_STANDBY_MINUTES = (UI_STATE_STANDBY_MINUTES / 5) * 5;
                    if(UI_STATE_STANDBY_MINUTES == 0)
                        UI_STATE_STANDBY_MINUTES = 1;
                } else {
                    if(UI_STATE_STANDBY_MINUTES == 5) {
                        UI_STATE_STANDBY_MINUTES = 1;
                    } else {
                        UI_STATE_STANDBY_MINUTES -= 5;
                    }
                }
                if(UI_STATE_STANDBY_MINUTES < 1) {
                    UI_STATE_STANDBY_MINUTES = 60;
                }
                {
                    char standby_buf[32];
                    LanguageManager_FormatCount(standby_buf, sizeof(standby_buf),
                                                "standbyMinutesFormat", UI_STATE_STANDBY_MINUTES, "%d minutes");
                    lv_label_set_text(ui_comp_get_child(ui_standby_row_time, UI_COMP_ROWITEM1_LABEL), standby_buf);
                }
                if(UI_STATE_STANDBY_SWITCH == ON) {
                    UI_STATE_USER_COMMON.standbyTimeout = ui_min_to_standby_timeout_sec(UI_STATE_STANDBY_MINUTES);
                    send_user_common_config_partial(-1, (ROE_S16)UI_STATE_USER_COMMON.standbyTimeout, -1, -1, 1);
                }
            }
            break;
        case LV_KEY_ENTER:
            lv_obj_set_state(obj, LV_STATE_USER_1, !lv_obj_has_state(obj, LV_STATE_USER_1));
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_standby_submenu();
            break;
        default:
            break;
        }
    }
}

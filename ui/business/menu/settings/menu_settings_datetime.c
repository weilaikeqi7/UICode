//
// Created by jinxing on 2026/1/8.
//

#include "menu_event_registry.h"
#include "menu_event_internal.h"
#include "ui_ipc_request_sender.h"
#include "reticle_model.h"
#include "menu_event_bind.h"

/* 辅助函数：闰年 & 当月天数 */
int is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int days_in_month(int year, int month)
{
    static const int days_per_month[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if(month < 1 || month > 12) return 31;
    if(month == 2 && is_leap_year(year)) return 29;
    return days_per_month[month];
}

static void set_system(void)
{
    UiRequestSetSystemTime set_system_time;
    set_system_time.year = UI_STATE_DATE.year;
    set_system_time.month = UI_STATE_DATE.month;
    set_system_time.day = UI_STATE_DATE.day;
    set_system_time.hour = UI_STATE_TIME.hour;
    set_system_time.minute = UI_STATE_TIME.min;
    set_system_time.second = UI_STATE_TIME.sec;
    UiIpcSendTimeRequest(global_parameters.send_msg_queue_id, &set_system_time);
}

void ui_event_date_year(lv_event_t * e)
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
            } else {
                UI_STATE_DATE.year++;
                if(UI_STATE_DATE.year > 2099)
                    UI_STATE_DATE.year = 2026;
                /* 修正 day */
                int dim = days_in_month(UI_STATE_DATE.year, UI_STATE_DATE.month);
                if(UI_STATE_DATE.day > dim)
                    UI_STATE_DATE.day = dim;
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_year, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.year);
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_day, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.day);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_DATE.year--;
                if(UI_STATE_DATE.year < 2026)
                    UI_STATE_DATE.year = 2099;
                int dim = days_in_month(UI_STATE_DATE.year, UI_STATE_DATE.month);
                if(UI_STATE_DATE.day > dim)
                    UI_STATE_DATE.day = dim;
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_year, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.year);
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_day, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.day);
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
            hidden_menu_page3_item6_item1();
            break;
        default:
            break;
        }
    }
}

void ui_event_date_month(lv_event_t * e)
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
            } else {
                UI_STATE_DATE.month++;
                if(UI_STATE_DATE.month > 12)
                    UI_STATE_DATE.month = 1;
                int dim = days_in_month(UI_STATE_DATE.year, UI_STATE_DATE.month);
                if(UI_STATE_DATE.day > dim)
                    UI_STATE_DATE.day = dim;
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_month, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.month);
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_day, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.day);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_DATE.month--;
                if(UI_STATE_DATE.month < 1)
                    UI_STATE_DATE.month = 12;
                int dim = days_in_month(UI_STATE_DATE.year, UI_STATE_DATE.month);
                if(UI_STATE_DATE.day > dim)
                    UI_STATE_DATE.day = dim;
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_month, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.month);
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_day, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.day);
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
            hidden_menu_page3_item6_item1();
            break;
        default:
            break;
        }
    }
}

void ui_event_date_day(lv_event_t * e)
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
            } else {
                int dim = days_in_month(UI_STATE_DATE.year, UI_STATE_DATE.month);
                UI_STATE_DATE.day++;
                if(UI_STATE_DATE.day > dim)
                    UI_STATE_DATE.day = 1;
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_day, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.day);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                int dim = days_in_month(UI_STATE_DATE.year, UI_STATE_DATE.month);
                UI_STATE_DATE.day--;
                if(UI_STATE_DATE.day < 1)
                    UI_STATE_DATE.day = dim;
                lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_day, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.day);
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
            hidden_menu_page3_item6_item1();
            break;
        default:
            break;
        }
    }
}

void ui_event_date_confirm(lv_event_t * e)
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
            set_system();
            hidden_menu_page3_item6_item1();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page3_item6_item1();
            break;
        default:
            break;
        }
    }
}

void ui_event_time_hour(lv_event_t * e)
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
            } else {
                UI_STATE_TIME.hour++;
                if(UI_STATE_TIME.hour > 23)
                    UI_STATE_TIME.hour = 0;
                lv_label_set_text_fmt(ui_comp_get_child(ui_time_editor_hour, UI_COMP_ROWITEM1_LABEL), "%02d", UI_STATE_TIME.hour);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_TIME.hour--;
                if(UI_STATE_TIME.hour < 0)
                    UI_STATE_TIME.hour = 23;
                lv_label_set_text_fmt(ui_comp_get_child(ui_time_editor_hour, UI_COMP_ROWITEM1_LABEL), "%02d", UI_STATE_TIME.hour);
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
            hidden_menu_page3_item6_item2();
            break;
        default:
            break;
        }
    }
}

void ui_event_time_minute(lv_event_t * e)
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
            } else {
                UI_STATE_TIME.min++;
                if(UI_STATE_TIME.min > 59)
                    UI_STATE_TIME.min = 0;
                lv_label_set_text_fmt(ui_comp_get_child(ui_time_editor_minute, UI_COMP_ROWITEM1_LABEL), "%02d", UI_STATE_TIME.min);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                UI_STATE_TIME.min--;
                if(UI_STATE_TIME.min < 0)
                    UI_STATE_TIME.min = 59;
                lv_label_set_text_fmt(ui_comp_get_child(ui_time_editor_minute, UI_COMP_ROWITEM1_LABEL), "%02d", UI_STATE_TIME.min);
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
            hidden_menu_page3_item6_item2();
            break;
        default:
            break;
        }
    }
}

void ui_event_time_confirm(lv_event_t * e)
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
            set_system();
            hidden_menu_page3_item6_item2();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page3_item6_item2();
            break;
        default:
            break;
        }
    }
}





/* ============================ 事件自注册 ============================ */

void datetime_bind_events(void)
{
    lv_obj_t * objects[] = {
        ui_date_editor_year,
        ui_date_editor_month,
        ui_date_editor_day,
        ui_date_editor_confirm,
        ui_time_editor_hour,
        ui_time_editor_minute,
        ui_time_editor_confirm,
    };
    lv_event_cb_t handlers[] = {
        ui_event_date_year,
        ui_event_date_month,
        ui_event_date_day,
        ui_event_date_confirm,
        ui_event_time_hour,
        ui_event_time_minute,
        ui_event_time_confirm,
    };

    for(uint32_t i = 0; i < sizeof(objects) / sizeof(objects[0]); i++) {
        if(objects[i] == NULL) continue;
        lv_obj_add_event_cb(objects[i], handlers[i], LV_EVENT_ALL, objects[i]);
    }
}

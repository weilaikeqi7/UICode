//
// Created by 19108 on 25-7-30.
//

#include <stdio.h>
#include <time.h>

#include "ui_Hint.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"
#include "ui_MenuContent.h"

hintState hint_state;

static lv_obj_t* ui_hint[2] = {NULL, NULL};
SetDateTime setDateTime;

void
ui_event_compass_calibration_hint(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
                hint_state.current_index =
                    (hint_state.current_index - 1 + hint_state.current_items) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_DOWN:
                hint_state.current_index = (hint_state.current_index + 1) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_ENTER:
                switch (hint_state.current_index) {
                    case 0:
                        switch (hint_state.current_item_state) {
                            case 0: {
                                char buf[512] = {0};
                                hint_state.current_item_state = 2;
                                UiRequestStartCompassCalibration compassStartCali;
                                sprintf(buf, "%s\n%s\n%s\n%s", _("请先将设备水平旋转360度"),
                                        _("再将设备抬头45°旋转360度"), _("最后将设备低头45°旋转360度"), _("校准中"));
                                lv_label_set_text(ui_WL1, buf);
                                lv_obj_update_layout(ui_window);
                                lv_obj_set_width(ui_WL3, lv_obj_get_width(ui_window));
                                lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, 150, HINT_Y);
                                lv_obj_set_hidden(ui_WL2, true);
                                lv_group_remove_all_objs(keypad_group);
                                lv_group_add_obj(keypad_group, ui_WL3);
                                compassStartCali.method = 0;
                                compassStartCali.number = -1;
                                UiIpcSendStartCompassCalibrationRequest(global_parameters.send_msg_queue_id, &compassStartCali);
                            } break;
                            case 1:
                                hint_state.current_item_state = 0;
                                lv_obj_set_hidden(ui_window, true);
                                group_add_menu_item();
                                lv_obj_remove_event_cb(ui_hint[0], ui_event_compass_calibration_hint);
                                lv_obj_remove_event_cb(ui_hint[1], ui_event_compass_calibration_hint);
                                UiIpcSendStopCompassCalibrationRequest(global_parameters.send_msg_queue_id, &(UiRequestStopCompassCalibration){.saveFlag = 1});
                                break;
                            case 2:
                                hint_state.current_item_state = 0;
                                lv_obj_set_hidden(ui_window, true);
                                group_add_menu_item();
                                lv_obj_remove_event_cb(ui_hint[0], ui_event_compass_calibration_hint);
                                lv_obj_remove_event_cb(ui_hint[1], ui_event_compass_calibration_hint);
                                UiIpcSendStopCompassCalibrationRequest(global_parameters.send_msg_queue_id, &(UiRequestStopCompassCalibration){.saveFlag = 0});
                                break;
                            default: break;
                        }
                        break;
                    case 1:
                        lv_obj_set_hidden(ui_window, true);
                        group_add_menu_item();
                        lv_obj_remove_event_cb(ui_hint[0], ui_event_compass_calibration_hint);
                        lv_obj_remove_event_cb(ui_hint[1], ui_event_compass_calibration_hint);
                        if (hint_state.current_item_state == 1) {
                            hint_state.current_item_state = 0;
                            UiIpcSendStopCompassCalibrationRequest(global_parameters.send_msg_queue_id, &(UiRequestStopCompassCalibration){.saveFlag = 0});
                        }
                        break;
                    default: break;
                }
                break;
            default: break;
        }
    }
}

void
compass_calibration_hint(void) {
    hint_state.current_items = 2;
    hint_state.current_index = 0;
    hint_state.current_item_state = 0;

    ui_hint[0] = ui_WL2;
    ui_hint[1] = ui_WL3;
    lv_label_set_text(ui_WL1, _("确定进行电子罗盘校准？"));
    lv_obj_set_hidden(ui_window, false);
    lv_obj_set_hidden(ui_WL2, false);
    lv_obj_set_hidden(ui_WL3, false);
    lv_obj_update_layout(ui_WL1);
    lv_obj_set_width(ui_WL2, lv_obj_get_width(ui_WL1));
    lv_obj_set_width(ui_WL3, lv_obj_get_width(ui_WL1));
    lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, HINT_X, HINT_Y);
    lv_group_remove_all_objs(keypad_group);

    lv_group_add_obj(keypad_group, ui_hint[0]);
    lv_group_add_obj(keypad_group, ui_hint[1]);
    lv_group_focus_obj(ui_hint[0]);
    lv_obj_remove_event_cb(ui_hint[0], ui_event_compass_calibration_hint);
    lv_obj_remove_event_cb(ui_hint[1], ui_event_compass_calibration_hint);
    lv_obj_add_event_cb(ui_hint[0], ui_event_compass_calibration_hint, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_hint[1], ui_event_compass_calibration_hint, LV_EVENT_ALL, NULL);
}

void
ui_event_compass_save_hint(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
                hint_state.current_index =
                    (hint_state.current_index - 1 + hint_state.current_items) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_DOWN:
                hint_state.current_index = (hint_state.current_index + 1) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_ENTER:
                switch (hint_state.current_index) {
                    case 0:
                        lv_obj_set_hidden(ui_window, true);
                        group_add_menu_item();
                        lv_obj_remove_event_cb(ui_hint[0], ui_event_compass_save_hint);
                        lv_obj_remove_event_cb(ui_hint[1], ui_event_compass_save_hint);
                        UiIpcSendSaveCompassConfigRequest(global_parameters.send_msg_queue_id);
                        break;
                    case 1:
                        lv_obj_set_hidden(ui_window, true);
                        group_add_menu_item();
                        lv_obj_remove_event_cb(ui_hint[0], ui_event_compass_save_hint);
                        lv_obj_remove_event_cb(ui_hint[1], ui_event_compass_save_hint);
                        break;
                    default: break;
                }
                break;
            default: break;
        }
    }
}

void
compass_save_hint(void) {
    hint_state.current_items = 2;
    hint_state.current_index = 0;
    hint_state.current_item_state = 0;

    ui_hint[0] = ui_WL2;
    ui_hint[1] = ui_WL3;
    lv_label_set_text(ui_WL1, _("确定保存结果？"));
    lv_obj_set_hidden(ui_window, false);
    lv_obj_set_hidden(ui_WL2, false);
    lv_obj_set_hidden(ui_WL3, false);
    lv_obj_update_layout(ui_WL1);
    lv_obj_set_width(ui_WL2, lv_obj_get_width(ui_WL1));
    lv_obj_set_width(ui_WL3, lv_obj_get_width(ui_WL1));
    lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, HINT_X, HINT_Y);
    lv_group_remove_all_objs(keypad_group);

    lv_group_add_obj(keypad_group, ui_hint[0]);
    lv_group_add_obj(keypad_group, ui_hint[1]);
    lv_group_focus_obj(ui_hint[0]);
    lv_obj_remove_event_cb(ui_hint[0], ui_event_compass_save_hint);
    lv_obj_remove_event_cb(ui_hint[1], ui_event_compass_save_hint);
    lv_obj_add_event_cb(ui_hint[0], ui_event_compass_save_hint, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_hint[1], ui_event_compass_save_hint, LV_EVENT_ALL, NULL);
}

void
ui_event_set_restore_hint(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
                hint_state.current_index =
                    (hint_state.current_index - 1 + hint_state.current_items) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_DOWN:
                hint_state.current_index = (hint_state.current_index + 1) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_ENTER:
                switch (hint_state.current_index) {
                    case 0:
                        if (hint_state.current_item_state == 0) {
                            lv_obj_set_hidden(ui_WL3, true);
                            lv_group_remove_all_objs(keypad_group);
                            UiIpcSendRestoreFactoryRequest(global_parameters.send_msg_queue_id);
                        } else if (hint_state.current_item_state == 1) {
                            lv_obj_set_hidden(ui_window, true);
                            group_add_menu_item();
                            lv_obj_remove_event_cb(ui_hint[0], ui_event_set_restore_hint);
                            lv_obj_remove_event_cb(ui_hint[1], ui_event_set_restore_hint);
                        }
                        break;
                    case 1:
                        lv_obj_set_hidden(ui_window, true);
                        group_add_menu_item();
                        lv_obj_remove_event_cb(ui_hint[0], ui_event_set_restore_hint);
                        lv_obj_remove_event_cb(ui_hint[1], ui_event_set_restore_hint);
                        break;
                    default: break;
                }
                break;
            default: break;
        }
    }
}

void
set_restore_hint(void) {
    hint_state.current_items = 2;
    hint_state.current_index = 0;
    hint_state.current_item_state = 0;

    ui_hint[0] = ui_WL2;
    ui_hint[1] = ui_WL3;
    lv_label_set_text(ui_WL1, _("确定恢复出厂设置？"));
    lv_obj_set_hidden(ui_window, false);
    lv_obj_set_hidden(ui_WL2, false);
    lv_obj_set_hidden(ui_WL3, false);
    lv_obj_update_layout(ui_WL1);
    lv_obj_set_width(ui_WL2, lv_obj_get_width(ui_WL1));
    lv_obj_set_width(ui_WL3, lv_obj_get_width(ui_WL1));
    lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, HINT_X, HINT_Y);
    lv_group_remove_all_objs(keypad_group);

    lv_group_add_obj(keypad_group, ui_hint[0]);
    lv_group_add_obj(keypad_group, ui_hint[1]);
    lv_group_focus_obj(ui_hint[0]);
    lv_obj_remove_event_cb(ui_hint[0], ui_event_set_restore_hint);
    lv_obj_remove_event_cb(ui_hint[1], ui_event_set_restore_hint);
    lv_obj_add_event_cb(ui_hint[0], ui_event_set_restore_hint, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_hint[1], ui_event_set_restore_hint, LV_EVENT_ALL, NULL);
}

void
ui_event_set_format_hint(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
                hint_state.current_index =
                    (hint_state.current_index - 1 + hint_state.current_items) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_DOWN:
                hint_state.current_index = (hint_state.current_index + 1) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_ENTER:
                switch (hint_state.current_index) {
                    case 0:
                        if (hint_state.current_item_state == 0) {
                            lv_obj_set_hidden(ui_WL2, true);
                            lv_obj_set_hidden(ui_WL3, true);
                            lv_group_remove_all_objs(keypad_group);
                            lv_label_set_text(ui_WL1, _("正在格式化，请勿进行任何操作"));
                            UiIpcSendFormatDiskRequest(global_parameters.send_msg_queue_id);
                        } else if (hint_state.current_item_state == 1) {
                            lv_obj_set_hidden(ui_window, true);
                            group_add_menu_item();
                            lv_obj_remove_event_cb(ui_hint[0], ui_event_set_format_hint);
                            lv_obj_remove_event_cb(ui_hint[1], ui_event_set_format_hint);
                        }
                        break;
                    case 1:
                        lv_obj_set_hidden(ui_window, true);
                        group_add_menu_item();
                        lv_obj_remove_event_cb(ui_hint[0], ui_event_set_format_hint);
                        lv_obj_remove_event_cb(ui_hint[1], ui_event_set_format_hint);
                        break;
                    default: break;
                }
                break;
            default: break;
        }
    }
}

void
set_format_hint(void) {
    hint_state.current_items = 2;
    hint_state.current_index = 0;
    hint_state.current_item_state = 0;

    ui_hint[0] = ui_WL2;
    ui_hint[1] = ui_WL3;
    lv_label_set_text(ui_WL1, _("确定格式化SD卡？"));
    lv_obj_set_hidden(ui_window, false);
    lv_obj_set_hidden(ui_WL2, false);
    lv_obj_set_hidden(ui_WL3, false);
    lv_obj_update_layout(ui_WL1);
    lv_obj_set_width(ui_WL2, lv_obj_get_width(ui_WL1));
    lv_obj_set_width(ui_WL3, lv_obj_get_width(ui_WL1));
    lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, HINT_X, HINT_Y);
    lv_group_remove_all_objs(keypad_group);

    lv_group_add_obj(keypad_group, ui_hint[0]);
    lv_group_add_obj(keypad_group, ui_hint[1]);
    lv_group_focus_obj(ui_hint[0]);
    lv_obj_remove_event_cb(ui_hint[0], ui_event_set_format_hint);
    lv_obj_remove_event_cb(ui_hint[1], ui_event_set_format_hint);
    lv_obj_add_event_cb(ui_hint[0], ui_event_set_format_hint, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_hint[1], ui_event_set_format_hint, LV_EVENT_ALL, NULL);
}

int
get_days_in_month(int year, int month) {
    switch (month) {
        case 4:
        case 6:
        case 9:
        case 11: return 30;
        case 2: {
            // 判断闰年：能被4整除但不能被100整除，或能被400整除
            if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
                return 29;
            }
            return 28;
        }
        default: return 31;
    }
}

void
ui_event_set_date_hint(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
                if (hint_state.current_item_state == NAVIGATION_STATE) {
                    hint_state.current_index =
                        (hint_state.current_index - 1 + hint_state.current_items) % hint_state.current_items;
                    lv_group_focus_obj(ui_setDate[hint_state.current_index]);
                } else {
                    switch (hint_state.current_index) {
                        case 0: {
                            setDateTime.year -= 1;
                            if (setDateTime.year < 2025) {
                                setDateTime.year = 2025;
                            }
                            lv_label_set_text_fmt(ui_setDate[0], "%d", setDateTime.year);
                        } break;
                        case 1: {
                            setDateTime.month -= 1;
                            if (setDateTime.month < 1) {
                                setDateTime.month = 12;
                            }
                            if (setDateTime.month < 10) {
                                lv_label_set_text_fmt(ui_setDate[1], "0%d", setDateTime.month);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[1], "%d", setDateTime.month);
                            }
                        } break;
                        case 2: {
                            setDateTime.day -= 1;
                            // 获取当前年月对应的最大天数
                            int max_day = get_days_in_month(setDateTime.year, setDateTime.month);
                            if (setDateTime.day < 1) {
                                setDateTime.day = max_day; // 使用当月最大天数替换固定的31
                            }
                            if (setDateTime.day < 10) {
                                lv_label_set_text_fmt(ui_setDate[2], "0%d", setDateTime.day);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[2], "%d", setDateTime.day);
                            }
                        } break;
                        case 3: {
                            setDateTime.hour = (setDateTime.hour == 0) ? 23 : (uint8_t)(setDateTime.hour - 1);
                            if (setDateTime.hour < 10) {
                                lv_label_set_text_fmt(ui_setDate[3], "0%d", setDateTime.hour);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[3], "%d", setDateTime.hour);
                            }
                        } break;
                        case 4: {
                            setDateTime.minute = (setDateTime.minute == 0) ? 59 : (uint8_t)(setDateTime.minute - 1);
                            if (setDateTime.minute < 10) {
                                lv_label_set_text_fmt(ui_setDate[4], "0%d", setDateTime.minute);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[4], "%d", setDateTime.minute);
                            }
                        } break;
                        case 5: {
                            setDateTime.second = (setDateTime.second == 0) ? 59 : (uint8_t)(setDateTime.second - 1);
                            if (setDateTime.second < 10) {
                                lv_label_set_text_fmt(ui_setDate[5], "0%d", setDateTime.second);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[5], "%d", setDateTime.second);
                            }
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (hint_state.current_item_state == NAVIGATION_STATE) {
                    hint_state.current_index = (hint_state.current_index + 1) % hint_state.current_items;
                    lv_group_focus_obj(ui_setDate[hint_state.current_index]);
                } else {
                    switch (hint_state.current_index) {
                        case 0: {
                            setDateTime.year += 1;
                            if (setDateTime.year > 2199) {
                                setDateTime.year = 2199;
                            }
                            lv_label_set_text_fmt(ui_setDate[0], "%d", setDateTime.year);
                        } break;
                        case 1: {
                            setDateTime.month += 1;
                            if (setDateTime.month > 12) {
                                setDateTime.month = 1;
                            }
                            if (setDateTime.month < 10) {
                                lv_label_set_text_fmt(ui_setDate[1], "0%d", setDateTime.month);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[1], "%d", setDateTime.month);
                            }
                        } break;
                        case 2: {
                            setDateTime.day += 1;
                            // 获取当前年月对应的最大天数
                            int max_day = get_days_in_month(setDateTime.year, setDateTime.month);
                            if (setDateTime.day > max_day) {
                                // 使用当月最大天数替换固定的31
                                setDateTime.day = 1;
                            }
                            if (setDateTime.day < 10) {
                                lv_label_set_text_fmt(ui_setDate[2], "0%d", setDateTime.day);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[2], "%d", setDateTime.day);
                            }
                        } break;
                        case 3: {
                            setDateTime.hour += 1;
                            if (setDateTime.hour > 23) {
                                setDateTime.hour = 0;
                            }
                            if (setDateTime.hour < 10) {
                                lv_label_set_text_fmt(ui_setDate[3], "0%d", setDateTime.hour);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[3], "%d", setDateTime.hour);
                            }
                        } break;
                        case 4: {
                            setDateTime.minute += 1;
                            if (setDateTime.minute > 59) {
                                setDateTime.minute = 0;
                            }
                            if (setDateTime.minute < 10) {
                                lv_label_set_text_fmt(ui_setDate[4], "0%d", setDateTime.minute);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[4], "%d", setDateTime.minute);
                            }
                        } break;
                        case 5: {
                            setDateTime.second += 1;
                            if (setDateTime.second > 59) {
                                setDateTime.second = 0;
                            }
                            if (setDateTime.second < 10) {
                                lv_label_set_text_fmt(ui_setDate[5], "0%d", setDateTime.second);
                            } else {
                                lv_label_set_text_fmt(ui_setDate[5], "%d", setDateTime.second);
                            }
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (hint_state.current_item_state == NAVIGATION_STATE) {
                    switch (hint_state.current_index) {
                        case 0:
                        case 1:
                        case 2:
                        case 3:
                        case 4:
                        case 5:
                            hint_state.current_item_state = SELECT_STATE;
                            lv_obj_t* parent = lv_obj_get_parent(ui_setDate[hint_state.current_index]);
                            lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_ADD), false);
                            lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_SUB), false);
                            break;
                        case 6:
                            lv_obj_set_hidden(ui_Setdate, true);
                            group_add_menu_item();
                            for (uint32_t i = 0; i < hint_state.current_items; i++) {
                                lv_obj_remove_event_cb(ui_setDate[i], ui_event_set_date_hint);
                            }
                            UiRequestSetSystemTime timeInfo;
                            timeInfo.year = setDateTime.year;
                            timeInfo.month = setDateTime.month;
                            timeInfo.day = setDateTime.day;
                            timeInfo.hour = setDateTime.hour;
                            timeInfo.minute = setDateTime.minute;
                            timeInfo.second = setDateTime.second;
                            UiIpcSendTimeRequest(global_parameters.send_msg_queue_id, &timeInfo);
                            break;
                        case 7:
                            lv_obj_set_hidden(ui_Setdate, true);
                            group_add_menu_item();
                            for (uint32_t i = 0; i < hint_state.current_items; i++) {
                                lv_obj_remove_event_cb(ui_setDate[i], ui_event_set_date_hint);
                            }
                            break;
                        default: break;
                    }
                } else {
                    switch (hint_state.current_index) {
                        case 0:
                        case 1:
                        case 2:
                        case 3:
                        case 4:
                        case 5:
                            hint_state.current_item_state = NAVIGATION_STATE;
                            lv_obj_t* parent = lv_obj_get_parent(ui_setDate[hint_state.current_index]);
                            lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_ADD), true);
                            lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_SUB), true);
                            break;
                        default: break;
                    }
                }
                break;
            default: break;
        }
    }
}

void
set_date_hint(void) {
    hint_state.current_items = 8;
    hint_state.current_index = 0;
    hint_state.current_item_state = NAVIGATION_STATE;
    lv_obj_set_hidden(ui_Setdate, false);
    lv_obj_align_to(ui_Setdate, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, HINT_X, HINT_Y);
    lv_group_remove_all_objs(keypad_group);

    for (uint32_t i = 0; i < hint_state.current_items; i++) {
        if (i < 6) {
            lv_obj_t* parent = lv_obj_get_parent(ui_setDate[i]);
            lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_ADD), true);
            lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_SUB), true);
        }
        lv_obj_remove_event_cb(ui_setDate[i], ui_event_set_date_hint);
        lv_group_add_obj(keypad_group, ui_setDate[i]);
        lv_obj_add_event_cb(ui_setDate[i], ui_event_set_date_hint, LV_EVENT_ALL, NULL);
    }

    time_t rawtime;
    struct tm* timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);

    setDateTime.year = timeinfo->tm_year + 1900;
    setDateTime.month = timeinfo->tm_mon + 1;
    setDateTime.day = timeinfo->tm_mday;
    setDateTime.hour = timeinfo->tm_hour;
    setDateTime.minute = timeinfo->tm_min;
    setDateTime.second = timeinfo->tm_sec;
    lv_label_set_text_fmt(ui_setDate[0], "%d", setDateTime.year);
    lv_label_set_text_fmt(ui_setDate[1], "%02d", setDateTime.month);
    lv_label_set_text_fmt(ui_setDate[2], "%02d", setDateTime.day);
    lv_label_set_text_fmt(ui_setDate[3], "%02d", setDateTime.hour);
    lv_label_set_text_fmt(ui_setDate[4], "%02d", setDateTime.minute);
    lv_label_set_text_fmt(ui_setDate[5], "%02d", setDateTime.second);
}

void
ui_event_set_wifi_hint(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
                hint_state.current_index =
                    (hint_state.current_index - 1 + hint_state.current_items) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_DOWN:
                hint_state.current_index = (hint_state.current_index + 1) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_ENTER:
                switch (hint_state.current_index) {
                    case 0:
                        lv_obj_set_hidden(ui_window, true);
                        group_add_menu_item();
                        lv_obj_remove_event_cb(ui_hint[0], ui_event_set_wifi_hint);
                        break;
                    default: break;
                }
                break;
            default: break;
        }
    }
}

void
set_wifi_hint(void) {
    hint_state.current_items = 1;
    hint_state.current_index = 0;
    hint_state.current_item_state = 0;

    ui_hint[0] = ui_WL2;
    ui_hint[1] = ui_WL3;
    lv_obj_set_hidden(ui_window, false);
    lv_obj_set_hidden(ui_WL2, false);
    lv_obj_set_hidden(ui_WL3, true);

    lv_obj_update_layout(ui_WL1);
    lv_obj_set_width(ui_WL2, lv_obj_get_width(ui_WL1));
    lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, HINT_X, HINT_Y);
    lv_group_remove_all_objs(keypad_group);
    lv_group_add_obj(keypad_group, ui_hint[0]);
    lv_group_focus_obj(ui_hint[0]);
    lv_obj_remove_event_cb(ui_hint[0], ui_event_set_wifi_hint);
    lv_obj_add_event_cb(ui_hint[0], ui_event_set_wifi_hint, LV_EVENT_ALL, NULL);
}

void
ui_event_set_version_hint(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
                hint_state.current_index =
                    (hint_state.current_index - 1 + hint_state.current_items) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_DOWN:
                hint_state.current_index = (hint_state.current_index + 1) % hint_state.current_items;
                lv_group_focus_obj(ui_hint[hint_state.current_index]);
                break;
            case LV_KEY_ENTER:
                switch (hint_state.current_index) {
                    case 0:
                        lv_obj_set_hidden(ui_window, true);
                        group_add_menu_item();
                        lv_obj_remove_event_cb(ui_hint[0], ui_event_set_version_hint);
                        break;
                    default: break;
                }
                break;
            default: break;
        }
    }
}

void
set_version_hint(void) {
    hint_state.current_items = 1;
    hint_state.current_index = 0;
    hint_state.current_item_state = 0;

    ui_hint[0] = ui_WL2;
    ui_hint[1] = ui_WL3;
    lv_obj_set_hidden(ui_window, false);
    lv_obj_set_hidden(ui_WL2, false);
    lv_obj_set_hidden(ui_WL3, true);
    lv_obj_update_layout(ui_WL1);
    lv_obj_set_width(ui_WL2, lv_obj_get_width(ui_WL1));
    lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, HINT_X, HINT_Y);
    lv_group_remove_all_objs(keypad_group);
    lv_group_add_obj(keypad_group, ui_hint[0]);
    lv_group_focus_obj(ui_hint[0]);
    lv_obj_remove_event_cb(ui_hint[0], ui_event_set_version_hint);
    lv_obj_add_event_cb(ui_hint[0], ui_event_set_version_hint, LV_EVENT_ALL, NULL);
}

void set_ir_image_hint(void) {
    ui_MenuContent_3_1();
}
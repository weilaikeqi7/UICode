//
// Created by jinxing on 2026/1/14.
//

#include "playback_controller.h"
#include "playback_internal.h"

void ui_event_playback_filter_clear(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            play_list_focus_relative(1);
            break;
        case LV_KEY_DOWN:
            play_list_focus_relative(-1);
            break;
        case LV_KEY_ENTER: {
            UiRequestGetMediaFileList get_media_file_list;
            playlist_state.req_type = 1;
            playlist_state.current_page_index = 1;
            playlist_state.find_type = 2;
            play_media_list_request_init(&get_media_file_list, 0);
            UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &get_media_file_list);
            cur_focus_index = FOCUS_ALL;
            break;
        }
        case LV_KEY_ESC:
            break;
        default:
            break;
        }
    }
}

void ui_event_playback_filter_field(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                play_list_focus_relative(1);
            } else {
                switch(playlist_state.current_index) {
                case 1: {
                    find_date_time.year += 1;
                    if(find_date_time.year > 2199) {
                        find_date_time.year = 2199;
                    }
                    lv_label_set_text_fmt(ui_playback_focus_list[1], "%d", find_date_time.year);
                }
                break;
                case 2: {
                    find_date_time.month += 1;
                    if(find_date_time.month > 12) {
                        find_date_time.month = 0;
                    }
                    if(find_date_time.month == 0) {
                        lv_label_set_text(ui_playback_focus_list[2], "All");
                    } else {
                        if(find_date_time.month < 10) {
                            lv_label_set_text_fmt(ui_playback_focus_list[2], "0%d", find_date_time.month);
                        } else {
                            lv_label_set_text_fmt(ui_playback_focus_list[2], "%d", find_date_time.month);
                        }
                    }
                }
                break;
                case 3: {
                    find_date_time.day += 1;
                    // 获取当前年月对应的最大天数
                    int8_t max_day = get_days_in_month(find_date_time.year, find_date_time.month);
                    if(find_date_time.day > max_day) {
                        // 使用当月最大天数替换固定的31
                        find_date_time.day = 0;
                    }
                    if(find_date_time.day == 0) {
                        lv_label_set_text(ui_playback_focus_list[3], "All");
                    } else {
                        if(find_date_time.day < 10) {
                            lv_label_set_text_fmt(ui_playback_focus_list[3], "0%d", find_date_time.day);
                        } else {
                            lv_label_set_text_fmt(ui_playback_focus_list[3], "%d", find_date_time.day);
                        }
                    }
                }
                break;
                case 4: {
                    find_date_time.hour += 1;
                    if(find_date_time.hour > 23) {
                        find_date_time.hour = -1;
                    }
                    if(find_date_time.hour == -1) {
                        lv_label_set_text(ui_playback_focus_list[4], "All");
                    } else {
                        if(find_date_time.hour < 10) {
                            lv_label_set_text_fmt(ui_playback_focus_list[4], "0%d", find_date_time.hour);
                        } else {
                            lv_label_set_text_fmt(ui_playback_focus_list[4], "%d", find_date_time.hour);
                        }
                    }
                }
                break;
                case 5: {
                    find_date_time.minute += 1;
                    if(find_date_time.minute > 59) {
                        find_date_time.minute = -1;
                    }
                    if(find_date_time.minute == -1) {
                        lv_label_set_text(ui_playback_focus_list[5], "All");
                    } else {
                        if(find_date_time.minute < 10) {
                            lv_label_set_text_fmt(ui_playback_focus_list[5], "0%d", find_date_time.minute);
                        } else {
                            lv_label_set_text_fmt(ui_playback_focus_list[5], "%d", find_date_time.minute);
                        }
                    }
                }
                break;
                default:
                    break;
                }
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                play_list_focus_relative(-1);
            } else {
                switch(playlist_state.current_index) {
                case 1: {
                    find_date_time.year -= 1;
                    if(find_date_time.year < 2024) {
                        find_date_time.year = 2024;
                    }
                    if(find_date_time.year == 2024) {
                        lv_label_set_text(ui_playback_focus_list[1], "All");
                    } else {
                        lv_label_set_text_fmt(ui_playback_focus_list[1], "%d", find_date_time.year);
                    }
                }
                break;
                case 2: {
                    find_date_time.month -= 1;
                    if(find_date_time.month < 0) {
                        find_date_time.month = 12;
                    }
                    if(find_date_time.month == 0) {
                        lv_label_set_text(ui_playback_focus_list[2], "All");
                    } else {
                        if(find_date_time.month < 10) {
                            lv_label_set_text_fmt(ui_playback_focus_list[2], "0%d", find_date_time.month);
                        } else {
                            lv_label_set_text_fmt(ui_playback_focus_list[2], "%d", find_date_time.month);
                        }
                    }
                }
                break;
                case 3: {
                    find_date_time.day -= 1;
                    // 获取当前年月对应的最大天数
                    int8_t max_day = get_days_in_month(find_date_time.year, find_date_time.month);
                    if(find_date_time.day < 0) {
                        find_date_time.day = max_day; // 使用当月最大天数替换固定的31
                    }
                    if(find_date_time.day == 0) {
                        lv_label_set_text(ui_playback_focus_list[3], "All");
                    } else {
                        if(find_date_time.day < 10) {
                            lv_label_set_text_fmt(ui_playback_focus_list[3], "0%d", find_date_time.day);
                        } else {
                            lv_label_set_text_fmt(ui_playback_focus_list[3], "%d", find_date_time.day);
                        }
                    }
                }
                break;
                case 4: {
                    find_date_time.hour -= 1;
                    if(find_date_time.hour < -1) {
                        find_date_time.hour = 23;
                    }
                    if(find_date_time.hour == -1) {
                        lv_label_set_text(ui_playback_focus_list[4], "All");
                    } else {
                        if(find_date_time.hour < 10) {
                            lv_label_set_text_fmt(ui_playback_focus_list[4], "0%d", find_date_time.hour);
                        } else {
                            lv_label_set_text_fmt(ui_playback_focus_list[4], "%d", find_date_time.hour);
                        }
                    }
                }
                break;
                case 5: {
                    find_date_time.minute -= 1;
                    if(find_date_time.minute < -1) {
                        find_date_time.minute = 59;
                    }
                    if(find_date_time.minute == -1) {
                        lv_label_set_text(ui_playback_focus_list[5], "All");
                    } else {
                        if(find_date_time.minute < 10) {
                            lv_label_set_text_fmt(ui_playback_focus_list[5], "0%d", find_date_time.minute);
                        } else {
                            lv_label_set_text_fmt(ui_playback_focus_list[5], "%d", find_date_time.minute);
                        }
                    }
                }
                break;
                default:
                    break;
                }
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
                lv_obj_t * parent = lv_obj_get_parent(ui_playback_focus_list[playlist_state.current_index]);
                lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_ADD), true);
                lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_SUB), true);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
                lv_obj_t * parent = lv_obj_get_parent(ui_playback_focus_list[playlist_state.current_index]);
                lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_ADD), false);
                lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_SUB), false);
            }
            break;
        case LV_KEY_ESC:
            break;
        default:
            break;
        }
    }
}

void ui_event_playback_search(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());
        switch(key) {
        case LV_KEY_UP:
            play_list_focus_relative(1);
            break;
        case LV_KEY_DOWN:
            play_list_focus_relative(-1);
            break;
        case LV_KEY_ENTER: {
            UiRequestGetMediaFileList get_media_file_list;
            playlist_state.req_type = 1;
            playlist_state.current_page_index = 1;
            playlist_state.find_type = 1;
            play_media_list_request_init(&get_media_file_list, 0);
            UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &get_media_file_list);
            cur_focus_index = FOCUS_FIND;
            break;
        }
        case LV_KEY_ESC:
            break;
        default:
            break;
        }
    }
}

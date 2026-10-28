//
// Created by 19108 on 25-8-1.
//

#include <math.h>
#include <stdio.h>
#include <time.h>

#include "ui_playlist.h"
#include "msgNotify.h"
#include "ui_Hint.h"
#include "ui_MenuContent.h"

extern int IMAGE_COUNT;

typedef enum { FOCUS_ALL, FOCUS_FIND, FOCUS_PREV, FOCUS_NEXT, FOCUS_DEL } focus_item;

PlayListState playlist_state = {.current_items = 0,
                                .current_index = 0,
                                .current_item_mode = PLAY_MODE,
                                .current_item_state = NAVIGATION_STATE,
                                .current_play_list = 0};

FindDateTime findDateTime;

int cur_focus_index = 0;

void
ui_event_PlayList_1(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                playlist_state.current_index =
                    (playlist_state.current_index - 1 + playlist_state.current_items) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_DOWN:
                playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_ENTER: {
                RequestFileList_st FileList;
                FileList.reqFileType = -1;
                FileList.timeInfo.year = 2024;
                FileList.timeInfo.month = 0;
                FileList.timeInfo.day = 0;
                FileList.timeInfo.hour = -1;
                FileList.timeInfo.minute = -1;
                FileList.timeInfo.second = -1;
                FileList.fileNo = 0;
                FileList.fileNum = 10;
                playlist_state.req_type = 1;
                playlist_state.current_page_index = 1;
                playlist_state.find_type = 2;
                SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                cur_focus_index = FOCUS_ALL;
                break;
            }
            default: break;
        }
    }
}

void
ui_event_PlayList_1_5(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
                if (playlist_state.current_item_state == NAVIGATION_STATE) {
                    playlist_state.current_index = (playlist_state.current_index - 1 + playlist_state.current_items)
                                                   % playlist_state.current_items;
                    lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                } else {
                    switch (playlist_state.current_index) {
                        case 1: {
                            findDateTime.year -= 1;
                            if (findDateTime.year < 2024) {
                                findDateTime.year = 2024;
                            }
                            if (findDateTime.year == 2024) {
                                lv_label_set_text(ui_PlayList[1], _("全部"));
                            } else {
                                lv_label_set_text_fmt(ui_PlayList[1], "%d", findDateTime.year);
                            }
                        } break;
                        case 2: {
                            findDateTime.month -= 1;
                            if (findDateTime.month < 0) {
                                findDateTime.month = 12;
                            }
                            if (findDateTime.month == 0) {
                                lv_label_set_text(ui_PlayList[2], _("全部"));
                            } else {
                                if (findDateTime.month < 10) {
                                    lv_label_set_text_fmt(ui_PlayList[2], "0%d", findDateTime.month);
                                } else {
                                    lv_label_set_text_fmt(ui_PlayList[2], "%d", findDateTime.month);
                                }
                            }
                        } break;
                        case 3: {
                            findDateTime.day -= 1;
                            // 获取当前年月对应的最大天数
                            int max_day = get_days_in_month(findDateTime.year, findDateTime.month);
                            if (findDateTime.day < 0) {
                                findDateTime.day = max_day; // 使用当月最大天数替换固定的31
                            }
                            if (findDateTime.day == 0) {
                                lv_label_set_text(ui_PlayList[3], _("全部"));
                            } else {
                                if (findDateTime.day < 10) {
                                    lv_label_set_text_fmt(ui_PlayList[3], "0%d", findDateTime.day);
                                } else {
                                    lv_label_set_text_fmt(ui_PlayList[3], "%d", findDateTime.day);
                                }
                            }
                        } break;
                        case 4: {
                            findDateTime.hour -= 1;
                            if (findDateTime.hour < -1) {
                                findDateTime.hour = 23;
                            }
                            if (findDateTime.hour == -1) {
                                lv_label_set_text(ui_PlayList[4], _("全部"));
                            } else {
                                if (findDateTime.hour < 10) {
                                    lv_label_set_text_fmt(ui_PlayList[4], "0%d", findDateTime.hour);
                                } else {
                                    lv_label_set_text_fmt(ui_PlayList[4], "%d", findDateTime.hour);
                                }
                            }
                        } break;
                        case 5: {
                            findDateTime.minute -= 1;
                            if (findDateTime.minute < -1) {
                                findDateTime.minute = 59;
                            }
                            if (findDateTime.minute == -1) {
                                lv_label_set_text(ui_PlayList[5], _("全部"));
                            } else {
                                if (findDateTime.minute < 10) {
                                    lv_label_set_text_fmt(ui_PlayList[5], "0%d", findDateTime.minute);
                                } else {
                                    lv_label_set_text_fmt(ui_PlayList[5], "%d", findDateTime.minute);
                                }
                            }
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_DOWN:
                if (playlist_state.current_item_state == NAVIGATION_STATE) {
                    playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                    lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                } else {
                    switch (playlist_state.current_index) {
                        case 1: {
                            findDateTime.year += 1;
                            if (findDateTime.year > 2199) {
                                findDateTime.year = 2199;
                            }
                            lv_label_set_text_fmt(ui_PlayList[1], "%d", findDateTime.year);
                        } break;
                        case 2: {
                            findDateTime.month += 1;
                            if (findDateTime.month > 12) {
                                findDateTime.month = 0;
                            }
                            if (findDateTime.month == 0) {
                                lv_label_set_text(ui_PlayList[2], _("全部"));
                            } else {
                                if (findDateTime.month < 10) {
                                    lv_label_set_text_fmt(ui_PlayList[2], "0%d", findDateTime.month);
                                } else {
                                    lv_label_set_text_fmt(ui_PlayList[2], "%d", findDateTime.month);
                                }
                            }
                        } break;
                        case 3: {
                            findDateTime.day += 1;
                            // 获取当前年月对应的最大天数
                            int max_day = get_days_in_month(findDateTime.year, findDateTime.month);
                            if (findDateTime.day > max_day) {
                                // 使用当月最大天数替换固定的31
                                findDateTime.day = 0;
                            }
                            if (findDateTime.day == 0) {
                                lv_label_set_text(ui_PlayList[3], _("全部"));
                            } else {
                                if (findDateTime.day < 10) {
                                    lv_label_set_text_fmt(ui_PlayList[3], "0%d", findDateTime.day);
                                } else {
                                    lv_label_set_text_fmt(ui_PlayList[3], "%d", findDateTime.day);
                                }
                            }
                        } break;
                        case 4: {
                            findDateTime.hour += 1;
                            if (findDateTime.hour > 23) {
                                findDateTime.hour = -1;
                            }
                            if (findDateTime.hour == -1) {
                                lv_label_set_text(ui_PlayList[4], _("全部"));
                            } else {
                                if (findDateTime.hour < 10) {
                                    lv_label_set_text_fmt(ui_PlayList[4], "0%d", findDateTime.hour);
                                } else {
                                    lv_label_set_text_fmt(ui_PlayList[4], "%d", findDateTime.hour);
                                }
                            }
                        } break;
                        case 5: {
                            findDateTime.minute += 1;
                            if (findDateTime.minute > 59) {
                                findDateTime.minute = -1;
                            }
                            if (findDateTime.minute == -1) {
                                lv_label_set_text(ui_PlayList[5], _("全部"));
                            } else {
                                if (findDateTime.minute < 10) {
                                    lv_label_set_text_fmt(ui_PlayList[5], "0%d", findDateTime.minute);
                                } else {
                                    lv_label_set_text_fmt(ui_PlayList[5], "%d", findDateTime.minute);
                                }
                            }
                        } break;
                        default: break;
                    }
                }
                break;
            case LV_KEY_ENTER:
                if (playlist_state.current_item_state == NAVIGATION_STATE) {
                    switch (playlist_state.current_index) {
                        case 1:
                        case 2:
                        case 3:
                        case 4:
                        case 5:
                            playlist_state.current_item_state = SELECT_STATE;
                            lv_obj_t* parent = lv_obj_get_parent(ui_PlayList[playlist_state.current_index]);
                            lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_ADD), false);
                            lv_obj_set_hidden(ui_comp_get_child(parent, UI_COMP_DATEITEM_SUB), false);
                            break;
                        default: break;
                    }
                } else {
                    switch (playlist_state.current_index) {
                        case 1:
                        case 2:
                        case 3:
                        case 4:
                        case 5:
                            playlist_state.current_item_state = NAVIGATION_STATE;
                            lv_obj_t* parent = lv_obj_get_parent(ui_PlayList[playlist_state.current_index]);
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
ui_event_PlayList_6(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                playlist_state.current_index =
                    (playlist_state.current_index - 1 + playlist_state.current_items) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_DOWN:
                playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_ENTER: {
                RequestFileList_st FileList;
                FileList.reqFileType = -1;
                FileList.timeInfo.year = 2024;
                FileList.timeInfo.month = 0;
                FileList.timeInfo.day = 0;
                FileList.timeInfo.hour = -1;
                FileList.timeInfo.minute = -1;
                FileList.timeInfo.second = -1;
                FileList.fileNo = 0;
                FileList.fileNum = 10;
                playlist_state.find_type = 1;
                playlist_state.req_type = 1;
                playlist_state.current_page_index = 1;
                if (findDateTime.year == 2024) {
                    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                } else if (findDateTime.month == 0) {
                    FileList.timeInfo.year = findDateTime.year;
                    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                } else if (findDateTime.day == 0) {
                    FileList.timeInfo.year = findDateTime.year;
                    FileList.timeInfo.month = findDateTime.month;
                    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                } else if (findDateTime.hour == -1) {
                    FileList.timeInfo.year = findDateTime.year;
                    FileList.timeInfo.month = findDateTime.month;
                    FileList.timeInfo.day = findDateTime.day;
                    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                } else if (findDateTime.minute == -1) {
                    FileList.timeInfo.year = findDateTime.year;
                    FileList.timeInfo.month = findDateTime.month;
                    FileList.timeInfo.day = findDateTime.day;
                    FileList.timeInfo.hour = findDateTime.hour;
                    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                } else {
                    FileList.timeInfo.year = findDateTime.year;
                    FileList.timeInfo.month = findDateTime.month;
                    FileList.timeInfo.day = findDateTime.day;
                    FileList.timeInfo.hour = findDateTime.hour;
                    FileList.timeInfo.minute = findDateTime.minute;
                    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                }

                cur_focus_index = FOCUS_FIND;
                break;
            }
            default: break;
        }
    }
}

void
ui_event_PlayList_7(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                playlist_state.current_index =
                    (playlist_state.current_index - 1 + playlist_state.current_items) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_DOWN:
                playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_ENTER:
                ui_object_set_themeable_style_property(ui_PlayList[7], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                       LV_STYLE_BORDER_COLOR, _ui_theme_color_border2);
                ui_object_set_themeable_style_property(ui_PlayList[7], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                       LV_STYLE_BORDER_OPA, _ui_theme_alpha_border2);
                ui_object_set_themeable_style_property(ui_PlayList[8], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                       LV_STYLE_BORDER_COLOR, _ui_theme_color_board3);
                ui_object_set_themeable_style_property(ui_PlayList[8], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                       LV_STYLE_BORDER_OPA, _ui_theme_alpha_board3);
                playlist_state.current_item_mode = PLAY_MODE;
                break;
            default: break;
        }
    }
}

void
ui_event_PlayList_8(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                playlist_state.current_index =
                    (playlist_state.current_index - 1 + playlist_state.current_items) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_DOWN:
                playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_ENTER:
                ui_object_set_themeable_style_property(ui_PlayList[8], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                       LV_STYLE_BORDER_COLOR, _ui_theme_color_border2);
                ui_object_set_themeable_style_property(ui_PlayList[8], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                       LV_STYLE_BORDER_OPA, _ui_theme_alpha_border2);
                ui_object_set_themeable_style_property(ui_PlayList[7], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                       LV_STYLE_BORDER_COLOR, _ui_theme_color_board3);
                ui_object_set_themeable_style_property(ui_PlayList[7], LV_PART_MAIN | LV_STATE_DEFAULT,
                                                       LV_STYLE_BORDER_OPA, _ui_theme_alpha_board3);
                playlist_state.current_item_mode = DEL_MODE;
                break;
            default: break;
        }
    }
}

void
ui_event_PlayList_back(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                playlist_state.current_index =
                    (playlist_state.current_index - 1 + playlist_state.current_items) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_DOWN:
                playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_ENTER:
                _ui_screen_change(&ui_Initial_interface_root, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0,
                                  &ui_Initial_interface_screen_init);
                lv_group_remove_all_objs(keypad_group);

                for (uint8_t i = 0; i < IMAGE_COUNT; i++) {
                    lv_group_add_obj(keypad_group, ui_MP1I[i]);
                }
                lv_group_focus_obj(ui_MP1I[7]);
                SendMsg4UiPlayBackExitReq(sendMsgQueId);
                break;
            default: break;
        }
    }
}

void
ui_event_PlayList_prev(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {

        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                playlist_state.current_index =
                    (playlist_state.current_index - 1 + playlist_state.current_items) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_DOWN:
                playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_ENTER:
                playlist_state.req_type = 2;
                // LV_LOG_USER("up cur page:%d, total page:%d", playlist_state.current_page_index,
                //             playlist_state.total_page_index);
                if (playlist_state.current_page_index > 1) {
                    RequestFileList_st FileList;
                    FileList.reqFileType = -1;
                    if (playlist_state.find_type == 1) {
                        FileList.timeInfo.year = 2024;
                        FileList.timeInfo.month = 0;
                        FileList.timeInfo.day = 0;
                        FileList.timeInfo.hour = -1;
                        FileList.timeInfo.minute = -1;
                        FileList.timeInfo.second = -1;
                        if (findDateTime.year == 2024) {
                        } else if (findDateTime.month == 0) {
                            FileList.timeInfo.year = findDateTime.year;
                        } else if (findDateTime.day == 0) {
                            FileList.timeInfo.year = findDateTime.year;
                            FileList.timeInfo.month = findDateTime.month;
                        } else if (findDateTime.hour == -1) {
                            FileList.timeInfo.year = findDateTime.year;
                            FileList.timeInfo.month = findDateTime.month;
                            FileList.timeInfo.day = findDateTime.day;
                        } else if (findDateTime.minute == -1) {
                            FileList.timeInfo.year = findDateTime.year;
                            FileList.timeInfo.month = findDateTime.month;
                            FileList.timeInfo.day = findDateTime.day;
                            FileList.timeInfo.hour = findDateTime.hour;
                        } else {
                            FileList.timeInfo.year = findDateTime.year;
                            FileList.timeInfo.month = findDateTime.month;
                            FileList.timeInfo.day = findDateTime.day;
                            FileList.timeInfo.hour = findDateTime.hour;
                            FileList.timeInfo.minute = findDateTime.minute;
                        }
                    } else if (playlist_state.find_type == 2) {
                        FileList.timeInfo.year = 2024;
                        FileList.timeInfo.month = 0;
                        FileList.timeInfo.day = 0;
                        FileList.timeInfo.hour = -1;
                        FileList.timeInfo.minute = -1;
                        FileList.timeInfo.second = -1;
                    }
                    FileList.fileNo = (playlist_state.current_page_index - 1) * UI_MAX_MEDIA_FILE_NUM_ONE_PAGE
                                      - UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
                    //LV_LOG_USER("fileNo %d", FileList.fileNo);
                    FileList.fileNum = 10;
                    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                    cur_focus_index = FOCUS_PREV;
                }
                break;
            default: break;
        }
    }
}

void
ui_event_PlayList_next(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                playlist_state.current_index =
                    (playlist_state.current_index - 1 + playlist_state.current_items) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_DOWN:
                playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_ENTER:
                playlist_state.req_type = 3;
                // LV_LOG_USER("down cur page:%d, total page:%d", playlist_state.current_page_index,
                //             playlist_state.total_page_index);
                if ((int)playlist_state.current_page_index < (int)playlist_state.total_page_index) {
                    RequestFileList_st FileList;
                    FileList.reqFileType = -1;
                    if (playlist_state.find_type == 1) {
                        FileList.timeInfo.year = 2024;
                        FileList.timeInfo.month = 0;
                        FileList.timeInfo.day = 0;
                        FileList.timeInfo.hour = -1;
                        FileList.timeInfo.minute = -1;
                        FileList.timeInfo.second = -1;
                        if (findDateTime.year == 2024) {
                        } else if (findDateTime.month == 0) {
                            FileList.timeInfo.year = findDateTime.year;
                        } else if (findDateTime.day == 0) {
                            FileList.timeInfo.year = findDateTime.year;
                            FileList.timeInfo.month = findDateTime.month;
                        } else if (findDateTime.hour == -1) {
                            FileList.timeInfo.year = findDateTime.year;
                            FileList.timeInfo.month = findDateTime.month;
                            FileList.timeInfo.day = findDateTime.day;
                        } else if (findDateTime.minute == -1) {
                            FileList.timeInfo.year = findDateTime.year;
                            FileList.timeInfo.month = findDateTime.month;
                            FileList.timeInfo.day = findDateTime.day;
                            FileList.timeInfo.hour = findDateTime.hour;
                        } else {
                            FileList.timeInfo.year = findDateTime.year;
                            FileList.timeInfo.month = findDateTime.month;
                            FileList.timeInfo.day = findDateTime.day;
                            FileList.timeInfo.hour = findDateTime.hour;
                            FileList.timeInfo.minute = findDateTime.minute;
                        }
                    } else if (playlist_state.find_type == 2) {
                        FileList.timeInfo.year = 2024;
                        FileList.timeInfo.month = 0;
                        FileList.timeInfo.day = 0;
                        FileList.timeInfo.hour = -1;
                        FileList.timeInfo.minute = -1;
                        FileList.timeInfo.second = -1;
                    }
                    FileList.fileNo = playlist_state.current_page_index * UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
                    //LV_LOG_USER("fileNo %d", FileList.fileNo);
                    FileList.fileNum = 10;
                    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);
                    cur_focus_index = FOCUS_NEXT;
                }
                break;
            default: break;
        }
    }
}

void
ui_event_play_or_del(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP:
                playlist_state.current_index =
                    (playlist_state.current_index - 1 + playlist_state.current_items) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_DOWN:
                playlist_state.current_index = (playlist_state.current_index + 1) % playlist_state.current_items;
                lv_group_focus_obj(ui_PlayList[playlist_state.current_index]);
                break;
            case LV_KEY_ENTER:
                if (playlist_state.current_item_mode == PLAY_MODE) {
                    char tempBuff[256];
                    sprintf(tempBuff, "%s",
                            lv_label_get_text(
                                ui_comp_get_child(ui_PlayList[playlist_state.current_index], UI_COMP_LISTITEM_1)));
                    //LV_LOG_USER("play %s", tempBuff);
                    SendMsg4UiMediaFilePlayReq(sendMsgQueId, (ROE_S8*)tempBuff);
                } else {
                    char tempBuff[256];
                    sprintf(tempBuff, "%s",
                            lv_label_get_text(
                                ui_comp_get_child(ui_PlayList[playlist_state.current_index], UI_COMP_LISTITEM_1)));
                    SendMsg4UiMediaFileDelReq(sendMsgQueId, (ROE_S8*)tempBuff);
                    //LV_LOG_USER("del %s", tempBuff);
                    cur_focus_index = FOCUS_DEL;
                }
                break;
            default: break;
        }
    }
}

void
play_list_display(ResponseGainMeidaFileList_st* fileInfo, ResponseFileInfo_st* fileList) {

    if (fileInfo->currentFileNum > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) {
        return;
    }

    // LV_LOG_USER("playlist_state.current_play_list:%d", playlist_state.current_play_list);

    if (playlist_state.current_play_list > 0) {
        for (int i = 9; i < (int)playlist_state.current_play_list + 9; i++) {
            lv_obj_delete(ui_PlayList[i]);
            ui_PlayList[i] = NULL;
        }
        playlist_state.current_play_list = 0;
    }

    for (int i = 9; i < fileInfo->currentFileNum + 9; i++) {
        char buf[256] = {0};
        ui_PlayList[i] = ui_listItem_create(ui_List_Container);
        lv_label_set_text(ui_comp_get_child(ui_PlayList[i], UI_COMP_LISTITEM_1), (const char*)fileList[i - 9].fileName);
        int64_t bytes = fileList[i - 9].fileSize;
        const char* units[] = {"B", "KB", "MB", "GB", "TB", "PB", "EB"};
        int uint_index = 0;
        double value = (double)bytes;
        while (uint_index < 6 && fabs(value) >= 1024.0) {
            value /= 1024.0;
            uint_index++;
        }
        lv_label_set_text_fmt(ui_comp_get_child(ui_PlayList[i], UI_COMP_LISTITEM_2), "%.2f%s", value,
                              units[uint_index]);
        uint32_t hours = fileList[i - 9].fileDuration / 3600;
        uint32_t mins = (fileList[i - 9].fileDuration % 3600) / 60;
        uint32_t secs = fileList[i - 9].fileDuration % 60;
        lv_label_set_text_fmt(ui_comp_get_child(ui_PlayList[i], UI_COMP_LISTITEM_3), "%02d:%02d:%02d", hours, mins,
                              secs);
        time_t fileTime = fileList[i - 9].fileCreateTime;
        struct tm* pTmInfo = localtime(&fileTime);
        strftime(buf, 256, "%Y-%m-%d %H:%M:%S", pTmInfo);
        lv_label_set_text_fmt(ui_comp_get_child(ui_PlayList[i], UI_COMP_LISTITEM_4), "%s", buf);
    }
    playlist_state.total_page_index = fileInfo->totalFileSize;
    if (playlist_state.total_page_index % UI_MAX_MEDIA_FILE_NUM_ONE_PAGE == 0) {
        playlist_state.total_page_index /= UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
    } else {
        playlist_state.total_page_index /= UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
        playlist_state.total_page_index += 1;
    }

    if (playlist_state.req_type == 2) {
        playlist_state.current_page_index--;
    } else if (playlist_state.req_type == 3) {
        playlist_state.current_page_index++;
    }
    if (fileInfo->currentFileNum == 0) {
        playlist_state.current_page_index = 0;
    }

    lv_label_set_text_fmt(ui_comp_get_child(ui_BTN7, UI_COMP_BTN_BTNL), "%d/%d", playlist_state.current_page_index,
                          playlist_state.total_page_index);
    ui_PlayList[fileInfo->currentFileNum + 9] = ui_BTN4;
    ui_PlayList[fileInfo->currentFileNum + 9 + 1] = ui_BTN5;
    ui_PlayList[fileInfo->currentFileNum + 9 + 2] = ui_BTN6;

    playlist_state.current_play_list = fileInfo->currentFileNum;
    playlist_state.current_items = 9 + playlist_state.current_play_list + 3;
    playlist_state.current_index = 0;
    lv_group_remove_all_objs(keypad_group);
    for (int i = 0; i < (int)playlist_state.current_items; i++) {
        lv_group_add_obj(keypad_group, ui_PlayList[i]);
    }

    for (int i = 9; i < (int)playlist_state.current_items - 3; i++) {
        lv_obj_add_event_cb(ui_PlayList[i], ui_event_play_or_del, LV_EVENT_ALL, NULL);
    }

    if (cur_focus_index == FOCUS_ALL) {
        playlist_state.current_index = 0;
        lv_group_focus_obj(ui_PlayList[0]);
    } else if (cur_focus_index == FOCUS_FIND) {
        playlist_state.current_index = 6;
        lv_group_focus_obj(ui_PlayList[6]);
    } else if (cur_focus_index == FOCUS_PREV) {
        playlist_state.current_index = fileInfo->currentFileNum + 9 + 1;
        lv_group_focus_obj(ui_PlayList[fileInfo->currentFileNum + 9 + 1]);
    } else if (cur_focus_index == FOCUS_NEXT) {
        playlist_state.current_index = fileInfo->currentFileNum + 9 + 2;
        lv_group_focus_obj(ui_PlayList[fileInfo->currentFileNum + 9 + 2]);
    } else if (cur_focus_index == FOCUS_DEL) {
        playlist_state.current_index = 9;
        lv_group_focus_obj(ui_PlayList[9]);
    }
}

void
un_play_list_display(void) {}

void
ui_MenuContent_10(void) {
    RequestFileList_st FileList;
    FileList.reqFileType = -1;
    FileList.timeInfo.year = 2024;
    FileList.timeInfo.month = 0;
    FileList.timeInfo.day = 0;
    FileList.timeInfo.hour = -1;
    FileList.timeInfo.minute = -1;
    FileList.timeInfo.second = -1;
    FileList.fileNo = 0;
    FileList.fileNum = 10;
    playlist_state.req_type = 1;
    playlist_state.current_page_index = 1;
    playlist_state.find_type = 2;
    SendMsg4UiGainMediaListReq(sendMsgQueId, &FileList);

    time_t rawtime;
    struct tm* timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);

    findDateTime.year = timeinfo->tm_year + 1900;
    findDateTime.month = timeinfo->tm_mon + 1;
    findDateTime.day = timeinfo->tm_mday;
    findDateTime.hour = timeinfo->tm_hour;
    findDateTime.minute = timeinfo->tm_min;

    lv_label_set_text_fmt(ui_PlayList[1], "%d", findDateTime.year);
    lv_label_set_text_fmt(ui_PlayList[2], "%02d", findDateTime.month);
    lv_label_set_text_fmt(ui_PlayList[3], "%02d", findDateTime.day);
    lv_label_set_text_fmt(ui_PlayList[4], "%02d", findDateTime.hour);
    lv_label_set_text_fmt(ui_PlayList[5], "%02d", findDateTime.minute);

    ui_object_set_themeable_style_property(ui_PlayList[7], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_border2);
    ui_object_set_themeable_style_property(ui_PlayList[7], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_border2);
    ui_object_set_themeable_style_property(ui_PlayList[8], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                           _ui_theme_color_board3);
    ui_object_set_themeable_style_property(ui_PlayList[8], LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                           _ui_theme_alpha_board3);

    ui_PlayList[9 + playlist_state.current_play_list] = ui_BTN4;
    ui_PlayList[9 + playlist_state.current_play_list + 1] = ui_BTN5;
    ui_PlayList[9 + playlist_state.current_play_list + 2] = ui_BTN6;

    playlist_state.current_items = 9 + playlist_state.current_play_list + 3;

    lv_group_remove_all_objs(keypad_group);
    for (int i = 0; i < (int)playlist_state.current_items; i++) {
        lv_group_add_obj(keypad_group, ui_PlayList[i]);
    }

    cur_focus_index = FOCUS_ALL;
    playlist_state.current_index = 0;
    playlist_state.current_item_mode = PLAY_MODE;
    playlist_state.current_item_state = NAVIGATION_STATE;

    _ui_screen_change(&ui_Playback_list_root, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0, &ui_Playback_list_screen_init);
}

//
// Created by 19108 on 25-8-1.
//

#include <math.h>
#include <stdio.h>
#include <time.h>

#include "ui_playlist.h"

#include "ui/core/types.h"
#include "ui/ipc/requests/request_sender.h"
#include "ui_playlist_thumb.h"
#include "msgNotify.h"
#include "ui_Hint.h"
#include "ui_MenuContent.h"

#include "ui/core/types.h"

extern int IMAGE_COUNT;

typedef enum { FOCUS_ALL, FOCUS_FIND, FOCUS_PREV, FOCUS_NEXT, FOCUS_DEL } focus_item;

PlayListState playlist_state = {.current_items = 0,
                                .current_index = 0,
                                .current_item_mode = PLAY_MODE,
                                .current_item_state = NAVIGATION_STATE,
                                .current_play_list = 0};

FindDateTime findDateTime;

int cur_focus_index = 0;

/* 缩略图卡片包装（与 ui_PlayList 同下标，表格视图下为 NULL）。 */
static ui_thumb_t* playlist_thumbs[UI_MAX_MEDIA_FILE_NUM_PER_PAGE];

/*
 * 当前页每条记录的文件名。
 *
 * 表格视图原先是从 label 文本回读文件名，caption 一旦被裁断就会删错文件；
 * 这里在填充时直接存一份，两种视图共用。
 */
static char playlist_files[UI_MAX_MEDIA_FILE_NUM_PER_PAGE][UI_THUMB_FILE_MAX];

bool
playlist_is_thumb_view(void) {
    return app_args.playback_view == PLAYBACK_VIEW_THUMBNAIL;
}

uint32_t
media_page_rows(void) {
    return playlist_is_thumb_view() ? (uint32_t)UI_MAX_MEDIA_FILE_NUM_THUMB_PAGE
                                    : (uint32_t)UI_MEDIA_PAGE_ROWS_TABLE;
}

/*
 * 带边条接法：960x720 画布放在 1280x720 的底层上，多出来的 320px 全在左右
 * 两条竖边（各 160）。垂直方向没有多余像素，底部那条 48px 的硬件按键条只能
 * 叠在画布最下面（ui_top_button.c，layer_top + BOTTOM_MID）。
 *
 * 所以内容区必须让出这 48px——主界面、自检、视频播放三页一直都是
 * set_h_res - 48，播放列表这里也一样，否则分页栏会被按键条盖住下边框。
 */
static bool
playlist_is_framed(void) {
    return args.res_is_same != 1;
}

lv_coord_t
playlist_page_height(void) {
    return playlist_is_framed() ? (lv_coord_t)args.set_h_res - UI_TOP_BUTTON_BOTTOM_H
                                : (lv_coord_t)args.set_h_res;
}

lv_coord_t
playlist_filter_y(void) {
    return playlist_is_framed() ? UI_PLAYLIST_FILTER_Y_FRAMED : UI_PLAYLIST_FILTER_Y;
}

lv_coord_t
playlist_grid_y(void) {
    return playlist_is_framed() ? UI_PLAYLIST_GRID_Y_FRAMED : UI_PLAYLIST_GRID_Y;
}

/*
 * 分页栏底距。带边条接法下页面底就是按键条顶，留 12px 即可；
 * 网格可用高度 = 672 - 68 - 12 - 36 = 556，3 行卡片占 531，上下各余 12.5。
 */
lv_coord_t
playlist_pager_bottom(void) {
    return playlist_is_framed() ? UI_PLAYLIST_PAGER_BOTTOM_FRAMED : UI_PLAYLIST_PAGER_BOTTOM;
}

void
playlist_view_layout_init(void) {
    if (!playlist_is_thumb_view()) {
        return;
    }

    /* 表头只有表格视图需要。 */
    if (ui_List_Header != NULL && lv_obj_is_valid(ui_List_Header)) {
        lv_obj_set_hidden(ui_List_Header, true);
    }

    ui_thumb_grid_init(ui_List_Container, args.set_w_res, playlist_page_height(), playlist_pager_bottom());
}

/*
 * 日期项的上下箭头是 8x5 的图片，而组件（view/components/ui_comp_dateitem.c）把容器
 * 定死在 45 高、箭头默认 hidden：在 1024x768 的屏上那点箭头几乎看不见，而且 hidden
 * 的子对象在 flex 里不占位，显隐一次整行会重新居中、数字框上下跳约 7px，
 * 看起来就像焦点丢了。这里按 zk1756/bs7535 的 pb_spin 改两处：
 *   1. 容器高度改成 LV_SIZE_CONTENT——放大后的「箭头 + 数字框 + 箭头」约 50 高，
 *      45 的定高会把它裁掉；
 *   2. 箭头常驻占位、只用透明度显隐，任何一帧都不改变布局。
 */
void
playlist_spin_prepare(lv_obj_t* item) {
    if (item == NULL || !lv_obj_is_valid(item)) {
        return;
    }

    lv_obj_set_height(item, LV_SIZE_CONTENT);

    lv_obj_t* add = ui_comp_get_child(item, UI_COMP_DATEITEM_ADD);
    lv_obj_t* sub = ui_comp_get_child(item, UI_COMP_DATEITEM_SUB);

    /* 素材只有 8x5，在 1024x768 的屏上几乎看不见；放大到 1.5 倍（约 12x8），
     * 与 zk1756 的 imageup.png（11x7）观感接近。 */
    if (add != NULL) {
        lv_obj_set_hidden(add, false);
        lv_image_set_scale(add, PLAYLIST_SPIN_ARROW_SCALE);
        lv_obj_set_style_opa(add, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (sub != NULL) {
        lv_obj_set_hidden(sub, false);
        lv_image_set_scale(sub, PLAYLIST_SPIN_ARROW_SCALE);
        lv_obj_set_style_opa(sub, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

/* 步进条的调整态：只切箭头透明度，任何一帧都不改变布局。 */
static void
playlist_spin_set_editing(lv_obj_t* item, bool editing) {
    if (item == NULL || !lv_obj_is_valid(item)) {
        return;
    }

    const lv_opa_t opa = editing ? LV_OPA_COVER : LV_OPA_TRANSP;
    lv_obj_t* add = ui_comp_get_child(item, UI_COMP_DATEITEM_ADD);
    lv_obj_t* sub = ui_comp_get_child(item, UI_COMP_DATEITEM_SUB);

    if (add != NULL) {
        lv_obj_set_style_opa(add, opa, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (sub != NULL) {
        lv_obj_set_style_opa(sub, opa, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

/*
 * 用系统时钟初始化筛选日期（也用来把设计稿里的 2025/12/30 换成今天的日期）。
 * 屏幕上没有这 5 个 label 时（还没建播放页）直接返回。
 */
void
playlist_sync_datetime_from_clock(void) {
    if (ui_PlayList[1] == NULL) {
        return;
    }

    time_t rawtime;
    struct tm* timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    if (timeinfo == NULL) {
        return;
    }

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
}

const char*
playlist_item_file(uint32_t item_index) {
    if (item_index >= UI_MAX_MEDIA_FILE_NUM_PER_PAGE) {
        return NULL;
    }
    return playlist_files[item_index];
}

void
playlist_release_items(void) {
    /* 屏幕销毁时调用：控件树随父对象一起删，这里只回收我们自己的解码缓冲。 */
    for (uint32_t i = 0; i < UI_MAX_MEDIA_FILE_NUM_PER_PAGE; i++) {
        if (playlist_thumbs[i] != NULL) {
            ui_thumb_free(playlist_thumbs[i]);
            playlist_thumbs[i] = NULL;
        }
    }
    playlist_state.current_play_list = 0;
}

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
                UiRequestGetMediaFileList FileList;
                FileList.requestedFileType = -1;
                FileList.year = 2024;
                FileList.month = 0;
                FileList.day = 0;
                FileList.hour = -1;
                FileList.minute = -1;
                FileList.second = -1;
                FileList.startIndex = 0;
                FileList.requestCount = (ROE_U8)media_page_rows();
                playlist_state.req_type = 1;
                playlist_state.current_page_index = 1;
                playlist_state.find_type = 2;
                UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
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
                            playlist_spin_set_editing(
                                lv_obj_get_parent(ui_PlayList[playlist_state.current_index]), true);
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
                            playlist_spin_set_editing(
                                lv_obj_get_parent(ui_PlayList[playlist_state.current_index]), false);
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
                UiRequestGetMediaFileList FileList;
                FileList.requestedFileType = -1;
                FileList.year = 2024;
                FileList.month = 0;
                FileList.day = 0;
                FileList.hour = -1;
                FileList.minute = -1;
                FileList.second = -1;
                FileList.startIndex = 0;
                FileList.requestCount = (ROE_U8)media_page_rows();
                playlist_state.find_type = 1;
                playlist_state.req_type = 1;
                playlist_state.current_page_index = 1;
                if (findDateTime.year == 2024) {
                    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
                } else if (findDateTime.month == 0) {
                    FileList.year = findDateTime.year;
                    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
                } else if (findDateTime.day == 0) {
                    FileList.year = findDateTime.year;
                    FileList.month = findDateTime.month;
                    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
                } else if (findDateTime.hour == -1) {
                    FileList.year = findDateTime.year;
                    FileList.month = findDateTime.month;
                    FileList.day = findDateTime.day;
                    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
                } else if (findDateTime.minute == -1) {
                    FileList.year = findDateTime.year;
                    FileList.month = findDateTime.month;
                    FileList.day = findDateTime.day;
                    FileList.hour = findDateTime.hour;
                    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
                } else {
                    FileList.year = findDateTime.year;
                    FileList.month = findDateTime.month;
                    FileList.day = findDateTime.day;
                    FileList.hour = findDateTime.hour;
                    FileList.minute = findDateTime.minute;
                    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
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
                /* 回到「回放」图标本身，不要用 ui_MP1I[7]：下标映射随 gnssCount
                 * 变（无 GNSS 时整体前移一位，见 msgNotify.c set_perpheral_data）。 */
                lv_group_focus_obj(ui_MP1I10);
                UiIpcSendExitPlaybackListRequest(global_parameters.send_msg_queue_id);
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
                    UiRequestGetMediaFileList FileList;
                    FileList.requestedFileType = -1;
                    if (playlist_state.find_type == 1) {
                        FileList.year = 2024;
                        FileList.month = 0;
                        FileList.day = 0;
                        FileList.hour = -1;
                        FileList.minute = -1;
                        FileList.second = -1;
                        if (findDateTime.year == 2024) {
                        } else if (findDateTime.month == 0) {
                            FileList.year = findDateTime.year;
                        } else if (findDateTime.day == 0) {
                            FileList.year = findDateTime.year;
                            FileList.month = findDateTime.month;
                        } else if (findDateTime.hour == -1) {
                            FileList.year = findDateTime.year;
                            FileList.month = findDateTime.month;
                            FileList.day = findDateTime.day;
                        } else if (findDateTime.minute == -1) {
                            FileList.year = findDateTime.year;
                            FileList.month = findDateTime.month;
                            FileList.day = findDateTime.day;
                            FileList.hour = findDateTime.hour;
                        } else {
                            FileList.year = findDateTime.year;
                            FileList.month = findDateTime.month;
                            FileList.day = findDateTime.day;
                            FileList.hour = findDateTime.hour;
                            FileList.minute = findDateTime.minute;
                        }
                    } else if (playlist_state.find_type == 2) {
                        FileList.year = 2024;
                        FileList.month = 0;
                        FileList.day = 0;
                        FileList.hour = -1;
                        FileList.minute = -1;
                        FileList.second = -1;
                    }
                    FileList.startIndex = (playlist_state.current_page_index - 1) * media_page_rows()
                                      - media_page_rows();
                    //LV_LOG_USER("fileNo %d", FileList.startIndex);
                    FileList.requestCount = (ROE_U8)media_page_rows();
                    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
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
                    UiRequestGetMediaFileList FileList;
                    FileList.requestedFileType = -1;
                    if (playlist_state.find_type == 1) {
                        FileList.year = 2024;
                        FileList.month = 0;
                        FileList.day = 0;
                        FileList.hour = -1;
                        FileList.minute = -1;
                        FileList.second = -1;
                        if (findDateTime.year == 2024) {
                        } else if (findDateTime.month == 0) {
                            FileList.year = findDateTime.year;
                        } else if (findDateTime.day == 0) {
                            FileList.year = findDateTime.year;
                            FileList.month = findDateTime.month;
                        } else if (findDateTime.hour == -1) {
                            FileList.year = findDateTime.year;
                            FileList.month = findDateTime.month;
                            FileList.day = findDateTime.day;
                        } else if (findDateTime.minute == -1) {
                            FileList.year = findDateTime.year;
                            FileList.month = findDateTime.month;
                            FileList.day = findDateTime.day;
                            FileList.hour = findDateTime.hour;
                        } else {
                            FileList.year = findDateTime.year;
                            FileList.month = findDateTime.month;
                            FileList.day = findDateTime.day;
                            FileList.hour = findDateTime.hour;
                            FileList.minute = findDateTime.minute;
                        }
                    } else if (playlist_state.find_type == 2) {
                        FileList.year = 2024;
                        FileList.month = 0;
                        FileList.day = 0;
                        FileList.hour = -1;
                        FileList.minute = -1;
                        FileList.second = -1;
                    }
                    FileList.startIndex = playlist_state.current_page_index * media_page_rows();
                    //LV_LOG_USER("fileNo %d", FileList.startIndex);
                    FileList.requestCount = (ROE_U8)media_page_rows();
                    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);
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
            case LV_KEY_ENTER: {
                /* current_index 是 ui_PlayList[] 的下标，数据条目从 9 开始。
                 * 文件名取自填充时保存的副本，不再从 label 文本回读
                 * （caption 在缩略图里会被 CLIP 裁断，回读会删错文件）。 */
                const uint32_t item_index = playlist_state.current_index - 9;
                const char* file = playlist_item_file(item_index);
                if (file == NULL || file[0] == '\0') {
                    break;
                }

                if (playlist_state.current_item_mode == PLAY_MODE) {
                    UiIpcSendPlayMediaFileRequest(global_parameters.send_msg_queue_id, (ROE_S8*)file);
                } else {
                    UiIpcSendDeleteMediaFileRequest(global_parameters.send_msg_queue_id, (ROE_S8*)file);
                    cur_focus_index = FOCUS_DEL;
                }
                break;
            }
            default: break;
        }
    }
}

void
play_list_display(const UiResponseGetMediaFileList* fileInfo, const UiMediaFileInfo* const* fileList) {

    const uint32_t rows = media_page_rows();
    if (fileInfo->fileCount > rows) {
        return;
    }

    /* 清掉上一页条目：先删控件树，再释放解码缓冲与包装结构，
     * 避免控件在销毁过程中还引用已经释放的图像数据。 */
    if (playlist_state.current_play_list > 0) {
        for (uint32_t i = 0; i < playlist_state.current_play_list; i++) {
            if (ui_PlayList[9 + i] != NULL) {
                lv_obj_delete(ui_PlayList[9 + i]);
                ui_PlayList[9 + i] = NULL;
            }
            if (playlist_thumbs[i] != NULL) {
                ui_thumb_free(playlist_thumbs[i]);
                playlist_thumbs[i] = NULL;
            }
        }
        playlist_state.current_play_list = 0;
    }

    for (uint32_t k = 0; k < fileInfo->fileCount; k++) {
        const int i = (int)k + 9;
        const UiMediaFileInfo* info = fileList[k];
        const char* name = (const char*)info->name;

        /* 保存完整文件名：缩略图的 caption 会被裁断，不能回读。 */
        snprintf(playlist_files[k], sizeof(playlist_files[k]), "%s", (name != NULL) ? name : "");

        uint32_t hours = info->duration / 3600;
        uint32_t mins = (info->duration % 3600) / 60;
        uint32_t secs = info->duration % 60;

        if (playlist_is_thumb_view()) {
            /* 时长文本：0 时长（照片）不显示角标。 */
            char dur[16];
            if (info->duration > 0) {
                snprintf(dur, sizeof(dur), "%02d:%02d:%02d", hours, mins, secs);
            } else {
                dur[0] = '\0';
            }

            ui_thumb_t* thumb = ui_thumb_create(ui_List_Container);
            if (thumb == NULL) {
                break;
            }
            ui_thumb_set(thumb, play_thumb_path, playlist_files[k], dur);
            playlist_thumbs[k] = thumb;
            ui_PlayList[i] = thumb->root;
            continue;
        }

        ui_PlayList[i] = ui_listItem_create(ui_List_Container);
        lv_label_set_text(ui_comp_get_child(ui_PlayList[i], UI_COMP_LISTITEM_1), playlist_files[k]);
        int64_t bytes = info->size;
        const char* units[] = {"B", "KB", "MB", "GB", "TB", "PB", "EB"};
        int uint_index = 0;
        double value = (double)bytes;
        while (uint_index < 6 && fabs(value) >= 1024.0) {
            value /= 1024.0;
            uint_index++;
        }
        lv_label_set_text_fmt(ui_comp_get_child(ui_PlayList[i], UI_COMP_LISTITEM_2), "%.2f%s", value,
                              units[uint_index]);
        lv_label_set_text_fmt(ui_comp_get_child(ui_PlayList[i], UI_COMP_LISTITEM_3), "%02d:%02d:%02d", hours, mins,
                              secs);
        time_t fileTime = info->createTime;
        struct tm* pTmInfo = localtime(&fileTime);
        char buf[64] = {0};
        if (pTmInfo != NULL) {
            strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", pTmInfo);
        }
        lv_label_set_text_fmt(ui_comp_get_child(ui_PlayList[i], UI_COMP_LISTITEM_4), "%s", buf);
    }
    playlist_state.total_page_index = fileInfo->totalCount;
    if (playlist_state.total_page_index % rows == 0) {
        playlist_state.total_page_index /= rows;
    } else {
        playlist_state.total_page_index /= rows;
        playlist_state.total_page_index += 1;
    }

    if (playlist_state.req_type == 2) {
        playlist_state.current_page_index--;
    } else if (playlist_state.req_type == 3) {
        playlist_state.current_page_index++;
    }
    if (fileInfo->fileCount == 0) {
        playlist_state.current_page_index = 0;
    }

    lv_label_set_text_fmt(ui_comp_get_child(ui_BTN7, UI_COMP_BTN_BTNL), "%d/%d", playlist_state.current_page_index,
                          playlist_state.total_page_index);
    ui_PlayList[fileInfo->fileCount + 9] = ui_BTN4;
    ui_PlayList[fileInfo->fileCount + 9 + 1] = ui_BTN5;
    ui_PlayList[fileInfo->fileCount + 9 + 2] = ui_BTN6;

    playlist_state.current_play_list = fileInfo->fileCount;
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
        playlist_state.current_index = fileInfo->fileCount + 9 + 1;
        lv_group_focus_obj(ui_PlayList[fileInfo->fileCount + 9 + 1]);
    } else if (cur_focus_index == FOCUS_NEXT) {
        playlist_state.current_index = fileInfo->fileCount + 9 + 2;
        lv_group_focus_obj(ui_PlayList[fileInfo->fileCount + 9 + 2]);
    } else if (cur_focus_index == FOCUS_DEL) {
        playlist_state.current_index = 9;
        lv_group_focus_obj(ui_PlayList[9]);
    }
}

void
un_play_list_display(void) {}

void
ui_MenuContent_10(void) {
    UiRequestGetMediaFileList FileList;
    FileList.requestedFileType = -1;
    FileList.year = 2024;
    FileList.month = 0;
    FileList.day = 0;
    FileList.hour = -1;
    FileList.minute = -1;
    FileList.second = -1;
    FileList.startIndex = 0;
    FileList.requestCount = (ROE_U8)media_page_rows();
    playlist_state.req_type = 1;
    playlist_state.current_page_index = 1;
    playlist_state.find_type = 2;
    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &FileList);

    playlist_sync_datetime_from_clock();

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

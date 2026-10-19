//
// Created by jinxing on 2026/1/14.
//

#include "playback_controller.h"
#include "lvgl/lvgl.h"
#include <math.h>
#include <string.h>
#include "playback_internal.h"
#include "ui_focus_manager.h"

FindDateTime find_date_time;
PlayListState playlist_state;
int cur_focus_index = 0;

static void clear_media_list_items(uint32_t media_count)
{
    ui_focus_group_clear();

    if(media_count > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) {
        media_count = UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
    }
    for(uint32_t i = PLAYLIST_MEDIA_FIRST_INDEX;
        i < PLAYLIST_MEDIA_FIRST_INDEX + media_count;
        i++) {
        if(ui_playback_focus_list[i] != NULL) {
            lv_obj_delete(ui_playback_focus_list[i]);
            ui_playback_focus_list[i] = NULL;
        }
    }
    playlist_state.current_play_list = 0;
}

static bool playback_controls_ready(void)
{
    if(keypad_group == NULL || ui_playback_list_container == NULL || ui_playback_btn_back == NULL || ui_playback_btn_prev_page == NULL ||
       ui_playback_btn_next_page == NULL || ui_play_bar_page == NULL) {
        return false;
    }

    for(uint32_t i = 0; i < 9U; i++) {
        if(ui_playback_focus_list[i] == NULL || !lv_obj_is_valid(ui_playback_focus_list[i])) return false;
    }
    return true;
}

static void add_playback_event(lv_obj_t * object, lv_event_cb_t callback, void * user_data)
{
    if(object == NULL || !lv_obj_is_valid(object) || callback == NULL) return;
    lv_obj_add_event_cb(object, callback, LV_EVENT_ALL, user_data);
}

void play_list_focus_index(uint32_t index)
{
    if(keypad_group == NULL || index >= playlist_state.current_items || ui_playback_focus_list[index] == NULL ||
       !lv_obj_is_valid(ui_playback_focus_list[index])) {
        return;
    }

    playlist_state.current_index = index;
    ui_focus_group_focus(ui_playback_focus_list[index]);
}

void play_list_focus_relative(int step)
{
    const uint32_t item_count = playlist_state.current_items;
    if(item_count == 0U || step == 0) return;

    int64_t index = (int64_t)playlist_state.current_index;
    const int64_t count = (int64_t)item_count;
    index = (index + step) % count;
    if(index < 0) index += count;

    for(uint32_t i = 0; i < item_count; i++) {
        uint32_t candidate = (uint32_t)index;
        if(ui_playback_focus_list[candidate] != NULL) {
            play_list_focus_index(candidate);
            return;
        }
        index = (index + (step > 0 ? 1 : -1)) % count;
        if(index < 0) index += count;
    }
}

void play_media_list_request_init(UiRequestGetMediaFileList * request, ROE_U32 startIndex)
{
    if(request == NULL) return;

    memset(request, 0, sizeof(*request));
    request->requestedFileType = -1;
    request->year = 2024;
    request->month = 0;
    request->day = 0;
    request->hour = -1;
    request->minute = -1;
    request->second = -1;
    request->startIndex = startIndex;
    request->requestCount = UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;

    if(playlist_state.find_type != 1) return;

    if(find_date_time.year == 2024) return;
    request->year = find_date_time.year;
    if(find_date_time.month == 0) return;
    request->month = find_date_time.month;
    if(find_date_time.day == 0) return;
    request->day = find_date_time.day;
    if(find_date_time.hour == -1) return;
    request->hour = find_date_time.hour;
    if(find_date_time.minute == -1) return;
    request->minute = find_date_time.minute;
}

void show_play_page(void)
{
    UiRequestGetMediaFileList get_media_file_list;
    time_t rawtime;
    struct tm * timeinfo;

    if(!playback_controls_ready()) {
        LV_LOG_ERROR("[MEDIA][INIT] playlist controls are not initialized");
        return;
    }

    playlist_state.req_type = 1;
    playlist_state.current_page_index = 1;
    playlist_state.find_type = 2;
    play_media_list_request_init(&get_media_file_list, 0);
    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &get_media_file_list);

    time(&rawtime);
    timeinfo = localtime(&rawtime);
    if(timeinfo == NULL) {
        LV_LOG_ERROR("[MEDIA][INIT] failed to get local time");
        return;
    }
    find_date_time.year = timeinfo->tm_year + 1900;
    find_date_time.month = timeinfo->tm_mon + 1;
    find_date_time.day = timeinfo->tm_mday;
    find_date_time.hour = timeinfo->tm_hour;
    find_date_time.minute = timeinfo->tm_min;

    lv_label_set_text_fmt(ui_playback_focus_list[1], "%d", find_date_time.year);
    lv_label_set_text_fmt(ui_playback_focus_list[2], "%02d", find_date_time.month);
    lv_label_set_text_fmt(ui_playback_focus_list[3], "%02d", find_date_time.day);
    lv_label_set_text_fmt(ui_playback_focus_list[4], "%02d", find_date_time.hour);
    lv_label_set_text_fmt(ui_playback_focus_list[5], "%02d", find_date_time.minute);

    lv_obj_set_style_border_color(ui_playback_focus_list[7], lv_color_hex(0x37F6FA), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_playback_focus_list[7], 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_border_color(ui_playback_focus_list[8], lv_color_hex(0x708383), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_playback_focus_list[8], 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_playback_focus_list[PLAYLIST_MEDIA_FIRST_INDEX + playlist_state.current_play_list] = ui_playback_btn_back;
    ui_playback_focus_list[PLAYLIST_MEDIA_FIRST_INDEX + playlist_state.current_play_list + 1] = ui_playback_btn_prev_page;
    ui_playback_focus_list[PLAYLIST_MEDIA_FIRST_INDEX + playlist_state.current_play_list + 2] = ui_playback_btn_next_page;

    playlist_state.current_items = PLAYLIST_MEDIA_FIRST_INDEX + playlist_state.current_play_list +
                                   PLAYLIST_ACTION_ITEM_COUNT;
    ui_focus_group_set(ui_playback_focus_list, playlist_state.current_items);

    cur_focus_index = FOCUS_ALL;
    playlist_state.current_index = 0;
    playlist_state.current_item_mode = PLAY_MODE;
    g_app.play_page_flag = 1;
    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(g_app.reticle_state[i] == 1) {
            lv_obj_set_hidden(ui_reticle_overlay_boxes[i], true);
        }
    }
    lv_screen_load(ui_file_mgr_page);
}

void hidden_play_page(void)
{
    lv_obj_t * objects[] = {
        ui_rowstandby, ui_rowcompasscalibration, ui_rowdeadpixel,
        ui_rowstatusbar, ui_rowdeletefile, ui_rowsetting,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_rowdeletefile);
    g_app.play_page_flag = 0;
    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(g_app.reticle_state[i] == 1) {
            lv_obj_set_hidden(ui_reticle_overlay_boxes[i], false);
        }
    }

    lv_screen_load(ui_main_page);
}


int8_t get_days_in_month(int year, int month)
{
    switch(month) {
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    case 2: {
        // 判断闰年：能被4整除但不能被100整除，或能被400整除
        if((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
            return 29;
        }
        return 28;
    }
    default:
        return 31;
    }
}

void play_list_display(UiResponseGetMediaFileList * file_list, UiMediaFileInfo ** file_info)
{
    if(file_list == NULL || file_info == NULL || ui_playback_list_container == NULL || keypad_group == NULL ||
       ui_playback_btn_back == NULL || ui_playback_btn_prev_page == NULL || ui_playback_btn_next_page == NULL) {
        LV_LOG_ERROR("[MEDIA][UI][DROP] playlist objects are not initialized");
        return;
    }
    if(file_list->fileCount > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) {
        LV_LOG_WARN("[MEDIA][UI][DROP] invalid file count:%u", (unsigned)file_list->fileCount);
        return;
    }
    for(ROE_U8 i = 0; i < file_list->fileCount; i++) {
        if(file_info[i] == NULL) {
            LV_LOG_WARN("[MEDIA][UI][DROP] null file info index:%u", (unsigned)i);
            return;
        }
    }

    clear_media_list_items(playlist_state.current_play_list);
    LV_LOG_USER("fileList->fileCount:%d, fileList->totalCount:%d", file_list->fileCount, file_list->totalCount);
    for(uint32_t i = PLAYLIST_MEDIA_FIRST_INDEX;
        i < (uint32_t)file_list->fileCount + PLAYLIST_MEDIA_FIRST_INDEX;
        i++) {
        char fileName[256] = {0};
        ROE_SIZE nameLength = file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->nameLength;
        if(nameLength >= sizeof(fileName)) {
            nameLength = sizeof(fileName) - 1U;
        }
        memcpy(fileName, file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->name, nameLength);
        fileName[nameLength] = '\0';
        LV_LOG_USER("%d %lld %d %d %s",
                    file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->type,
                    file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->size,
                    file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->duration,
                    file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->createTime,
                    fileName);
        char buf[256] = {0};
        ui_playback_focus_list[i] = ui_list_item_create(ui_playback_list_container);
        if(ui_playback_focus_list[i] == NULL) {
            LV_LOG_ERROR("[MEDIA][UI][DROP] create playlist item failed index:%u",
                         (unsigned)(i - PLAYLIST_MEDIA_FIRST_INDEX));
            clear_media_list_items((uint32_t)(i - PLAYLIST_MEDIA_FIRST_INDEX + 1));
            return;
        }
        lv_obj_t * name_label = ui_comp_get_child(ui_playback_focus_list[i], UI_COMP_LISTITEM_1);
        lv_obj_t * size_label = ui_comp_get_child(ui_playback_focus_list[i], UI_COMP_LISTITEM_2);
        lv_obj_t * duration_label = ui_comp_get_child(ui_playback_focus_list[i], UI_COMP_LISTITEM_3);
        lv_obj_t * date_label = ui_comp_get_child(ui_playback_focus_list[i], UI_COMP_LISTITEM_4);
        if(name_label == NULL || size_label == NULL || duration_label == NULL || date_label == NULL) {
            LV_LOG_ERROR("[MEDIA][UI][DROP] playlist item children missing index:%u",
                         (unsigned)(i - PLAYLIST_MEDIA_FIRST_INDEX));
            clear_media_list_items((uint32_t)(i - PLAYLIST_MEDIA_FIRST_INDEX + 1));
            return;
        }
        lv_label_set_text(name_label, fileName);
        int64_t bytes = file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->size;
        const char * units[] = {"B", "KB", "MB", "GB", "TB", "PB", "EB"};
        int unit_index = 0;
        double value = (double)bytes;
        while(unit_index < 6 && fabs(value) >= 1024.0) {
            value /= 1024.0;
            unit_index++;
        }
        lv_label_set_text_fmt(size_label, "%.2f%s", value, units[unit_index]);
        int32_t duration = file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->duration;
        if(duration < 0) duration = 0;
        uint32_t hours = (uint32_t)duration / 3600U;
        uint32_t mins = ((uint32_t)duration % 3600U) / 60U;
        uint32_t secs = (uint32_t)duration % 60U;
        lv_label_set_text_fmt(duration_label, "%02d:%02d:%02d", hours, mins, secs);
        time_t file_time = file_info[i - PLAYLIST_MEDIA_FIRST_INDEX]->createTime;
        struct tm * tm_info = localtime(&file_time);
        if(tm_info != NULL) {
            strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm_info);
        } else {
            lv_snprintf(buf, sizeof(buf), "----");
        }
        lv_label_set_text_fmt(date_label, "%s", buf);
    }
    playlist_state.total_page_index = file_list->totalCount;
    if(playlist_state.total_page_index % UI_MAX_MEDIA_FILE_NUM_ONE_PAGE == 0) {
        playlist_state.total_page_index /= UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
    } else {
        playlist_state.total_page_index /= UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
        playlist_state.total_page_index += 1;
    }

    if(playlist_state.req_type == 2) {
        playlist_state.current_page_index--;
    } else if(playlist_state.req_type == 3) {
        playlist_state.current_page_index++;
    }
    if(file_list->fileCount == 0) {
        playlist_state.current_page_index = 0;
    }

    if(ui_playback_page_indicator != NULL) {
        lv_obj_t * page_label = ui_comp_get_child(ui_playback_page_indicator, UI_COMP_BTN_BTNL);
        if(page_label != NULL) {
            lv_label_set_text_fmt(page_label,
                                  "%d/%d",
                                  playlist_state.current_page_index,
                                  playlist_state.total_page_index);
        }
    }
    ui_playback_focus_list[file_list->fileCount + PLAYLIST_MEDIA_FIRST_INDEX] = ui_playback_btn_back;
    ui_playback_focus_list[file_list->fileCount + PLAYLIST_MEDIA_FIRST_INDEX + 1] = ui_playback_btn_prev_page;
    ui_playback_focus_list[file_list->fileCount + PLAYLIST_MEDIA_FIRST_INDEX + 2] = ui_playback_btn_next_page;

    playlist_state.current_play_list = file_list->fileCount;
    playlist_state.current_items = PLAYLIST_MEDIA_FIRST_INDEX + playlist_state.current_play_list + PLAYLIST_ACTION_ITEM_COUNT;
    playlist_state.current_index = 0;
    ui_focus_group_set(ui_playback_focus_list, playlist_state.current_items);
    LV_LOG_USER("playlist_state.current_items:%d", playlist_state.current_items);
    for(uint32_t i = PLAYLIST_MEDIA_FIRST_INDEX;
        i < playlist_state.current_items - PLAYLIST_ACTION_ITEM_COUNT;
        i++) {
        if(ui_playback_focus_list[i] != NULL) {
            add_playback_event(ui_playback_focus_list[i], ui_event_playback_item_activate, NULL);
        }
    }

    if(cur_focus_index == FOCUS_ALL) {
        play_list_focus_index(0);
    } else if(cur_focus_index == FOCUS_FIND) {
        play_list_focus_index(6);
    } else if(cur_focus_index == FOCUS_PREV) {
        play_list_focus_index(file_list->fileCount + PLAYLIST_MEDIA_FIRST_INDEX + 1);
    } else if(cur_focus_index == FOCUS_NEXT) {
        play_list_focus_index(file_list->fileCount + PLAYLIST_MEDIA_FIRST_INDEX + 2);
    } else if(cur_focus_index == FOCUS_DEL) {
        play_list_focus_index(PLAYLIST_MEDIA_FIRST_INDEX);
    }
}

void play_event_init(void)
{
    ui_playback_focus_list[0] = ui_playback_filter_clear;
    ui_playback_focus_list[1] = ui_comp_get_child(ui_playback_filter_year, UI_COMP_DATEITEM_NUM);
    ui_playback_focus_list[2] = ui_comp_get_child(ui_playback_filter_month, UI_COMP_DATEITEM_NUM);
    ui_playback_focus_list[3] = ui_comp_get_child(ui_playback_filter_day, UI_COMP_DATEITEM_NUM);
    ui_playback_focus_list[4] = ui_comp_get_child(ui_playback_filter_hour, UI_COMP_DATEITEM_NUM);
    ui_playback_focus_list[5] = ui_comp_get_child(ui_playback_filter_minute, UI_COMP_DATEITEM_NUM);
    ui_playback_focus_list[6] = ui_playback_btn_search;
    ui_playback_focus_list[7] = ui_playback_btn_play_mode;
    ui_playback_focus_list[8] = ui_playback_btn_delete_mode;

    add_playback_event(ui_playback_focus_list[0], ui_event_playback_filter_clear, ui_playback_focus_list[0]);
    for(int i = 1; i < 6; i++) {
        add_playback_event(ui_playback_focus_list[i], ui_event_playback_filter_field, ui_playback_focus_list[i]);
    }

    add_playback_event(ui_playback_focus_list[6], ui_event_playback_search, ui_playback_focus_list[6]);
    add_playback_event(ui_playback_focus_list[7], ui_event_playback_mode_play, ui_playback_focus_list[7]);
    add_playback_event(ui_playback_focus_list[8], ui_event_playback_mode_delete, ui_playback_focus_list[8]);
    add_playback_event(ui_playback_btn_back, ui_event_playback_back, ui_playback_btn_back);
    add_playback_event(ui_playback_btn_prev_page, ui_event_playback_prev_page, ui_playback_btn_prev_page);
    add_playback_event(ui_playback_btn_next_page, ui_event_playback_next_page, ui_playback_btn_next_page);
    add_playback_event(ui_play_bar_page, ui_event_playbar_key, ui_play_bar_page);
}

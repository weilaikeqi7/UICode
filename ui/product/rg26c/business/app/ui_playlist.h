//
// Created by 19108 on 25-8-1.
//

#ifndef UI_PLAYLIST_H
#define UI_PLAYLIST_H

#include "ui.h"
#include "ipcMsgQue4UiTypeResponse.h"

enum mode { PLAY_MODE, DEL_MODE };

typedef struct {
    uint32_t current_items;     // 当前播放项数目
    uint32_t current_index;     // 当前播放项索引
    uint32_t current_play_list; // 当前播放列表
    uint8_t current_item_mode;  // 当前播放项模式
    uint8_t current_item_state; // 当前播放项状态 (NAVIGATION/SELECT)
    int32_t total_items;    //总数量
    uint32_t total_page_index;
    int32_t current_page_index;
    uint8_t req_type;   //当前请求类型
    uint8_t find_type;  //当前搜索类型
} PlayListState;

typedef struct {
    int16_t year;
    int8_t month;
    int8_t day;
    int8_t hour;
    int8_t minute;
} FindDateTime;

extern PlayListState playlist_state;

void ui_MenuContent_10(void);
void play_list_display(ResponseGainMeidaFileList_st* fileInfo, ResponseFileInfo_st* fileList);
void un_play_list_display(void);
void ui_event_PlayList_1(lv_event_t* e);
void ui_event_PlayList_1_5(lv_event_t* e);
void ui_event_PlayList_6(lv_event_t* e);
void ui_event_PlayList_7(lv_event_t* e);
void ui_event_PlayList_8(lv_event_t* e);
void ui_event_PlayList_back(lv_event_t* e);
void ui_event_PlayList_prev(lv_event_t* e);
void ui_event_PlayList_next(lv_event_t* e);
#endif //UI_PLAYLIST_H

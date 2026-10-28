//
// Created by 19108 on 25-8-1.
//

#ifndef UI_PLAYLIST_H
#define UI_PLAYLIST_H

#include "ui.h"
#include "ui/ipc/protocol/response_types.h"

/*
 * 播放列表版面常量（界面布局，与协议无关）。
 *
 * 原先定义在 protocol/ipcMsgQue4UiTypeCommon.h 里，属于放错位置：
 * 协议副本只该描述报文，版面跟着界面走。
 *
 * 注意别再定义 UI_MAX_MEDIA_FILE_NUM_ONE_PAGE —— 共享的
 * ui/ipc/protocol/protocol.h 用这个名字表示「报文单页容量」（12），
 * 同名会让取值依赖 include 顺序。所以表格页容量叫 UI_MEDIA_PAGE_ROWS_TABLE。
 */
#define UI_MEDIA_PAGE_ROWS_TABLE         10
#define UI_MAX_MEDIA_FILE_NUM_THUMB_PAGE 12
#define UI_MAX_MEDIA_FILE_NUM_PER_PAGE   12

/* 缩略图网格 4 列 x 3 行。 */
#define UI_MEDIA_THUMB_COLUMNS 4
#define UI_MEDIA_THUMB_ROWS    3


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

/*
 * 播放页纵向版面（画布坐标，单位 px）。
 * ui_Playback_list.c 里各控件的 y 偏移直接引用这几个值，改一处即可整体上移/下移。
 *
 *   y=16 起：筛选栏 + 播放/删除模式按钮（RG26C 没有「N Storage Files.」那行，
 *            所以比其他两个产品上提了 36px，把高度让给缩略图网格）
 *   y=68 起：列表/网格容器
 *   底部   ：分页栏离页面底的距离，见 playlist_pager_bottom()
 *
 * UI_PLAYLIST_FILTER_GAP 是筛选行内各控件之间的横向间距。原先这行 pad_column=0，
 * 控件紧贴在一起；改为 6，与另两个产品的 PB_FILTER_GAP 一致（分隔符「-」「:」
 * 正好贴着两侧数字，读起来是 2025-12-30 这样的整体）。
 */
#define UI_PLAYLIST_FILTER_Y     16
#define UI_PLAYLIST_GRID_Y       68
#define UI_PLAYLIST_PAGER_H      36
#define UI_PLAYLIST_FILTER_GAP   6

/* 分页栏底距：全屏接法页面就是整块画布，留 40 更透气；
 * 带边条接法页面高度先扣掉 48px 给硬件按键条，垂直余量只有 37px，
 * 用 40 会把缩略图网格压到装不下 3 行（会盖住最后一行文件名），所以仍用 16。 */
#define UI_PLAYLIST_PAGER_BOTTOM       40
#define UI_PLAYLIST_PAGER_BOTTOM_FRAME 16

/* 播放页可用高度：带边条接法（960x720 画布配 1280x768 底层）要扣掉 48px 按键条。 */
lv_coord_t playlist_page_height(void);

/* 分页栏底距，随接法不同（见上面两个宏的说明）。 */
lv_coord_t playlist_pager_bottom(void);

/* 当前视图每页条数：缩略图 12（4x3），表格 10。 */
uint32_t media_page_rows(void);

/* 当前是否为缩略图视图（默认是）。 */
bool playlist_is_thumb_view(void);

/*
 * 按视图模式配置播放列表容器，屏幕创建完调用一次。
 * 缩略图视图会把表头隐藏、容器改成 4x3 网格；表格视图保持屏幕里的默认列布局。
 */
void playlist_view_layout_init(void);

void ui_MenuContent_10(void);

/* 第 item_index 条（0 基，不含顶部固定控件）的完整文件名；越界返回 NULL。 */
const char* playlist_item_file(uint32_t item_index);

/* 释放缩略图解码缓冲（屏幕销毁时调用，控件树由父对象负责）。 */
void playlist_release_items(void);
void play_list_display(const UiResponseGetMediaFileList* fileInfo,
                    const UiMediaFileInfo* const* fileList);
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

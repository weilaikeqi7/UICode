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
 * 屏幕创建时按接法二选一，统一走 playlist_filter_y()/playlist_grid_y()/
 * playlist_pager_bottom()，不要在控件代码里直接写宏。
 *
 * 全屏接法（画布=底层，无按键条）：
 *   y=28 起：筛选栏 + 播放/删除模式按钮（RG26C 没有「N Storage Files.」那行，
 *            但顶部要留出呼吸空间）
 *   y=80 起：列表/网格容器（与筛选栏保持 52px 间距，容纳按钮高度 + 间隔）
 *   底部   ：分页栏离页面底 40px
 *
 * 带边条接法（960x720 画布 + 1280x720 底层）：底部 48px 被硬件按键条压住
 * （见 UI_TOP_BUTTON_BOTTOM_H），可用高度只剩 672。为了让 3 行 204x153 的
 * 缩略图仍然放得下，整行内容上移 12px（筛选栏与网格的 52px 间距不变），
 * 分页栏底距收到 12px。纵向余量 12.5px，与全屏接法的观感接近。
 *
 * UI_PLAYLIST_FILTER_GAP 是筛选行内各控件之间的横向间距。原先这行 pad_column=0，
 * 控件紧贴在一起；改为 6，与另两个产品的 PB_FILTER_GAP 一致（分隔符「-」「:」
 * 正好贴着两侧数字，读起来是 2025-12-30 这样的整体）。
 */
#define UI_PLAYLIST_FILTER_Y     28
#define UI_PLAYLIST_GRID_Y       80
#define UI_PLAYLIST_PAGER_H      36
#define UI_PLAYLIST_PAGER_BOTTOM 40
#define UI_PLAYLIST_FILTER_GAP   6

#define UI_PLAYLIST_FILTER_Y_FRAMED     (UI_PLAYLIST_FILTER_Y - 12)
#define UI_PLAYLIST_GRID_Y_FRAMED       (UI_PLAYLIST_GRID_Y - 12)
#define UI_PLAYLIST_PAGER_BOTTOM_FRAMED 12

/* 日期项上下箭头的缩放倍数（256 = 原尺寸）。素材 up-1/down-1.png 只有 8x5，
 * 原样显示几乎看不见，放大 1.5 倍约 12x8，与 zk1756 的 imageup.png（11x7）接近。 */
#define PLAYLIST_SPIN_ARROW_SCALE 384

/* 播放页可用高度。带边条接法要减去底部按键条的 48px（按键条叠在画布上，
 * 不是画在画布之外），与主界面/自检/视频播放三页的算法一致。 */
lv_coord_t playlist_page_height(void);

/* 筛选栏 / 网格容器的 y 偏移、分页栏底距：带边条接法用另一组值。 */
lv_coord_t playlist_filter_y(void);
lv_coord_t playlist_grid_y(void);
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

/*
 * 日期项的步进条准备：让上下箭头常驻占位（初始透明）、容器高度改成内容自适应。
 * 屏幕创建完、量行高之前调用，传入 ui_DateItem 本身（不是里面的数字 label）。
 */
void playlist_spin_prepare(lv_obj_t* item);

/*
 * 用系统时钟初始化筛选日期（年/月/日/时/分）。
 * 进入播放页时调用；屏幕还没建好时直接返回。
 */
void playlist_sync_datetime_from_clock(void);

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

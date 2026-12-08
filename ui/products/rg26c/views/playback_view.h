/*
 * playback_view.h —— 回放页被动视图
 *
 * 两块屏：列表屏（过滤栏 + 表格/缩略图双视图条目池 + 分页栏）与
 * 视频播放屏（透明底，视频由硬件直出，仅叠加操作提示条）。
 * 条目池按启动形态预创建其中一套，set_items 复用填充；缩略图经 kit
 * ui_thumb_load_to_image 在 UI 线程同步 TJPGD 解码为 RGB888 堆缓冲，
 * 隐藏/销毁前须 ui_thumb_release 先解绑图像源再释放堆内存，防 UAF 与泄漏。
 * 焦点槽位→对象的映射由 focus_obj_at/focus_count 提供，
 * 导航语义全部在 features/playback_ctrl.c，本层不发 IPC、不处理按键。
 */
#ifndef RG26C_VIEWS_PLAYBACK_VIEW_H
#define RG26C_VIEWS_PLAYBACK_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/products/rg26c/state/rg_state.h"
#include "ui/products/rg26c/views/components.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 控制器组装好的一行显示数据（字符串已格式化，视图直接贴） */
typedef struct {
    char    file[64];
    char    thumb_path[600];
    char    size[24];
    char    duration[16];
    char    time[32];
    uint8_t media_type; /* 0=photo, 1=video */
} rg_pb_view_item_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * cells[4];
} rg_pb_table_row_t;

/* 缩略图卡片：img_slot 保存经 kit ui_thumb_load_to_image 在 UI 线程同步
 * TJPGD 解码得到的 RGB888 堆缓冲；隐藏/销毁前须 ui_thumb_release 先解绑图像源
 * 再释放堆内存，防 UAF 与泄漏 */
typedef struct {
    lv_obj_t *       root;
    lv_obj_t *       card;
    lv_obj_t *       thumb;
    lv_obj_t *       caption;
    lv_obj_t *       duration;
    ui_thumb_image_t img_slot;
} rg_pb_thumb_card_t;

typedef struct {
    bool is_thumb_view;

    /* 1. 回放列表屏（screen / page，对应原工程 ui_Playback_list_root） */
    lv_obj_t *     screen;
    lv_obj_t *     page;
    lv_obj_t *     filter_bar;
    rg_pb_btn_t    btn_all;
    rg_date_spin_t spins[5];
    rg_pb_btn_t    btn_search;
    rg_pb_btn_t    btn_mode_play;
    rg_pb_btn_t    btn_mode_delete;

    lv_obj_t *         list_container;
    lv_obj_t *         table_header;
    lv_obj_t *         table_header_cells[4];
    rg_pb_table_row_t  table_rows[RG_PB_TABLE_MAX_ROWS];
    rg_pb_thumb_card_t thumb_cards[RG_PB_THUMB_MAX_ROWS];

    lv_obj_t *  pager_bar;
    rg_pb_btn_t btn_back;
    rg_pb_btn_t btn_prev;
    rg_pb_btn_t btn_page;
    rg_pb_btn_t btn_next;

    lv_obj_t *  delete_dialog;
    lv_obj_t *  delete_text;
    lv_obj_t *  delete_ok;
    lv_obj_t *  delete_cancel;

    /* 2. 视频播放屏（video_screen / video_page，对应原工程 ui_Video_playback_root） */
    lv_obj_t * video_screen;
    lv_obj_t * video_page;
    lv_obj_t * play_bar;
    lv_obj_t * play_prev;
    lv_obj_t * play_stop;
    lv_obj_t * play_next;
} rg_playback_view_t;

void rg_playback_view_init(rg_playback_view_t * v, const rg_state_t * st);
void rg_playback_view_deinit(rg_playback_view_t * v);
void rg_playback_view_relocalize(rg_playback_view_t * v, const rg_state_t * st);

void rg_playback_view_sync_filters(rg_playback_view_t * v, const ui_media_browser_state_t * pb);
void rg_playback_view_refresh_modes(rg_playback_view_t * v, const ui_media_browser_state_t * pb);
void rg_playback_view_update_pager(rg_playback_view_t * v, const ui_media_browser_state_t * pb);
void rg_playback_view_set_items(rg_playback_view_t * v,
                                const rg_pb_view_item_t * items,
                                uint16_t count);
void rg_playback_view_show_delete_dialog(rg_playback_view_t * v, const char * filename);
void rg_playback_view_hide_delete_dialog(rg_playback_view_t * v);

/* 焦点槽位→LVGL 对象映射：0=全部 1..5=步进框 6=搜索 7/8=模式
 * 9..9+cnt-1=条目，其后=返回/上一页/下一页；v/st 为 NULL 返回 NULL，槽位越界兜底返回 btn_all.root */
lv_obj_t * rg_playback_view_focus_obj_at(rg_playback_view_t * v,
                                         const rg_state_t * st,
                                         uint8_t focus_idx);
/* 当前槽位总数 = 9 + 页内条目数 + 3（返回/上一页/下一页） */
uint8_t rg_playback_view_focus_count(const rg_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_PLAYBACK_VIEW_H */

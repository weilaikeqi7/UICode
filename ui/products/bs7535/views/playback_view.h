/*
 * playback_view.h —— BS7535 回放视图：文件列表屏（表格/缩略图双形态）+ 播放条屏。
 *
 * 呈现内容：存储计数、日期时间过滤栏、预览/删除模式按钮、文件列表、分页栏；
 *           全屏播放时叠加的半透明播放条（上一曲/停止/下一曲）。
 * 交互关系：features/playback_ctrl.c 驱动 —— 分页/过滤状态来自
 *           ui/kit/media_browser 纯函数状态机，文件列表由 IPC 响应（0x03）填充；
 *           视图只提供句柄与刷新接口，焦点组经 rebuild_focus 事务重建。
 * 生命周期：bs_views_init 创建两块独立 screen（不挂 main_screen），
 *           bs_playback_view_deinit 释放缩略图解码缓存并删除两屏。
 *
 * 性能约定：LVGL 控件行/卡片全部预分配成池（表格翻页零分配；缩略图模式解码
 *           RGB888 像素缓冲按需分配并在释放/隐藏时回收）。
 */
#ifndef BS7535_PLAYBACK_VIEW_H
#define BS7535_PLAYBACK_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/products/bs7535/state/bs_state.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 每页容量：表格 10 行；缩略图 4 列 x 3 行 = 12 张（12 即协议单页上限） */
#define BS_PB_TABLE_MAX_ROWS 10U
#define BS_PB_THUMB_MAX_ROWS 12U
#define BS_PB_MAX_ITEMS      12U

/* 通用按钮：highlighted 是"模式选中"态（青边框），与焦点态（青字+青边框）独立 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    bool       highlighted;
} bs_pb_btn_t;

/* 过滤数字框：field 标识年/月/日/时/分；编辑态记录在 value 的 USER_1 位 */
typedef struct {
    lv_obj_t *              root;
    lv_obj_t *              up;
    lv_obj_t *              value;
    lv_obj_t *              down;
    ui_media_filter_field_t field;
} bs_pb_spin_t;

/* 表格行：4 列 = 文件名/大小/时长/时间，焦点落在整行 root 上 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * cells[4];
} bs_pb_table_row_t;

/* 缩略图卡片：img_slot 持有 TJPGD 解码出的 RGB888 堆缓冲（控件只引用不拷贝），
 * 翻页/删屏前必须经 ui_thumb_release 先解绑再释放，防 UAF 与泄漏 */
typedef struct {
    lv_obj_t *       root;
    lv_obj_t *       card;
    lv_obj_t *       thumb;
    lv_obj_t *       duration;
    lv_obj_t *       caption;
    ui_thumb_image_t img_slot;
} bs_pb_thumb_card_t;

typedef struct {
    char    file[UI_IPC_FILENAME_MAX];
    char    size[24];
    char    duration[24];
    char    time[32];
    char    thumb_path[UI_THUMB_PATH_MAX];
    uint8_t media_type; /* 0=photo, 1=video, 2=audio */
} bs_pb_view_item_t;

/* 视图总句柄：is_thumb_view 由启动参数决定，两种列表形态只预建其一 */
typedef struct {
    bool       is_thumb_view;
    lv_obj_t * screen;
    lv_obj_t * storage_label;

    /* 过滤栏 */
    lv_obj_t *   filter_bar;
    bs_pb_btn_t  btn_all;
    bs_pb_spin_t spins[5]; /* YEAR, MONTH, DAY, HOUR, MINUTE */
    bs_pb_btn_t  btn_search;

    /* 模式栏 */
    bs_pb_btn_t btn_mode_play;
    bs_pb_btn_t btn_mode_delete;

    /* 列表容器 + 预分配池（零翻页 malloc/del） */
    lv_obj_t *         list_container;
    lv_obj_t *         table_header;
    lv_obj_t *         table_header_cells[4];
    bs_pb_table_row_t  table_rows[BS_PB_TABLE_MAX_ROWS];
    bs_pb_thumb_card_t thumb_cards[BS_PB_THUMB_MAX_ROWS];
    uint16_t           active_count;

    /* 分页栏 */
    lv_obj_t *  pager_bar;
    bs_pb_btn_t btn_back;
    bs_pb_btn_t btn_prev;
    bs_pb_btn_t indicator;
    bs_pb_btn_t btn_next;

    /* 播放条屏幕 (PlayBar) */
    lv_obj_t * playbar_screen;
    lv_obj_t * playbar_panel;
    lv_obj_t * playbar_prev;
    lv_obj_t * playbar_stop;
    lv_obj_t * playbar_next;
} bs_playback_view_t;

void bs_playback_view_init(bs_playback_view_t * v, const bs_state_t * st);
void bs_playback_view_deinit(bs_playback_view_t * v);
void bs_playback_view_relocalize(bs_playback_view_t * v, const bs_state_t * st);

void bs_playback_view_set_btn_highlight(bs_pb_btn_t * btn, bool highlighted);
void bs_playback_view_set_spin_editing(bs_pb_spin_t * spin, bool editing);
bool bs_playback_view_is_spin_editing(const bs_pb_spin_t * spin);

/* ---- 状态刷新接口：均由 playback_ctrl 在 IPC 响应（0x03）/按键处理后调用 ---- */
void bs_playback_view_update_storage(bs_playback_view_t * v, uint32_t total_files);
void bs_playback_view_update_pager(bs_playback_view_t * v, const ui_media_browser_state_t * pb);
void bs_playback_view_refresh_modes(bs_playback_view_t * v, const ui_media_browser_state_t * pb);
void bs_playback_view_sync_filters(bs_playback_view_t * v, const ui_media_browser_state_t * pb);
/* 用一页数据填充预分配池：多余槽位隐藏（缩略图槽同时释放解码缓冲） */
void bs_playback_view_set_items(bs_playback_view_t * v,
                                const bs_pb_view_item_t * items,
                                uint16_t count);

/* 数据索引 ↔ 焦点对象 双向映射：控制器据此定位当前行/恢复焦点 */
lv_obj_t * bs_playback_view_item_obj(const bs_playback_view_t * v, uint16_t idx);
int16_t bs_playback_view_index_of_obj(const bs_playback_view_t * v, const lv_obj_t * obj);
/* 焦点组事务重建：过滤栏 → 模式按钮 → 数据行 → 分页栏（页码指示器不入组）；
 * 须在 bs_playback_view_set_items() 更新 active_count 之后调用 */
void bs_playback_view_rebuild_focus(const bs_playback_view_t * v, lv_obj_t * focus_target);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_PLAYBACK_VIEW_H */

/*
 * playback_view.h —— ZK1756 回放视图：文件列表屏（表格/缩略图双形态）+ 播放条屏。
 *
 * 呈现内容：存储计数、日期时间过滤栏、预览/删除模式按钮、文件列表、分页栏；
 *           全屏播放时叠加的半透明播放条（上一曲/停止/下一曲）。
 * 交互关系：features/playback_ctrl.c 驱动 —— 分页/过滤状态来自
 *           ui/kit/media_browser 纯函数状态机，文件列表由 IPC 响应（0x03）填充；
 *           视图只提供句柄与刷新接口，焦点组经 rebuild_focus 事务重建。
 * 生命周期：zk_views_init 创建两块独立 screen（不挂 main_screen），
 *           zk_playback_view_deinit 释放缩略图解码缓存并删除两屏。
 *
 * 性能约定：LVGL 控件行/卡片全部预分配成池（表格翻页零分配；缩略图模式解码
 *           RGB888 像素缓冲按需分配并在释放/隐藏时回收）。
 */
#ifndef ZK1756_PLAYBACK_VIEW_H
#define ZK1756_PLAYBACK_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/products/zk1756/views/components.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 每页容量：表格 10 行；缩略图 4 列 x 3 行 = 12 张（12 即协议单页上限） */
#define ZK_PB_TABLE_MAX_ROWS 10U
#define ZK_PB_THUMB_MAX_ROWS 12U
#define ZK_PB_MAX_ITEMS      12U

/* 通用按钮：highlighted 是"模式选中"态（青边框），与焦点态（青字+青边框）独立 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    bool       highlighted;
} zk_pb_btn_t;

/* 过滤数字框：field 标识年/月/日/时/分；编辑态记录在 value 的 USER_1 位 */
typedef struct {
    lv_obj_t *              root;
    lv_obj_t *              up;
    lv_obj_t *              value;
    lv_obj_t *              down;
    ui_media_filter_field_t field;
} zk_pb_spin_t;

/* 表格行：4 列 = 文件名/大小/时长/时间，焦点落在整行 root 上 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * cells[4];
} zk_pb_table_row_t;

/* 缩略图卡片：img_slot 持有 TJPGD 解码出的 RGB888 堆缓冲（控件只引用不拷贝），
 * 翻页/删屏前必须经 ui_thumb_release 先解绑再释放，防 UAF 与泄漏 */
typedef struct {
    lv_obj_t *       root;
    lv_obj_t *       card;
    lv_obj_t *       thumb;
    lv_obj_t *       duration;
    lv_obj_t *       caption;
    ui_thumb_image_t img_slot;
} zk_pb_thumb_card_t;

typedef struct {
    char    file[UI_IPC_FILENAME_MAX];
    char    size[24];
    char    duration[24];
    char    time[32];
    char    thumb_path[UI_THUMB_PATH_MAX];
    uint8_t media_type; /* 0=photo, 1=video, 2=audio */
} zk_pb_view_item_t;

/* 视图总句柄：is_thumb_view 由启动参数决定，两种列表形态只预建其一 */
typedef struct {
    bool       is_thumb_view;
    lv_obj_t * screen;
    lv_obj_t * storage_label;

    /* 过滤栏 */
    lv_obj_t *   filter_bar;
    zk_pb_btn_t  btn_all;
    zk_pb_spin_t spins[5]; /* YEAR, MONTH, DAY, HOUR, MINUTE */
    zk_pb_btn_t  btn_search;

    /* 模式栏 */
    zk_pb_btn_t btn_mode_play;
    zk_pb_btn_t btn_mode_delete;

    /* 列表容器 + 预分配池（零翻页 malloc/del） */
    lv_obj_t *         list_container;
    lv_obj_t *         table_header;
    lv_obj_t *         table_header_cells[4];
    zk_pb_table_row_t  table_rows[ZK_PB_TABLE_MAX_ROWS];
    zk_pb_thumb_card_t thumb_cards[ZK_PB_THUMB_MAX_ROWS];
    uint16_t           active_count;

    /* 分页栏 */
    lv_obj_t *  pager_bar;
    zk_pb_btn_t btn_back;
    zk_pb_btn_t btn_prev;
    zk_pb_btn_t indicator;
    zk_pb_btn_t btn_next;

    /* 删除二次确认弹窗 */
    zk_dialog_box_t delete_dialog;

    /* 播放条屏幕 (PlayBar) */
    lv_obj_t * playbar_screen;
    lv_obj_t * playbar_panel;
    lv_obj_t * playbar_prev;
    lv_obj_t * playbar_stop;
    lv_obj_t * playbar_next;
} zk_playback_view_t;

void zk_playback_view_init(zk_playback_view_t * v, const zk_state_t * st);
void zk_playback_view_deinit(zk_playback_view_t * v);
void zk_playback_view_relocalize(zk_playback_view_t * v, const zk_state_t * st);

void zk_playback_view_set_btn_highlight(zk_pb_btn_t * btn, bool highlighted);
void zk_playback_view_set_spin_editing(zk_pb_spin_t * spin, bool editing);
bool zk_playback_view_is_spin_editing(const zk_pb_spin_t * spin);
void zk_playback_view_clear_spin_editing(zk_playback_view_t * v);

/* ---- 状态刷新接口：均由 playback_ctrl 在 IPC 响应（0x03）/按键处理后调用 ---- */
void zk_playback_view_update_storage(zk_playback_view_t * v, uint32_t total_files);
void zk_playback_view_update_pager(zk_playback_view_t * v, const ui_media_browser_state_t * pb);
void zk_playback_view_refresh_modes(zk_playback_view_t * v, const ui_media_browser_state_t * pb);
void zk_playback_view_sync_filters(zk_playback_view_t * v, const ui_media_browser_state_t * pb);
void zk_playback_view_show_delete_dialog(zk_playback_view_t * v, const char * filename);
void zk_playback_view_hide_delete_dialog(zk_playback_view_t * v);
/* 用一页数据填充预分配池：多余槽位隐藏（缩略图槽同时释放解码缓冲） */
void zk_playback_view_set_items(zk_playback_view_t * v,
                                const zk_pb_view_item_t * items,
                                uint16_t count);

/* 数据索引 ↔ 焦点对象 双向映射：控制器据此定位当前行/恢复焦点 */
lv_obj_t * zk_playback_view_item_obj(const zk_playback_view_t * v, uint16_t idx);
int16_t zk_playback_view_index_of_obj(const zk_playback_view_t * v, const lv_obj_t * obj);
/* 焦点组事务重建：过滤栏 → 模式按钮 → 数据行 → 分页栏（页码指示器不入组）；
 * 须在 zk_playback_view_set_items() 更新 active_count 之后调用 */
void zk_playback_view_rebuild_focus(const zk_playback_view_t * v, lv_obj_t * focus_target);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_PLAYBACK_VIEW_H */

#ifndef ZK1756_PLAYBACK_VIEW_H
#define ZK1756_PLAYBACK_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/products/zk1756/state/zk_state.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ZK_PB_TABLE_MAX_ROWS 10U
#define ZK_PB_THUMB_MAX_ROWS 12U
#define ZK_PB_MAX_ITEMS      12U

typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    bool       highlighted;
} zk_pb_btn_t;

typedef struct {
    lv_obj_t *              root;
    lv_obj_t *              up;
    lv_obj_t *              value;
    lv_obj_t *              down;
    ui_media_filter_field_t field;
} zk_pb_spin_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * cells[4];
} zk_pb_table_row_t;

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

void zk_playback_view_update_storage(zk_playback_view_t * v, uint32_t total_files);
void zk_playback_view_update_pager(zk_playback_view_t * v, const ui_media_browser_state_t * pb);
void zk_playback_view_refresh_modes(zk_playback_view_t * v, const ui_media_browser_state_t * pb);
void zk_playback_view_sync_filters(zk_playback_view_t * v, const ui_media_browser_state_t * pb);
void zk_playback_view_set_items(zk_playback_view_t * v,
                                const zk_pb_view_item_t * items,
                                uint16_t count);

lv_obj_t * zk_playback_view_item_obj(const zk_playback_view_t * v, uint16_t idx);
int16_t zk_playback_view_index_of_obj(const zk_playback_view_t * v, const lv_obj_t * obj);
void zk_playback_view_rebuild_focus(const zk_playback_view_t * v, lv_obj_t * focus_target);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_PLAYBACK_VIEW_H */

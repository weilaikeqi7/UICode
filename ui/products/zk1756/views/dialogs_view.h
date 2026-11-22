#ifndef ZK1756_DIALOGS_VIEW_H
#define ZK1756_DIALOGS_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/products/zk1756/views/components.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    text_panel;
    lv_obj_t *    text_label;
    zk_row_item_t ok_btn;
} zk_info_dialog_t;

typedef struct {
    lv_obj_t *     root;
    zk_row_item1_t year;
    zk_row_item1_t month;
    zk_row_item1_t day;
    zk_row_item_t  confirm;
} zk_date_editor_view_t;

typedef struct {
    lv_obj_t *     root;
    zk_row_item1_t hour;
    zk_row_item1_t minute;
    zk_row_item_t  confirm;
} zk_time_editor_view_t;

typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    digits_panel;
    zk_num_cell_t digits[6];
    lv_obj_t *    decimal_point;
    zk_row_item_t ok_btn;
    zk_row_item_t cancel_btn;
} zk_declination_editor_view_t;

typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    digits_panel;
    zk_num_cell_t digits[4];
    zk_row_item_t ok_btn;
    zk_row_item_t cancel_btn;
} zk_distance_editor_view_t;

typedef struct {
    /* lv_layer_top() 关机确认弹窗 */
    zk_dialog_box_t power_off;
    ui_popup_desc_t power_off_popup;

    /* 主屏通用双按钮弹框 */
    zk_dialog_box_t compass_calib;
    zk_dialog_box_t format_sd;
    zk_dialog_box_t factory_reset;
    zk_dialog_box_t save_reticle;
    zk_dialog_box_t save_changes;
    zk_dialog_box_t zero_action;

    /* 系统信息框（单按钮 Confirm） */
    zk_info_dialog_t info;

    /* 日期 / 时间 / 磁偏角 / 分划板距离编辑器 */
    zk_date_editor_view_t        date_editor;
    zk_time_editor_view_t        time_editor;
    zk_declination_editor_view_t declination;
    zk_distance_editor_view_t    distance_editor;
} zk_dialogs_view_t;

void zk_dialogs_view_init(zk_dialogs_view_t * v, lv_obj_t * main_screen);
void zk_dialogs_view_deinit(zk_dialogs_view_t * v);
void zk_dialogs_view_relocalize(zk_dialogs_view_t * v, const zk_state_t * st);
void zk_dialogs_refresh_info_text(zk_dialogs_view_t * v, const zk_state_t * st);
void zk_dialogs_sync_declination_digits(zk_dialogs_view_t * v, const zk_declination_state_t * dec);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_DIALOGS_VIEW_H */

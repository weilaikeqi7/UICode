#ifndef BS7535_DIALOGS_VIEW_H
#define BS7535_DIALOGS_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/components.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    text_panel;
    lv_obj_t *    text_label;
    bs_row_item_t ok_btn;
} bs_info_dialog_t;

typedef struct {
    lv_obj_t *     root;
    bs_row_item1_t year;
    bs_row_item1_t month;
    bs_row_item1_t day;
    bs_row_item_t  confirm;
} bs_date_editor_view_t;

typedef struct {
    lv_obj_t *     root;
    bs_row_item1_t hour;
    bs_row_item1_t minute;
    bs_row_item_t  confirm;
} bs_time_editor_view_t;

typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    digits_panel;
    bs_num_cell_t digits[6];
    lv_obj_t *    decimal_point;
    bs_row_item_t ok_btn;
    bs_row_item_t cancel_btn;
} bs_declination_editor_view_t;

typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    digits_panel;
    bs_num_cell_t digits[4];
    bs_row_item_t ok_btn;
    bs_row_item_t cancel_btn;
} bs_distance_editor_view_t;

typedef struct {
    /* lv_layer_top() 关机确认弹窗 */
    bs_dialog_box_t power_off;
    ui_popup_desc_t power_off_popup;

    /* 主屏通用双按钮弹框 */
    bs_dialog_box_t compass_calib;
    bs_dialog_box_t format_sd;
    bs_dialog_box_t factory_reset;
    bs_dialog_box_t save_reticle;
    bs_dialog_box_t save_changes;
    bs_dialog_box_t zero_action;

    /* 系统信息框（单按钮 Confirm） */
    bs_info_dialog_t info;

    /* 日期 / 时间 / 磁偏角 / 分划板距离编辑器 */
    bs_date_editor_view_t        date_editor;
    bs_time_editor_view_t        time_editor;
    bs_declination_editor_view_t declination;
    bs_distance_editor_view_t    distance_editor;
} bs_dialogs_view_t;

void bs_dialogs_view_init(bs_dialogs_view_t * v, lv_obj_t * main_screen);
void bs_dialogs_view_deinit(bs_dialogs_view_t * v);
void bs_dialogs_view_relocalize(bs_dialogs_view_t * v, const bs_state_t * st);
void bs_dialogs_refresh_info_text(bs_dialogs_view_t * v, const bs_state_t * st);
void bs_dialogs_sync_declination_digits(bs_dialogs_view_t * v, const bs_declination_state_t * dec);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_DIALOGS_VIEW_H */

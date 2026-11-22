#ifndef BS7535_COMPONENTS_H
#define BS7535_COMPONENTS_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 强类型组件句柄：彻底取代旧 SquareLine 的 ui_comp_get_child() 运行时事件查表！ */

typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
} bs_row_item_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * left_arrow;
    lv_obj_t * label;
    lv_obj_t * right_arrow;
} bs_row_item1_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * label;
} bs_row_label_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * sw;
    lv_obj_t * sw_label;
} bs_row_switch_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * enter_icon;
} bs_row_enter_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    lv_obj_t * dots;
    lv_obj_t * enter_icon;
} bs_dist_row_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * up_arrow;
    lv_obj_t * box;
    lv_obj_t * label;
    lv_obj_t * down_arrow;
} bs_num_cell_t;

typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    text_panel;
    lv_obj_t *    text_label;
    bs_row_item_t ok_btn;
    bs_row_item_t cancel_btn;
} bs_dialog_box_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * name_label;
    lv_obj_t * left_arrow;
    lv_obj_t * value_label;
    lv_obj_t * right_arrow;
} bs_mc_row_t;

/* 透明无边框基础容器（显式清零 pad_all / pad_row / pad_column） */
lv_obj_t * bs_panel_create(lv_obj_t * parent);

/* 菜单容器底板（flex column, r=8, bg #2E2D2F 40%） */
lv_obj_t * bs_menu_box_create(lv_obj_t * parent, int32_t width);

bs_row_item_t bs_row_item_create(lv_obj_t * parent, const char * text);
bs_row_item1_t bs_row_item1_create(lv_obj_t * parent, const char * initial_text, bool standby_wide);
bs_row_label_t bs_row_label_create(lv_obj_t * parent, const char * icon_src,
                                   const char * spacer_src, const char * initial_text);
bs_row_switch_t bs_row_switch_create(lv_obj_t * parent, const char * icon_src);
bs_row_enter_t bs_row_enter_create(lv_obj_t * parent, const char * icon_src);
bs_dist_row_t bs_dist_row_create(lv_obj_t * parent, const char * initial_text);
bs_num_cell_t bs_num_cell_create(lv_obj_t * parent, const char * initial_text);
bs_dialog_box_t bs_dialog_box_create(lv_obj_t * parent, int32_t w, int32_t h,
                                     const char * prompt, const char * ok_text,
                                     const char * cancel_text);
bs_mc_row_t bs_mc_row_create(lv_obj_t * parent, const char * name,
                             const char * initial_value, bool show_arrows);

/* 同步开关状态与本地化 ON/OFF 文案位置（不触发外部业务递归） */
void bs_row_switch_set_checked(const bs_row_switch_t * row, bool checked);
bool bs_row_switch_is_checked(const bs_row_switch_t * row);
void bs_row_switch_refresh_text(const bs_row_switch_t * row);

/* 切换数字格编辑态与上下箭头显隐 */
void bs_num_cell_set_editing(const bs_num_cell_t * cell, bool editing);
bool bs_num_cell_is_editing(const bs_num_cell_t * cell);

/* 为弹框/文本控件按源语言或非源语言自动应用换行与宽度 */
void bs_apply_dialog_text(lv_obj_t * label, const char * source_text);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_COMPONENTS_H */

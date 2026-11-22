#ifndef ZK1756_COMPONENTS_H
#define ZK1756_COMPONENTS_H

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
} zk_row_item_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * left_arrow;
    lv_obj_t * label;
    lv_obj_t * right_arrow;
} zk_row_item1_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * label;
} zk_row_label_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * sw;
    lv_obj_t * sw_label;
} zk_row_switch_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * enter_icon;
} zk_row_enter_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    lv_obj_t * dots;
    lv_obj_t * enter_icon;
} zk_dist_row_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * up_arrow;
    lv_obj_t * box;
    lv_obj_t * label;
    lv_obj_t * down_arrow;
} zk_num_cell_t;

typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    text_panel;
    lv_obj_t *    text_label;
    zk_row_item_t ok_btn;
    zk_row_item_t cancel_btn;
} zk_dialog_box_t;

typedef struct {
    lv_obj_t * root;
    lv_obj_t * name_label;
    lv_obj_t * left_arrow;
    lv_obj_t * value_label;
    lv_obj_t * right_arrow;
} zk_mc_row_t;

/* 透明无边框基础容器（显式清零 pad_all / pad_row / pad_column） */
lv_obj_t * zk_panel_create(lv_obj_t * parent);

/* 菜单容器底板（flex column, r=8, bg #2E2D2F 40%） */
lv_obj_t * zk_menu_box_create(lv_obj_t * parent, int32_t width);

zk_row_item_t zk_row_item_create(lv_obj_t * parent, const char * text);
zk_row_item1_t zk_row_item1_create(lv_obj_t * parent, const char * initial_text, bool standby_wide);
zk_row_label_t zk_row_label_create(lv_obj_t * parent, const char * icon_src,
                                   const char * spacer_src, const char * initial_text);
zk_row_switch_t zk_row_switch_create(lv_obj_t * parent, const char * icon_src);
zk_row_enter_t zk_row_enter_create(lv_obj_t * parent, const char * icon_src);
zk_dist_row_t zk_dist_row_create(lv_obj_t * parent, const char * initial_text);
zk_num_cell_t zk_num_cell_create(lv_obj_t * parent, const char * initial_text);
zk_dialog_box_t zk_dialog_box_create(lv_obj_t * parent, int32_t w, int32_t h,
                                     const char * prompt, const char * ok_text,
                                     const char * cancel_text);
zk_mc_row_t zk_mc_row_create(lv_obj_t * parent, const char * name,
                             const char * initial_value, bool show_arrows);

/* 同步开关状态与本地化 ON/OFF 文案位置（不触发外部业务递归） */
void zk_row_switch_set_checked(const zk_row_switch_t * row, bool checked);
bool zk_row_switch_is_checked(const zk_row_switch_t * row);
void zk_row_switch_refresh_text(const zk_row_switch_t * row);

/* 切换数字格编辑态与上下箭头显隐 */
void zk_num_cell_set_editing(const zk_num_cell_t * cell, bool editing);
bool zk_num_cell_is_editing(const zk_num_cell_t * cell);

/* 为弹框/文本控件按源语言或非源语言自动应用换行与宽度 */
void zk_apply_dialog_text(lv_obj_t * label, const char * source_text);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_COMPONENTS_H */

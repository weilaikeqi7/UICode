/*
 * components.h —— ZK1756 视图层可复用 LVGL 组件（菜单行 / 弹框 / 数字格）。
 *
 * 呈现内容：menu_view 与 dialogs_view 的各类行控件与弹框骨架。
 * 交互关系：不直接对接控制器；由 menu_view/dialogs_view 在 init 时创建，
 *           控制器通过返回的强类型句柄读写状态。
 * 生命周期：全部挂在调用方传入的 parent 下，随 parent（main_screen 等）销毁，
 *           组件自身无独立 deinit。
 *
 * 状态位约定（LVGL 样式级联）：
 *   LV_STATE_FOCUSED = 焦点态（普通行为灰底 30%，数字格/弹框按钮为青底 30%，无青边框）；
 *   LV_STATE_USER_1  = 编辑态（青底，如数字格/距离编辑）；
 *   LV_STATE_USER_2  = 主距离标记（金底，仅 zk_dist_row_t 使用）。
 */
#ifndef ZK1756_COMPONENTS_H
#define ZK1756_COMPONENTS_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 强类型组件句柄：彻底取代旧 SquareLine 的 ui_comp_get_child() 运行时事件查表！ */

/* 纯文本行：子菜单项 / 弹框按钮 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
} zk_row_item_t;

/* 左右箭头夹值行：待机时长、日期/时间编辑格 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * left_arrow;
    lv_obj_t * label;
    lv_obj_t * right_arrow;
} zk_row_item1_t;

/* 图标 + 间隔图 + 文本值行：一级菜单带值项（亮度/对比度等） */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * label;
} zk_row_label_t;

/* 图标 + 开关行；sw_label 是叠在开关上的 ON/OFF 文字（LVGL switch 无内置文字） */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * sw;
    lv_obj_t * sw_label;
} zk_row_switch_t;

/* 图标 + 进入箭头行：表示该项有子菜单 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * icon;
    lv_obj_t * spacer;
    lv_obj_t * enter_icon;
} zk_row_enter_t;

/* 分划板距离行：距离牌 + Dots + 进入箭头；USER_2 金底标记主距离 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    lv_obj_t * dots;
    lv_obj_t * enter_icon;
} zk_dist_row_t;

/*
 * 数字编辑格：上下箭头默认隐藏，进入编辑态(USER_1)才显示。
 * 注意：焦点入组、按键回调与 LV_STATE_USER_1 编辑态均作用于 .box（内盒），而非 .root。
 */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * up_arrow;
    lv_obj_t * box;
    lv_obj_t * label;
    lv_obj_t * down_arrow;
} zk_num_cell_t;

/* 提示文本 + OK/Cancel 双按钮标准弹框 */
typedef struct {
    lv_obj_t *    root;
    lv_obj_t *    text_panel;
    lv_obj_t *    text_label;
    zk_row_item_t ok_btn;
    zk_row_item_t cancel_btn;
} zk_dialog_box_t;

/* 坏点/热像素面板行：定宽名称列 + 值列（可选左右箭头） */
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

/*
 * 组件工厂接口：
 * - i18n 约定：zk_dialog_box_create() 的 prompt/ok_text/cancel_text 与
 *   zk_apply_dialog_text() 的 text_key 均传语义 key，由组件内部 ui_i18n_text 翻译；
 *   zk_row_switch_create() 内部自动本地化 switchOn/switchOff 文字；其余工厂均
 *   原样展示调用方传入文本，如需多语言须由调用方预先翻译或在 relocalize 重刷。
 * - standby_wide：为 true 时加宽 label 并右移右箭头，用于容纳 "xx minutes" 长文案。
 * - spacer_src：允许为 NULL，为 NULL 时隐藏间隔图（如 Return 行）。
 */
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

/* 为弹框/文本控件按源语言或非源语言自动应用换行与宽度（text_key 为语义 key） */
void zk_apply_dialog_text(lv_obj_t * label, const char * text_key);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_COMPONENTS_H */

/*
 * self_test_view.h —— 开机自检结果面板（被动视图）
 *
 * 透明屏中央一块面板：标题 + 7 个自检项（图标/名称/状态）+ 底部
 * "确定"按钮（初始隐藏）。状态刷新由 apply_states 完成；
 * 何时显示确定按钮、何时自动退出等策略在 ipc/rg_ipc_bridge.c（on_self_test）
 * （全过 1s 自动退，有异常等用户确认或 60s 兜底；menu_ctrl.c 仅负责确认键回调与退出收尾）。
 */
#ifndef RG26C_VIEWS_SELF_TEST_VIEW_H
#define RG26C_VIEWS_SELF_TEST_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/rg26c/state/rg_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t * screen;
    lv_obj_t * page;
    lv_obj_t * panel;
    lv_obj_t * title_box;
    lv_obj_t * title_label;
    lv_obj_t * items_box;
    lv_obj_t * rows[RG_SELF_TEST_ITEMS];
    lv_obj_t * name_labels[RG_SELF_TEST_ITEMS];
    lv_obj_t * state_labels[RG_SELF_TEST_ITEMS];
    lv_obj_t * confirm_box;
    lv_obj_t * confirm_label;
} rg_self_test_view_t;

void rg_self_test_view_init(rg_self_test_view_t * v, const rg_state_t * st);
void rg_self_test_view_deinit(rg_self_test_view_t * v);
/* 按 7 项状态数组刷新文案与颜色：0=正在自检 1=正常 2=异常(红) */
void rg_self_test_view_apply_states(rg_self_test_view_t * v, const uint8_t states[RG_SELF_TEST_ITEMS]);
void rg_self_test_view_relocalize(rg_self_test_view_t * v, const rg_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_SELF_TEST_VIEW_H */

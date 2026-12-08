/*
 * self_test_view.h —— BS7535 方案A 开机自检视图 (A00，仅展示 6 项 [0..5]，无 GNSS)。
 */
#ifndef BS7535_SELF_TEST_VIEW_H
#define BS7535_SELF_TEST_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/components.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *      screen;
    lv_obj_t *      panel;
    lv_obj_t *      title;
    lv_obj_t *      name_labels[BS_SELF_TEST_ITEMS];
    bs_pill_t       status_pills[BS_SELF_TEST_ITEMS];
    bs_button_t     confirm_btn;
    ui_popup_desc_t popup;
} bs_self_test_view_t;

void bs_self_test_view_init(bs_self_test_view_t * v);
void bs_self_test_view_deinit(bs_self_test_view_t * v);
void bs_self_test_view_apply_states(bs_self_test_view_t * v, const uint8_t states[BS_SELF_TEST_ITEMS]);
void bs_self_test_view_relocalize(bs_self_test_view_t * v, const bs_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_SELF_TEST_VIEW_H */

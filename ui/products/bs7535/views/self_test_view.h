#ifndef BS7535_SELF_TEST_VIEW_H
#define BS7535_SELF_TEST_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/state/bs_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *      screen;
    lv_obj_t *      panel;
    lv_obj_t *      title;
    lv_obj_t *      items_box;
    lv_obj_t *      rows[BS_SELF_TEST_ITEMS];
    lv_obj_t *      name_labels[BS_SELF_TEST_ITEMS];
    lv_obj_t *      state_labels[BS_SELF_TEST_ITEMS];
    lv_obj_t *      confirm_label;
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

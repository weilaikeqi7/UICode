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
void rg_self_test_view_apply_states(rg_self_test_view_t * v, const uint8_t states[RG_SELF_TEST_ITEMS]);
void rg_self_test_view_relocalize(rg_self_test_view_t * v, const rg_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_SELF_TEST_VIEW_H */

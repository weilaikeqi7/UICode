#ifndef ZK1756_SELF_TEST_VIEW_H
#define ZK1756_SELF_TEST_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/zk1756/state/zk_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *      screen;
    lv_obj_t *      panel;
    lv_obj_t *      title;
    lv_obj_t *      items_box;
    lv_obj_t *      rows[ZK_SELF_TEST_ITEMS];
    lv_obj_t *      name_labels[ZK_SELF_TEST_ITEMS];
    lv_obj_t *      state_labels[ZK_SELF_TEST_ITEMS];
    lv_obj_t *      confirm_label;
    ui_popup_desc_t popup;
} zk_self_test_view_t;

void zk_self_test_view_init(zk_self_test_view_t * v);
void zk_self_test_view_deinit(zk_self_test_view_t * v);
void zk_self_test_view_apply_states(zk_self_test_view_t * v, const uint8_t states[ZK_SELF_TEST_ITEMS]);
void zk_self_test_view_relocalize(zk_self_test_view_t * v, const zk_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_SELF_TEST_VIEW_H */

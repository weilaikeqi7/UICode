#ifndef ZK1756_VIEWS_H
#define ZK1756_VIEWS_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/products/zk1756/views/attitude_view.h"
#include "ui/products/zk1756/views/dialogs_view.h"
#include "ui/products/zk1756/views/menu_view.h"
#include "ui/products/zk1756/views/playback_view.h"
#include "ui/products/zk1756/views/self_test_view.h"
#include "ui/products/zk1756/views/status_bar_view.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *           main_screen;
    zk_status_bar_view_t status_bar;
    zk_attitude_view_t   attitude;
    zk_self_test_view_t  self_test;
    zk_dialogs_view_t    dialogs;
    zk_menu_view_t       menu;
    zk_playback_view_t   playback;
    ui_popup_stack_t     popup_stack;
} zk_views_t;

void zk_views_init(zk_views_t * views, const zk_state_t * st);
void zk_views_deinit(zk_views_t * views);
void zk_views_relocalize(zk_views_t * views, const zk_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_VIEWS_H */

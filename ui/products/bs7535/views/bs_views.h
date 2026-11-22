#ifndef BS7535_VIEWS_H
#define BS7535_VIEWS_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/attitude_view.h"
#include "ui/products/bs7535/views/dialogs_view.h"
#include "ui/products/bs7535/views/menu_view.h"
#include "ui/products/bs7535/views/playback_view.h"
#include "ui/products/bs7535/views/self_test_view.h"
#include "ui/products/bs7535/views/status_bar_view.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *           main_screen;
    bs_status_bar_view_t status_bar;
    bs_attitude_view_t   attitude;
    bs_self_test_view_t  self_test;
    bs_dialogs_view_t    dialogs;
    bs_menu_view_t       menu;
    bs_playback_view_t   playback;
    ui_popup_stack_t     popup_stack;
} bs_views_t;

void bs_views_init(bs_views_t * views, const bs_state_t * st);
void bs_views_deinit(bs_views_t * views);
void bs_views_relocalize(bs_views_t * views, const bs_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_VIEWS_H */

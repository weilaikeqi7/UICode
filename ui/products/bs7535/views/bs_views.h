/*
 * bs_views.h —— BS7535 方案A 视图层总装配。
 */
#ifndef BS7535_VIEWS_H
#define BS7535_VIEWS_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/attitude_view.h"
#include "ui/products/bs7535/views/aux_cards_view.h"
#include "ui/products/bs7535/views/dialogs_view.h"
#include "ui/products/bs7535/views/drawer_view.h"
#include "ui/products/bs7535/views/hud_bar_view.h"
#include "ui/products/bs7535/views/playback_view.h"
#include "ui/products/bs7535/views/self_test_view.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *          main_screen;
    bs_hud_bar_view_t   hud;
    bs_attitude_view_t  attitude;
    bs_drawer_view_t    drawer;
    bs_aux_cards_view_t aux_cards;
    bs_playback_view_t  playback;
    bs_self_test_view_t self_test;
    bs_dialogs_view_t   dialogs;
    ui_popup_stack_t    popup_stack;
} bs_views_t;

void bs_views_init(bs_views_t * views, const bs_state_t * st);
void bs_views_deinit(bs_views_t * views);
void bs_views_relocalize(bs_views_t * views, const bs_state_t * st);
void bs_views_sync_all(bs_views_t * views, const bs_state_t * st,
                       const int dist_digits[4], uint8_t dist_active_digit);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_VIEWS_H */

/*
 * bs_views.c —— BS7535 方案A 视图层总装配实现。
 */
#include "ui/products/bs7535/views/bs_views.h"
#include "ui/base/keypad_indev.h"
#include "ui/products/bs7535/sim/video_underlay.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

void bs_views_init(bs_views_t * views, const bs_state_t * st)
{
    if(views == NULL || st == NULL) return;
    memset(views, 0, sizeof(*views));

    ui_popup_stack_init(&views->popup_stack, ui_keypad_get_indev());

#if defined(_WIN32) || defined(_WIN64)
    bs_video_underlay_init();
#else
    lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, LV_PART_MAIN);
#endif

    views->main_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(views->main_screen, false);
    lv_obj_set_style_bg_color(views->main_screen, lv_color_hex(BS_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(views->main_screen, 0, 0);

    bs_self_test_view_init(&views->self_test);
    bs_hud_bar_view_init(&views->hud, views->main_screen, st);
    bs_attitude_view_init(&views->attitude, views->main_screen);
    bs_drawer_view_init(&views->drawer, views->main_screen);
    bs_aux_cards_view_init(&views->aux_cards, views->main_screen);
    bs_playback_view_init(&views->playback, views->main_screen, st);
    bs_dialogs_view_init(&views->dialogs);

    bs_views_relocalize(views, st);
    bs_views_sync_all(views, st, NULL, 0U);

    if(st->self_test_active) {
        lv_screen_load(views->self_test.screen);
    } else {
        lv_screen_load(views->main_screen);
    }

}

void bs_views_deinit(bs_views_t * views)
{
    if(views == NULL) return;
    /* 先切到临时空屏，避免删除当前活动屏后留下悬空 act_scr */
    lv_obj_t * tmp_scr = lv_obj_create(NULL);
    lv_screen_load(tmp_scr);

#if defined(_WIN32) || defined(_WIN64)
    bs_video_underlay_deinit();
#endif

    ui_popup_stack_deinit(&views->popup_stack);
    bs_dialogs_view_deinit(&views->dialogs);
    bs_self_test_view_deinit(&views->self_test);
    bs_playback_view_deinit(&views->playback);
    bs_aux_cards_view_deinit(&views->aux_cards);
    bs_drawer_view_deinit(&views->drawer);
    bs_hud_bar_view_deinit(&views->hud);
    bs_attitude_view_deinit(&views->attitude);

    if(views->main_screen != NULL) {
        lv_obj_delete(views->main_screen);
        views->main_screen = NULL;
    }
    memset(views, 0, sizeof(*views));
}

void bs_views_relocalize(bs_views_t * views, const bs_state_t * st)
{
    if(views == NULL || st == NULL) return;
    bs_self_test_view_relocalize(&views->self_test, st);
    bs_dialogs_view_relocalize(&views->dialogs, st);
    bs_hud_bar_view_relocalize(&views->hud, st);
    bs_playback_view_relocalize(&views->playback, st);
}

void bs_views_sync_all(bs_views_t * views, const bs_state_t * st,
                       const int dist_digits[4], uint8_t dist_active_digit)
{
    if(views == NULL || st == NULL) return;
    bs_hud_bar_sync(&views->hud, st);
    bs_attitude_sync_visibility(&views->attitude, st);
    bs_aux_cards_sync(&views->aux_cards, st, dist_digits, dist_active_digit);
    bs_playback_sync(&views->playback, st);
    bs_dialogs_sync_low_bat(&views->dialogs, st);
}

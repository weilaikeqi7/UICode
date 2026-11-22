#include "ui/products/bs7535/views/bs_views.h"
#include "ui/base/keypad_indev.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <string.h>

void bs_views_init(bs_views_t * views, const bs_state_t * st)
{
    if(views == NULL || st == NULL) return;
    memset(views, 0, sizeof(*views));

    ui_popup_stack_init(&views->popup_stack, ui_keypad_get_indev());

    views->main_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(views->main_screen, false);
    lv_obj_set_style_bg_color(views->main_screen, lv_color_hex(BS_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(views->main_screen, 0, 0);

    bs_self_test_view_init(&views->self_test);
    bs_status_bar_view_init(&views->status_bar, views->main_screen);
    bs_attitude_view_init(&views->attitude, views->main_screen);
    bs_menu_view_init(&views->menu, views->main_screen, st);
    bs_dialogs_view_init(&views->dialogs, views->main_screen);
    bs_playback_view_init(&views->playback, st);

    /* 默认开启罗盘与姿态横滚/俯仰刻度 */
    bs_attitude_set_compass_visible(&views->attitude, st->compass_on);
    bs_attitude_set_tilt_visible(&views->attitude, st->tilt_on, false);
    bs_status_bar_update_reticle_summary(&views->status_bar, st);

    if(st->args.self_pass_index == 1) {
        lv_screen_load(views->self_test.screen);
    } else {
        lv_screen_load(views->main_screen);
    }

#if defined(_WIN32) || defined(_WIN64)
    lv_obj_set_style_bg_color(lv_layer_bottom(), lv_color_hex(BS_COLOR_SIM_BG), LV_PART_MAIN);
#else
    lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, LV_PART_MAIN);
#endif
}

void bs_views_deinit(bs_views_t * views)
{
    if(views == NULL) return;

    ui_popup_stack_deinit(&views->popup_stack);
    bs_dialogs_view_deinit(&views->dialogs);
    bs_self_test_view_deinit(&views->self_test);
    bs_playback_view_deinit(&views->playback);
    bs_status_bar_view_deinit(&views->status_bar);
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
    bs_menu_view_relocalize(&views->menu, st);
    bs_playback_view_relocalize(&views->playback, st);
}

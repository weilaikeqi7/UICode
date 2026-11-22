#include "ui/products/zk1756/views/zk_views.h"
#include "ui/base/keypad_indev.h"
#include "ui/products/zk1756/views/theme_tokens.h"

#include <string.h>

void zk_views_init(zk_views_t * views, const zk_state_t * st)
{
    if(views == NULL || st == NULL) return;
    memset(views, 0, sizeof(*views));

    ui_popup_stack_init(&views->popup_stack, ui_keypad_get_indev());

    views->main_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(views->main_screen, false);
    lv_obj_set_style_bg_color(views->main_screen, lv_color_hex(ZK_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(views->main_screen, 0, 0);

    zk_self_test_view_init(&views->self_test);
    zk_status_bar_view_init(&views->status_bar, views->main_screen);
    zk_attitude_view_init(&views->attitude, views->main_screen);
    zk_menu_view_init(&views->menu, views->main_screen, st);
    zk_dialogs_view_init(&views->dialogs, views->main_screen);
    zk_playback_view_init(&views->playback, st);

    /* 默认开启罗盘与姿态横滚/俯仰刻度 */
    zk_attitude_set_compass_visible(&views->attitude, st->compass_on);
    zk_attitude_set_tilt_visible(&views->attitude, st->tilt_on, false);
    zk_status_bar_update_reticle_summary(&views->status_bar, st);

    if(st->args.self_pass_index == 1) {
        lv_screen_load(views->self_test.screen);
    } else {
        lv_screen_load(views->main_screen);
    }

#if defined(_WIN32) || defined(_WIN64)
    lv_obj_set_style_bg_color(lv_layer_bottom(), lv_color_hex(ZK_COLOR_SIM_BG), LV_PART_MAIN);
#else
    lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, LV_PART_MAIN);
#endif
}

void zk_views_deinit(zk_views_t * views)
{
    if(views == NULL) return;

    ui_popup_stack_deinit(&views->popup_stack);
    zk_dialogs_view_deinit(&views->dialogs);
    zk_self_test_view_deinit(&views->self_test);
    zk_playback_view_deinit(&views->playback);
    zk_status_bar_view_deinit(&views->status_bar);
    zk_attitude_view_deinit(&views->attitude);

    if(views->main_screen != NULL) {
        lv_obj_delete(views->main_screen);
        views->main_screen = NULL;
    }
    memset(views, 0, sizeof(*views));
}

void zk_views_relocalize(zk_views_t * views, const zk_state_t * st)
{
    if(views == NULL || st == NULL) return;
    zk_self_test_view_relocalize(&views->self_test, st);
    zk_dialogs_view_relocalize(&views->dialogs, st);
    zk_menu_view_relocalize(&views->menu, st);
    zk_playback_view_relocalize(&views->playback, st);
}

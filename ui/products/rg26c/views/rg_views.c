#include "ui/products/rg26c/views/rg_views.h"
#include "ui/products/rg26c/views/theme_tokens.h"

#include <string.h>

void rg_views_init(rg_views_t * views, rg_state_t * st)
{
    if(views == NULL || st == NULL) return;
    memset(views, 0, sizeof(*views));

    rg_self_test_view_init(&views->self_test, st);
    rg_osd_view_init(&views->osd, st);
    rg_menu_view_init(&views->menu, views->osd.main_page, st);
    rg_playback_view_init(&views->playback, st);
    rg_frame_bar_view_init(&views->frame_bar, st);

    if(st->args.self_pass_index != 0) {
        st->dialog_layer_mask |= RG_DLG_LAYER_SELFTEST;
        lv_screen_load(views->self_test.screen);
    } else {
        lv_screen_load(views->osd.main_screen);
    }

#if defined(_WIN32) || defined(_WIN64)
    lv_obj_set_style_bg_color(lv_layer_bottom(), lv_color_hex(RG_COLOR_SIM_BG), LV_PART_MAIN);
#else
    lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, LV_PART_MAIN);
#endif
}

void rg_views_deinit(rg_views_t * views)
{
    if(views == NULL) return;
    rg_frame_bar_view_deinit(&views->frame_bar);
    rg_menu_view_deinit(&views->menu);
    rg_playback_view_deinit(&views->playback);
    rg_self_test_view_deinit(&views->self_test);
    rg_osd_view_deinit(&views->osd);
    memset(views, 0, sizeof(*views));
}

void rg_views_relocalize(rg_views_t * views, const rg_state_t * st)
{
    if(views == NULL || st == NULL) return;
    rg_osd_view_relocalize(&views->osd);
    rg_self_test_view_relocalize(&views->self_test, st);
    rg_menu_view_relocalize(&views->menu, st);
    rg_playback_view_relocalize(&views->playback, st);
}

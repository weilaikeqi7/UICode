/*
 * bs_sim.c —— BS7535 模拟器私有状态 JSON 导出实现。
 */
#include "ui/products/bs7535/sim/bs_sim.h"
#include "ui/base/keypad_indev.h"
#include "ui/kit/i18n.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/features/bs_features.h"

#include <stdio.h>

static const char * state_json(char * buf, size_t cap)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || buf == NULL || cap == 0U) return NULL;
    const bs_state_t * st = &ctx->state;

    int drawer_vis = (ctx->views.drawer.root != NULL && !lv_obj_is_hidden(ctx->views.drawer.root)) ? 1 : 0;
    int roll_hidden = (ctx->views.attitude.roll_box != NULL && lv_obj_is_hidden(ctx->views.attitude.roll_box)) ? 1 : 0;
    int pitch_hidden = (ctx->views.attitude.pitch_box != NULL && lv_obj_is_hidden(ctx->views.attitude.pitch_box)) ? 1 : 0;
    int top_bar_hidden = (ctx->views.hud.top_bar != NULL && lv_obj_is_hidden(ctx->views.hud.top_bar)) ? 1 : 0;
    int bot_bar_hidden = (ctx->views.hud.bot_bar != NULL && lv_obj_is_hidden(ctx->views.hud.bot_bar)) ? 1 : 0;
    lv_obj_t * active_screen = lv_screen_active();
    int main_active = (active_screen == ctx->views.main_screen) ? 1 : 0;
    int osd_off_active = (ctx->views.hud.osd_off_screen != NULL &&
                          active_screen == ctx->views.hud.osd_off_screen) ? 1 : 0;
    int low_bat_vis = (ctx->views.dialogs.low_bat_box != NULL && !lv_obj_is_hidden(ctx->views.dialogs.low_bat_box)) ? 1 : 0;

    int ret_any_vis = 0;
    for(uint8_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        lv_obj_t * b = ctx->views.hud.reticle_overlay_boxes[i];
        if(b != NULL && !lv_obj_is_hidden(b)) ret_any_vis = 1;
    }

    uint32_t ability_mask =
        ((uint32_t)(st->ability.camera > 0U) << 0) |
        ((uint32_t)(st->ability.infrared > 0U) << 1) |
        ((uint32_t)(st->ability.range_finder > 0U) << 2) |
        ((uint32_t)(st->ability.compass > 0U) << 3) |
        ((uint32_t)(st->ability.wifi > 0U) << 4) |
        ((uint32_t)(st->ability.ble > 0U) << 5) |
        ((uint32_t)(st->ability.sle > 0U) << 6) |
        ((uint32_t)(st->ability.extend_display > 0U) << 7);

    lv_group_t * grp = ui_keypad_get_group();
    int focused = (grp != NULL && lv_group_get_focused(grp) != NULL) ? 1 : 0;

    int n = snprintf(buf, cap,
        "{\"ok\":true,\"page\":%u,\"drawer_visible\":%d,\"focus_row\":%u,"
        "\"drawer_rows\":%u,\"lock_edit\":%d,\"aux_card\":%u,"
        "\"roll_hidden\":%d,\"pitch_hidden\":%d,\"top_bar_hidden\":%d,\"bot_bar_hidden\":%d,"
        "\"main_active\":%d,\"osd_off_active\":%d,\"reticle_overlay_hidden\":%d,"
        "\"osd_all\":%d,\"osd_datetime\":%d,\"freeze\":%d,\"pseudo_color\":%u,"
        "\"lrf_power\":%d,\"lrf_targets\":%u,\"lrf_countdown\":%u,"
        "\"rec_visible\":%d,\"capture_active\":%d,"
        "\"capture_focus\":%u,\"capture_bar\":%d,\"bp_bar\":%d,\"record_sec\":%d,\"camera_icon_hidden\":%d,"
        "\"in_playback\":%d,\"in_fullscreen_play\":%d,\"pb_delete_mode\":%d,"
        "\"pb_page_rows\":%u,\"pb_filter_open\":%d,\"pb_selected\":%u,"
        "\"popup_depth\":%u,\"active_modal\":%u,\"low_bat_visible\":%d,"
        "\"self_test_active\":%d,\"focused\":%d,"
        "\"lang_id\":%d,\"lang_pack_count\":%d,\"ability_mask\":%u,"
        "\"ae_auto\":%d,\"exp_time_auto\":%d,\"isp_dgain_auto\":%d,"
        "\"vis_enhance_auto\":%d,\"vis_enhance_strength\":%u,"
        "\"sensor_dgain_auto\":%d,\"sensor_again_auto\":%d,"
        "\"exposure_us\":%u,\"min_exposure_us\":%u,\"max_exposure_us\":%u,"
        "\"isp_dgain\":%u,\"sensor_dgain\":%u,\"sensor_again\":%u}",
        (unsigned)st->page, drawer_vis, (unsigned)st->focus_row,
        (unsigned)ctx->views.drawer.visible_count, (int)st->lock_edit, (unsigned)st->aux_card,
        roll_hidden, pitch_hidden, top_bar_hidden, bot_bar_hidden,
        main_active, osd_off_active, (ret_any_vis == 0) ? 1 : 0,
        (int)st->osd_all_on, (int)st->osd_datetime_on, (int)st->freeze_on, (unsigned)st->pseudo_color,
        (int)st->lrf_power_on, (unsigned)st->lrf_target_count, (unsigned)st->lrf_countdown_s,
        (int)st->recording_visible, (int)st->capture_active,
        (unsigned)st->capture_focus,
        (ctx->views.hud.cap_bot_box != NULL && !lv_obj_is_hidden(ctx->views.hud.cap_bot_box)) ? 1 : 0,
        (ctx->views.hud.bp_bot_box != NULL && !lv_obj_is_hidden(ctx->views.hud.bp_bot_box)) ? 1 : 0,
        (int)st->record_sec,
        (ctx->views.hud.camera_icon != NULL && lv_obj_is_hidden(ctx->views.hud.camera_icon)) ? 1 : 0,
        (int)st->in_playback_page, (int)st->in_fullscreen_play, (st->playback.mode == UI_MEDIA_MODE_DELETE) ? 1 : 0,
        (unsigned)st->playback.paging.page_rows, (int)st->pb_filter_open, (unsigned)st->playback_selected,
        (unsigned)ui_popup_stack_depth(&ctx->views.popup_stack), (unsigned)st->active_modal, low_bat_vis,
        (int)st->self_test_active, focused,
        ui_i18n_current_lang_id(), ui_i18n_pack_count(), (unsigned)ability_mask,
        (int)st->ae_auto, (int)st->exp_time_auto, (int)st->isp_dgain_auto,
        (int)st->vis_enhance_auto, (unsigned)st->vis_enhance_strength,
        (int)st->sensor_dgain_auto, (int)st->sensor_again_auto,
        (unsigned)st->exposure_us,
        (unsigned)st->min_exposure_us, (unsigned)st->max_exposure_us,
        (unsigned)st->isp_dgain, (unsigned)st->sensor_dgain, (unsigned)st->sensor_again);

    return (n < 0) ? NULL : buf;
}

static const ui_sim_hooks_t k_bs_sim_hooks = {
    .state_json = state_json,
};

const ui_sim_hooks_t * bs_sim_get_hooks(void)
{
    return &k_bs_sim_hooks;
}

/*
 * zk_sim.c —— zk1756 模拟器钩子实现
 *
 * 仅提供 state_json 回调：供 Python 9341 主控替身通过 STATE_DUMP
 * 查询产品私有业务状态，所有字段均为确定性状态（不含墙上时钟/随机数），
 * 便于回归测试精确断言。
 */
#include "ui/products/zk1756/sim/zk_sim.h"
#include "ui/base/keypad_indev.h"
#include "ui/kit/i18n.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/zk1756/features/zk_features.h"
#include "ui/products/zk1756/views/menu_view.h"

#include <stdio.h>

static const char * state_json(char * buf, size_t cap)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || buf == NULL || cap == 0U) return NULL;

    int top_open = zk_menu_view_is_top_open(&ctx->views.menu) ? 1 : 0;
    int top_page = -1;
    for(int i = 0; i < 3; i++) {
        if(ctx->views.menu.l1_windows[i] != NULL &&
           !lv_obj_is_hidden(ctx->views.menu.l1_windows[i])) {
            top_page = i;
            break;
        }
    }

    int in_video_play = (ctx->views.playback.playbar_screen != NULL &&
                         lv_screen_active() == ctx->views.playback.playbar_screen) ? 1 : 0;
    lv_group_t * grp = ui_keypad_get_group();
    lv_obj_t * focused = grp ? lv_group_get_focused(grp) : NULL;

    int n = snprintf(buf, cap,
        "{\"ok\":true,\"top_menu_open\":%d,\"top_page\":%d,"
        "\"in_playback_page\":%d,\"in_video_play\":%d,"
        "\"pb_delete_confirm_open\":%d,\"popup_depth\":%u,"
        "\"focused\":%d,\"page_rows\":%u,\"language_idx\":%d,"
        "\"brightness\":%d,\"contrast\":%d,\"sharpness\":%d,"
        "\"mic_on\":%d,\"rav_on\":%d,\"wifi_on\":%d,\"bluetooth_on\":%d,"
        "\"rangefinder_on\":%d,\"ballistic_on\":%d,\"extend_on\":%d,\"pip_on\":%d,"
        "\"pseudo_color\":%u,\"pseudo_color_count\":%u,\"ir_scenario\":%u,\"ir_scenario_count\":%u}",
        top_open,
        top_page,
        (int)ctx->state.in_playback_page,
        in_video_play,
        (int)ctx->state.playback_delete_confirm_open,
        (unsigned)ui_popup_stack_depth(&ctx->views.popup_stack),
        (focused != NULL) ? 1 : 0,
        (unsigned)ctx->state.playback.paging.page_rows,
        ui_i18n_current_index(),
        ctx->state.brightness,
        ctx->state.contrast,
        ctx->state.sharpness,
        ctx->state.mic_on ? 1 : 0,
        ctx->state.rav_on ? 1 : 0,
        ctx->state.wifi_on ? 1 : 0,
        ctx->state.bluetooth_on ? 1 : 0,
        ctx->state.rangefinder_on ? 1 : 0,
        ctx->state.reticle.ballistic ? 1 : 0,
        ctx->state.extend_on ? 1 : 0,
        ctx->state.pip_on ? 1 : 0,
        (unsigned)ctx->state.pseudo_color,
        (unsigned)ctx->state.pseudo_color_count,
        (unsigned)ctx->state.ir_scenario,
        (unsigned)ctx->state.ir_scenario_count);
    if(n < 0) return NULL;
    return buf;
}

static const ui_sim_hooks_t k_zk_sim_hooks = {
    .state_json = state_json,
};

const ui_sim_hooks_t * zk_sim_get_hooks(void)
{
    return &k_zk_sim_hooks;
}

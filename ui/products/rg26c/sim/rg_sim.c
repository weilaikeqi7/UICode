/*
 * rg_sim.c —— rg26c 模拟器钩子实现
 *
 * 仅提供 state_json 回调：供 Python 9341 主控替身通过 STATE_DUMP
 * 查询产品私有业务状态（菜单层级、焦点、回放、弹窗），不再保留本地
 * 回环、合成自检或虚拟按键钩子。
 */
#include "ui/products/rg26c/sim/rg_sim.h"
#include "ui/base/keypad_indev.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/features/rg_features.h"

#include <stdio.h>

/* 主控替身 STATE_DUMP：把产品私有业务状态导成 JSON（供控制器断言菜单/回放/弹窗态）。
 * 只报确定性字段，不报时间/随机量，便于基线零容差比对。 */
static const char * state_json(char * buf, size_t cap)
{
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL || buf == NULL || cap == 0U) return NULL;

    int hot = 0;
    int hot_index = -1;
    for(uint8_t i = 0; i < ctx->state.top_icon_count; i++) {
        if(ctx->views.menu.top_icon_hot[i]) {
            hot++;
            hot_index = (int)i;
        }
    }

    lv_group_t * grp = ui_keypad_get_group();
    lv_obj_t * focused = grp ? lv_group_get_focused(grp) : NULL;
    lv_obj_t * menu = ctx->views.menu.menu_box;
    int menu_hidden = (menu != NULL) ? (int)lv_obj_is_hidden(menu) : 1;

    int n = snprintf(buf, cap,
        "{\"ok\":true,\"menu_state\":%u,\"top_menu_open\":%d,\"menu_hidden\":%d,"
        "\"in_playback_list\":%d,\"in_video_play\":%d,\"pb_delete_confirm_open\":%d,"
        "\"dialog_mask\":%u,"
        "\"top_icon_count\":%u,\"hot_icons\":%d,\"hot_index\":%d,"
        "\"focused\":%d,\"page_rows\":%u,"
        "\"lang_id\":%d,\"lang_pack_count\":%d}",
        (unsigned)ctx->state.current_menu_state,
        (int)ctx->state.top_menu_open,
        menu_hidden,
        (int)ctx->state.in_playback_list,
        (int)ctx->state.in_video_play,
        (int)ctx->state.pb_delete_confirm_open,
        (unsigned)ctx->state.dialog_layer_mask,
        (unsigned)ctx->state.top_icon_count,
        hot,
        hot_index,
        (focused != NULL) ? 1 : 0,
        (unsigned)ctx->state.playback.paging.page_rows,
        ui_i18n_current_lang_id(),
        ui_i18n_pack_count());
    if(n < 0) return NULL;
    return buf;
}

static const ui_sim_hooks_t k_rg_sim_hooks = {
    .state_json = state_json,
};

const ui_sim_hooks_t * rg_sim_get_hooks(void)
{
    return &k_rg_sim_hooks;
}

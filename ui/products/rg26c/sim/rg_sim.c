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
#include "ui/products/rg26c/views/theme_tokens.h"

#include <stdio.h>

static bool row_is_visually_selected(const rg_mc_row_t * row)
{
    if(row == NULL || row->root == NULL || lv_obj_is_hidden(row->root)) return false;
    uint32_t expected = lv_color_to_u32(lv_color_hex(RG_COLOR_TEXT2));
    if(row->name_label == NULL ||
       lv_color_to_u32(lv_obj_get_style_text_color(row->name_label, LV_PART_MAIN)) != expected) {
        return false;
    }
    if(row->value_label == NULL ||
       lv_color_to_u32(lv_obj_get_style_text_color(row->value_label, LV_PART_MAIN)) != expected) {
        return false;
    }
    if(row->has_icon && row->icon != NULL &&
       lv_obj_get_style_image_recolor_opa(row->icon, LV_PART_MAIN) != LV_OPA_COVER) {
        return false;
    }
    if(row->has_arrows) {
        if(row->left_arrow == NULL ||
           lv_obj_get_style_image_recolor_opa(row->left_arrow, LV_PART_MAIN) != LV_OPA_COVER) {
            return false;
        }
        if(row->right_arrow == NULL ||
           lv_obj_get_style_image_recolor_opa(row->right_arrow, LV_PART_MAIN) != LV_OPA_COVER) {
            return false;
        }
    }
    return true;
}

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

    /* 当前 indev 关联的组可能被 popup_stack 切换过（dialog_popup.group 等），
     * 必须用 lv_indev_get_group 取当前组，而非固定的 keypad 组 s_group。 */
    lv_indev_t * indev = ui_keypad_get_indev();
    lv_group_t * grp = indev ? lv_indev_get_group(indev) : NULL;
    lv_obj_t * focused = grp ? lv_group_get_focused(grp) : NULL;
    lv_obj_t * menu = ctx->views.menu.menu_box;
    int menu_hidden = (menu != NULL) ? (int)lv_obj_is_hidden(menu) : 1;

    int submenu_sel_visual = 0;
    if(ctx->state.current_menu_state != RG_MENU_NONE &&
       ctx->state.submenu_index < RG_MAX_SUBMENU_ROWS) {
        submenu_sel_visual = row_is_visually_selected(&ctx->views.menu.submenu_rows[ctx->state.submenu_index]) ? 1 : 0;
    }
    int badpixel_sel_visual = 0;
    if(ctx->state.badpixel_open &&
       ctx->state.badpixel_index < RG_BADPIXEL_ROWS) {
        badpixel_sel_visual = row_is_visually_selected(&ctx->views.menu.badpixel_rows[ctx->state.badpixel_index]) ? 1 : 0;
    }

    int n = snprintf(buf, cap,
        "{\"ok\":true,\"menu_state\":%u,\"top_menu_open\":%d,\"menu_hidden\":%d,"
        "\"in_playback_list\":%d,\"in_video_play\":%d,\"pb_delete_confirm_open\":%d,"
        "\"dialog_mask\":%u,"
        "\"top_icon_count\":%u,\"hot_icons\":%d,\"hot_index\":%d,"
        "\"focused\":%d,\"page_rows\":%u,"
        "\"lang_id\":%d,\"lang_pack_count\":%d,"
        "\"submenu_item_state\":%u,\"submenu_selected_visual\":%d,"
        "\"badpixel_selected_visual\":%d}",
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
        ui_i18n_pack_count(),
        (unsigned)ctx->state.submenu_item_state,
        submenu_sel_visual,
        badpixel_sel_visual);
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

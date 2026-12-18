/*
 * RG26C 产品层——菜单控制器（本产品导航状态机核心）。
 *
 * 菜单树三层：
 *   L1 右侧环形顶层菜单：最多 12 个功能域槽位，可视窗口固定 7 槽，
 *      当前槽置顶、其余按环形顺序下排（rg_menu_view_update_ring_positions）；
 *   L2 二级子菜单：8 行预分配池，末行恒为"返回"；
 *   L3 坏点面板 / 确认弹窗（window_box，对应原工程 ui_window） / 日期编辑器（date_box，对应原工程 ui_Setdate）。
 * 另有全局关机弹窗与轻提示条挂在 lv_layer_top()，用 dialog_layer_mask 位掩码
 * 管理叠加，全部关闭后才向主控发 exit_dialog_box。
 *
 * 3 键导航（ENTER/UP/DOWN，无 ESC）：每层切换都"清空焦点组→重新入组"，
 * 按键事件派发到焦点对象回调后由本文件手动 lv_group_focus_obj 移动焦点，
 * 不依赖 LVGL 组内默认导航。行编辑用"单对象焦点组"实现：SELECT 态组内只有
 * 当前行，UP/DOWN 自然变成调值键（bind_submenu_focus(single_selected=true)）。
 *
 * IPC 关系：调值即发对应请求（乐观更新 UI），权威状态再由 rg_ipc_bridge.c
 * 的通知回调刷新；弹窗类走 ASK→RUN→END 状态机等响应。
 */
#include "ui/products/rg26c/features/menu_ctrl.h"
#include "ui/base/keypad_indev.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/features/playback_ctrl.h"
#include "ui/products/rg26c/views/layout_metrics.h"

#include <stdio.h>
#include <string.h>

static void restore_dialog_or_underlying_focus(rg_app_ctx_t * ctx);
static void bind_submenu_focus(rg_app_ctx_t * ctx, bool single_selected);
static void bind_badpixel_focus(rg_app_ctx_t * ctx, bool single_selected);
static void bind_date_editor_focus(rg_app_ctx_t * ctx, bool single_editing);
static void close_window_to_submenu(rg_app_ctx_t * ctx);

/* 各功能域 L2 行数（含末尾"返回"行），必须与 menu_view 的 populate 分支一致 */
static uint8_t submenu_row_count_for(rg_menu_domain_t dom)
{
    switch(dom) {
    case RG_MENU_IMAGE_MODE:   return 4U;
    case RG_MENU_VISIBLE_PAR:  return 5U;
    case RG_MENU_INFRARED_PAR: return 4U;
    case RG_MENU_GNSS:         return 3U;
    case RG_MENU_COMPASS:      return 6U;
    case RG_MENU_SETTINGS:     return 8U;
    case RG_MENU_PSEUDOCOLOR:  return 2U;
    case RG_MENU_RANGEFINDER:  return 4U;
    case RG_MENU_DISPLAY:      return 6U;
    case RG_MENU_PANTILT:      return 7U;
    default:                   return 0U;
    }
}

/* 判断某功能域是否应从 L1 焦点组中剔除：单可见光模式隐藏红外参数域，
 * 单红外模式隐藏可见光参数域，融合模式两域均保留。
 * 画中画开启且非图像模式返回时不过滤（两路参数都可调）；
 * from_image_mode_ret 仅在从"图像模式"域返回时为 true——融合模式可能刚被
 * 切换，此时即使画中画开启也要按新模式立即过滤。 */
static bool is_domain_skipped_in_top(const rg_state_t * st, rg_menu_domain_t dom, bool from_image_mode_ret)
{
    if(st == NULL) return false;
    if(!from_image_mode_ret && st->pip_power_idx == 0U) {
        return false; /* 画中画开启时可见光与红外参数均保留 */
    }
    if(st->fusion_mode_idx == 0U && dom == RG_MENU_INFRARED_PAR) return true;
    if(st->fusion_mode_idx == 1U && dom == RG_MENU_VISIBLE_PAR) return true;
    return false;
}

/* 重建 L1 焦点组：被过滤域图标仍显示但不可聚焦（不入组），
 * 焦点落到 target_slot 并刷新环形窗口位置与左侧名称提示框。 */
static void bind_top_focus_group(rg_app_ctx_t * ctx, uint8_t target_slot, bool from_image_mode_ret)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    for(uint8_t i = 0; i < st->top_icon_count; i++) {
        rg_menu_view_set_top_icon_hot(mv, st, i, i == target_slot);
        if(!is_domain_skipped_in_top(st, st->top_domains[i], from_image_mode_ret)) {
            lv_group_add_obj(grp, mv->top_icons[i]);
        }
    }
    st->top_current_slot = target_slot;
    rg_menu_view_update_ring_positions(mv, st);
    if(target_slot < st->top_icon_count && mv->top_icons[target_slot] != NULL) {
        lv_group_focus_obj(mv->top_icons[target_slot]);
        lv_label_set_text(mv->tooltip_label,
                          ui_i18n_tr(rg_menu_domain_title_zh(st->top_domains[target_slot])));
        lv_obj_set_hidden(mv->tooltip_box, false);
    }
}

/* 打开 L1 顶层菜单（主控 M 键通知或模拟器触发）：隐藏所有下层面板，
 * 焦点回到槽 0；menu_open=true 使右侧俯仰刻度尺让位（避免与菜单重叠）。 */
void rg_menu_open_top(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    if(ctx->state.dialog_layer_mask != 0U ||
       ctx->state.in_playback_list || ctx->state.in_video_play) {
        return;
    }
    ctx->state.top_menu_open = true;
    ctx->state.current_menu_state = RG_MENU_NONE;
    lv_obj_set_hidden(ctx->views.menu.menu_box, false);
    lv_obj_set_hidden(ctx->views.menu.submenu_box, true);
    lv_obj_set_hidden(ctx->views.menu.badpixel_box, true);
    lv_obj_set_hidden(ctx->views.menu.window_box, true);
    lv_obj_set_hidden(ctx->views.menu.date_box, true);

    /* 打开主菜单时隐藏右侧俯仰刻度尺 */
    rg_osd_set_compass_visible(&ctx->views.osd, ctx->state.compass_power_idx == 0U, true);
    bind_top_focus_group(ctx, 0U, false);
}

/* 关闭全部菜单层级并清空焦点组。send_exit_req=true 通知主控退出菜单态，
 * 此后硬件按键通知将走边条图标刷新而非菜单导航（见 on_key_event 二选一）。 */
void rg_menu_close_all(rg_app_ctx_t * ctx, bool send_exit_req)
{
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;

    if(st->hint_mode == RG_HINT_COMPASS_CALIB_RUN || st->hint_mode == RG_HINT_COMPASS_CALIB_END) {
        UiRequestStopCompassCalibration req = { .saveFlag = 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
    }
    if(st->in_video_play ||
       (ctx->views.playback.video_screen != NULL &&
        lv_screen_active() == ctx->views.playback.video_screen)) {
        (void)ui_ipc_send_stop_media_file_play();
        st->in_video_play = false;
    }
    if(st->in_playback_list ||
       (ctx->views.playback.screen != NULL &&
        lv_screen_active() == ctx->views.playback.screen) ||
       (ctx->views.playback.video_screen != NULL &&
        lv_screen_active() == ctx->views.playback.video_screen)) {
        st->in_playback_list = false;
        st->in_video_play = false;
        st->pb_delete_confirm_open = false;
        st->pb_delete_target[0] = '\0';
        st->pb_item_state = 0U;
        rg_playback_view_hide_delete_dialog(&ctx->views.playback);
        (void)ui_ipc_send_exit_playback_list();
        if((st->dialog_layer_mask & RG_DLG_LAYER_SELFTEST) == 0U &&
           ctx->views.osd.main_screen != NULL &&
           lv_screen_active() != ctx->views.osd.main_screen) {
            lv_screen_load(ctx->views.osd.main_screen);
        }
    }

    st->top_menu_open = false;
    st->current_menu_state = RG_MENU_NONE;
    st->submenu_item_state = RG_ITEM_NAV_STATE;
    st->badpixel_open = false;
    st->badpixel_item_state = RG_ITEM_NAV_STATE;
    st->date_editor_open = false;
    st->date_editor_editing = false;
    st->hint_mode = RG_HINT_NONE;

    lv_obj_set_hidden(ctx->views.menu.menu_box, true);
    lv_obj_set_hidden(ctx->views.menu.tooltip_box, true);
    lv_obj_set_hidden(ctx->views.menu.submenu_box, true);
    lv_obj_set_hidden(ctx->views.menu.badpixel_box, true);
    rg_menu_view_hide_window(&ctx->views.menu);
    lv_obj_set_hidden(ctx->views.menu.date_box, true);

    for(uint8_t i = 0; i < st->top_icon_count; i++) {
        rg_menu_view_set_top_icon_hot(&ctx->views.menu, st, i, false);
    }

    if(st->dialog_layer_mask != 0U) {
        restore_dialog_or_underlying_focus(ctx);
    } else {
        lv_group_t * grp = ui_keypad_get_group();
        if(grp != NULL) lv_group_remove_all_objs(grp);
    }

    rg_osd_set_compass_visible(&ctx->views.osd, st->compass_power_idx == 0U, false);
    if(send_exit_req) {
        (void)ui_ipc_send_exit_menu();
    }
}

/* 主控下发 MAIN_MENU_OPERATE(action=0, option=0) 时逐级退出一层，顶层时退出菜单并发 EXIT_MENU_MODE */
void rg_menu_go_back_one_level(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    if(st->in_video_play) {
        (void)ui_ipc_send_stop_media_file_play();
    } else if(st->in_playback_list) {
        if(st->pb_delete_confirm_open) {
            st->pb_delete_confirm_open = false;
            st->pb_delete_target[0] = '\0';
            rg_playback_view_hide_delete_dialog(&ctx->views.playback);
            rg_playback_restore_focus(ctx);
        } else if(st->pb_item_state == 1U) {
            st->pb_item_state = 0U;
            rg_playback_restore_focus(ctx);
        } else {
            st->in_playback_list = false;
            if((st->dialog_layer_mask & RG_DLG_LAYER_SELFTEST) == 0U &&
               ctx->views.osd.main_screen != NULL) {
                lv_screen_load(ctx->views.osd.main_screen);
            }
            rg_menu_return_to_top(ctx, RG_MENU_PLAYBACK);
            (void)ui_ipc_send_exit_playback_list();
        }
    } else if(st->badpixel_open) {
        if(st->badpixel_item_state == RG_ITEM_SELECT_STATE) {
            st->badpixel_item_state = RG_ITEM_NAV_STATE;
            bind_badpixel_focus(ctx, false);
        } else {
            st->badpixel_open = false;
            lv_obj_set_hidden(mv->badpixel_box, true);
            st->submenu_item_state = RG_ITEM_NAV_STATE;
            bind_submenu_focus(ctx, false);
        }
    } else if(st->date_editor_open) {
        if(st->date_editor_editing) {
            st->date_editor_editing = false;
            bind_date_editor_focus(ctx, false);
        } else {
            st->date_editor_open = false;
            lv_obj_set_hidden(mv->date_box, true);
            st->submenu_item_state = RG_ITEM_NAV_STATE;
            bind_submenu_focus(ctx, false);
        }
    } else if(st->hint_mode != RG_HINT_NONE) {
        if(st->hint_mode == RG_HINT_FORMAT_SD_RUN || st->hint_mode == RG_HINT_FACTORY_RESET_RUN) {
            return;
        }
        if(st->hint_mode == RG_HINT_COMPASS_CALIB_RUN || st->hint_mode == RG_HINT_COMPASS_CALIB_END) {
            UiRequestStopCompassCalibration req = { .saveFlag = 0U };
            (void)ui_ipc_send_stop_compass_calibration(&req);
        }
        close_window_to_submenu(ctx);
    } else if(st->current_menu_state != RG_MENU_NONE) {
        if(st->submenu_item_state == RG_ITEM_SELECT_STATE) {
            st->submenu_item_state = RG_ITEM_NAV_STATE;
            bind_submenu_focus(ctx, false);
        } else {
            rg_menu_return_to_top(ctx, st->current_menu_state);
        }
    } else if(st->top_menu_open) {
        rg_menu_close_all(ctx, true);
    }

    if(st->dialog_layer_mask != 0U) {
        restore_dialog_or_underlying_focus(ctx);
    }
}

/* L2 → L1：聚焦刚才所在功能域槽位。domain==IMAGE_MODE 时置 from_image_mode_ret，
 * 让刚切换的融合模式立即生效于可见光/红外域过滤。 */
void rg_menu_return_to_top(rg_app_ctx_t * ctx, rg_menu_domain_t domain)
{
    if(ctx == NULL) return;
    ctx->state.current_menu_state = RG_MENU_NONE;
    ctx->state.submenu_item_state = RG_ITEM_NAV_STATE;
    lv_obj_set_hidden(ctx->views.menu.submenu_box, true);

    int slot = rg_menu_view_find_domain_slot(&ctx->state, domain);
    if(slot < 0) slot = 0;
    bind_top_focus_group(ctx, (uint8_t)slot, domain == RG_MENU_IMAGE_MODE);
}

/* L2 焦点组重建。single_selected=true 即进入 SELECT 编辑态：
 * 组内只留当前行并点亮青色选中样式，UP/DOWN 从此变成调值键；
 * false 恢复 NAV 态：全部行入组、清除选中色、焦点回到 submenu_index。 */
static void bind_submenu_focus(rg_app_ctx_t * ctx, bool single_selected)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    if(single_selected) {
        lv_group_add_obj(grp, mv->submenu_rows[st->submenu_index].root);
        lv_group_focus_obj(mv->submenu_rows[st->submenu_index].root);
        rg_mc_row_set_selected(&mv->submenu_rows[st->submenu_index], true);
    } else {
        for(uint8_t i = 0; i < st->submenu_count; i++) {
            rg_mc_row_set_selected(&mv->submenu_rows[i], false);
            lv_group_add_obj(grp, mv->submenu_rows[i].root);
        }
        if(st->submenu_index < st->submenu_count) {
            lv_group_focus_obj(mv->submenu_rows[st->submenu_index].root);
        }
    }
}

/* L1 ENTER 进入某功能域：RETURN 直接关菜单、PLAYBACK 移交回放控制器，
 * 其余填充 L2 行池并进入 NAV 态。 */
static void open_submenu(rg_app_ctx_t * ctx, rg_menu_domain_t dom)
{
    if(ctx == NULL) return;
    if(dom == RG_MENU_RETURN) {
        rg_menu_close_all(ctx, true);
        return;
    }
    if(dom == RG_MENU_PLAYBACK) {
        rg_playback_enter_from_menu(ctx);
        return;
    }

    uint8_t rows = submenu_row_count_for(dom);
    if(rows == 0U) return;

    ctx->state.current_menu_state = dom;
    ctx->state.submenu_count = rows;
    ctx->state.submenu_index = 0U;
    ctx->state.submenu_item_state = RG_ITEM_NAV_STATE;

    lv_obj_set_hidden(ctx->views.menu.tooltip_box, true);
    rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, dom);
    lv_obj_set_hidden(ctx->views.menu.submenu_box, false);

    /* 确保对应顶层图标保持 *-2.png 高亮 */
    int slot = rg_menu_view_find_domain_slot(&ctx->state, dom);
    for(uint8_t i = 0; i < ctx->state.top_icon_count; i++) {
        rg_menu_view_set_top_icon_hot(&ctx->views.menu, &ctx->state, i, (int)i == slot);
    }

    bind_submenu_focus(ctx, false);
}

/* ---- 1. 顶层环形菜单按键事件 ---- */
/* L1 焦点图标回调：FOCUSED/DEFOCUSED 维护 *-2.png 高亮与名称提示；
 * UP/DOWN 环形移槽（模 count 回绕），ENTER 进入对应功能域。 */
static void top_icon_event_cb(lv_event_t * e)
{
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint8_t slot = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        if(slot < st->top_icon_count && st->current_menu_state == RG_MENU_NONE) {
            rg_menu_view_set_top_icon_hot(mv, st, slot, true);
            lv_label_set_text(mv->tooltip_label,
                              ui_i18n_tr(rg_menu_domain_title_zh(st->top_domains[slot])));
            lv_obj_set_hidden(mv->tooltip_box, false);
        }
        return;
    }
    if(code == LV_EVENT_DEFOCUSED) {
        if(slot < st->top_icon_count && st->current_menu_state == RG_MENU_NONE) {
            rg_menu_view_set_top_icon_hot(mv, st, slot, false);
        }
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    int count = (int)st->top_icon_count;
    if(count <= 0) return;

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        int dir = (key == LV_KEY_DOWN) ? 1 : -1;
        int next = ((int)st->top_current_slot + dir + count) % count;
        /* 循环跳过被过滤域，最多 count 次，防止全部被过滤时死循环 */
        for(int guard = 0; guard < count && is_domain_skipped_in_top(st, st->top_domains[next], false); guard++) {
            next = (next + dir + count) % count;
        }
        st->top_current_slot = (uint8_t)next;
        rg_menu_view_update_ring_positions(mv, st);
        for(uint8_t i = 0; i < st->top_icon_count; i++) {
            rg_menu_view_set_top_icon_hot(mv, st, i, i == st->top_current_slot);
        }
        lv_group_focus_obj(mv->top_icons[st->top_current_slot]);
    } else if(key == LV_KEY_ENTER) {
        if(st->top_current_slot < st->top_icon_count) {
            open_submenu(ctx, st->top_domains[st->top_current_slot]);
        }
    }
}

/* ---- 2. L3 坏点子菜单控制 ---- */
/* 坏点面板行索引：row0 只读"坏点数量"不入焦点组；1=阈值 2=清除 3=恢复 4=保存 5=返回 */
static void bind_badpixel_focus(rg_app_ctx_t * ctx, bool single_selected)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    if(single_selected) {
        lv_group_add_obj(grp, mv->badpixel_rows[st->badpixel_index].root);
        lv_group_focus_obj(mv->badpixel_rows[st->badpixel_index].root);
        rg_mc_row_set_selected(&mv->badpixel_rows[st->badpixel_index], true);
    } else {
        for(uint8_t i = 1U; i < RG_BADPIXEL_ROWS; i++) {
            rg_mc_row_set_selected(&mv->badpixel_rows[i], false);
            lv_group_add_obj(grp, mv->badpixel_rows[i].root);
        }
        lv_group_focus_obj(mv->badpixel_rows[st->badpixel_index].root);
    }
}

/* 从红外参数域"坏点清除"行进入 L3：先把当前阈值下发主控同步，
 * 面板对齐到 L2 左侧（OUT_LEFT_MID），焦点从 row1 阈值开始。 */
static void open_badpixel_l3(rg_app_ctx_t * ctx)
{
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    UiRequestInfraredSetBadPixelThreshold req = { .threshold = st->bp_threshold };
    (void)ui_ipc_send_infrared_set_bad_pixel_threshold(&req);

    st->badpixel_open = true;
    st->badpixel_index = 1U;
    st->badpixel_item_state = RG_ITEM_NAV_STATE;
    rg_menu_view_populate_badpixel(mv, st);
    lv_obj_set_hidden(mv->badpixel_box, false);
    /* LVGL 坑：align_to 依赖目标最新尺寸，须先强制布局再对齐，否则用旧尺寸错位 */
    lv_obj_update_layout(mv->badpixel_box);
    lv_obj_align_to(mv->badpixel_box, mv->submenu_box, LV_ALIGN_OUT_LEFT_MID, -20, 0);
    bind_badpixel_focus(ctx, false);
}

/* L3 行按键：NAV 态 1..5 环形移动；ENTER 按行分派——
 * row1 进入阈值编辑（SELECT 单对象组），row2..4 发坏点操作请求
 * （opType = 行号-2：0=清除 1=恢复 2=保存），row5 退回 L2。
 * SELECT 态 UP/DOWN 在通知给定的 [bp_min, bp_max] 内步进阈值，
 * 每步即时下发（主控实时预览坏点判定效果）。 */
static void badpixel_row_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(st->badpixel_item_state == RG_ITEM_NAV_STATE) {
        if(key == LV_KEY_UP) {
            st->badpixel_index = (st->badpixel_index <= 1U) ? 5U : (uint8_t)(st->badpixel_index - 1U);
            lv_group_focus_obj(mv->badpixel_rows[st->badpixel_index].root);
        } else if(key == LV_KEY_DOWN) {
            st->badpixel_index = (st->badpixel_index >= 5U) ? 1U : (uint8_t)(st->badpixel_index + 1U);
            lv_group_focus_obj(mv->badpixel_rows[st->badpixel_index].root);
        } else if(key == LV_KEY_ENTER) {
            if(st->badpixel_index == 1U) {
                st->badpixel_item_state = RG_ITEM_SELECT_STATE;
                bind_badpixel_focus(ctx, true);
            } else if(st->badpixel_index >= 2U && st->badpixel_index <= 4U) {
                UiRequestInfraredBadPixelOperate op = { .opType = (ROE_U8)(st->badpixel_index - 2U) };
                (void)ui_ipc_send_infrared_bad_pixel_operate(&op);
            } else if(st->badpixel_index == 5U) {
                st->badpixel_open = false;
                lv_obj_set_hidden(mv->badpixel_box, true);
                st->submenu_item_state = RG_ITEM_NAV_STATE;
                bind_submenu_focus(ctx, false);
            }
        }
    } else {
        if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
            if(key == LV_KEY_UP) {
                if(st->bp_threshold > st->bp_min) st->bp_threshold--;
                if(st->bp_threshold < st->bp_min) st->bp_threshold = st->bp_min;
            } else {
                if(st->bp_threshold < st->bp_max) st->bp_threshold++;
                if(st->bp_threshold > st->bp_max) st->bp_threshold = st->bp_max;
            }
            lv_label_set_text_fmt(mv->badpixel_rows[1].value_label, "%u", (unsigned)st->bp_threshold);
            UiRequestInfraredSetBadPixelThreshold req = { .threshold = st->bp_threshold };
            (void)ui_ipc_send_infrared_set_bad_pixel_threshold(&req);
        } else if(key == LV_KEY_ENTER) {
            st->badpixel_item_state = RG_ITEM_NAV_STATE;
            bind_badpixel_focus(ctx, false);
        }
    }
}

/* ---- 3. 确认/信息弹窗（window_box，对应原工程 ui_window）控制 ---- */
/* 弹窗按钮焦点组：只显示存在的按钮；init_idx 决定初始焦点（无确定键时落取消） */
static void bind_window_focus(rg_app_ctx_t * ctx, bool show_ok, bool show_cancel, uint8_t init_idx)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_menu_view_t * mv = &ctx->views.menu;
    if(show_ok) lv_group_add_obj(grp, mv->window_ok);
    if(show_cancel) lv_group_add_obj(grp, mv->window_cancel);

    ctx->state.hint_btn_index = init_idx;
    if(init_idx == 1U && show_cancel) {
        lv_group_focus_obj(mv->window_cancel);
    } else if(show_ok) {
        lv_group_focus_obj(mv->window_ok);
    }
}

/* 弹窗关闭统一出口：回到 L2 NAV 态并重建行焦点组 */
static void close_window_to_submenu(rg_app_ctx_t * ctx)
{
    ctx->state.hint_mode = RG_HINT_NONE;
    rg_menu_view_hide_window(&ctx->views.menu);
    ctx->state.submenu_item_state = RG_ITEM_NAV_STATE;
    bind_submenu_focus(ctx, false);
}

/* 打开菜单内弹窗并置 hint_mode（后续 ENTER 语义由该模式决定）。
 * offset_x：相对 L2 面板的水平偏移，校准长文本用 RG_HINT_CALIB_OFFSET_X 右移防遮挡。 */
static void open_window_dialog(rg_app_ctx_t * ctx, rg_hint_mode_t mode, const char * text,
                               bool show_ok, bool show_cancel, int32_t offset_x)
{
    ctx->state.hint_mode = mode;
    rg_menu_view_show_window(&ctx->views.menu, text, show_ok, show_cancel, offset_x);
    bind_window_focus(ctx, show_ok, show_cancel, show_ok ? 0U : 1U);
}

/* 弹窗按钮按键：UP/DOWN 在确定/取消间切换；ENTER 按 hint_mode 分派：
 * CALIB_ASK 确定→发开始校准(method=0,number=-1 不限点数)并转 RUN；
 * CALIB_RUN 取消→中止校准(saveFlag=0 不保存)；
 * CALIB_END 确定/取消→停止校准并按 saveFlag=1/0 决定是否保存；
 * COMPASS_SAVE 确定→发保存罗盘配置；
 * FACTORY_RESET_ASK / FORMAT_SD_ASK 确定→转 RUN 并清空焦点组（执行期间屏蔽按键），
 * 等主控响应回调切到 *_END 结果弹窗。 */
static void window_btn_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint8_t btn_idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        if(!lv_obj_is_hidden(mv->window_ok) && !lv_obj_is_hidden(mv->window_cancel)) {
            st->hint_btn_index = (btn_idx == 0U) ? 1U : 0U;
            lv_group_focus_obj(st->hint_btn_index == 0U ? mv->window_ok : mv->window_cancel);
        }
        return;
    }
    if(key != LV_KEY_ENTER) return;

    switch(st->hint_mode) {
    case RG_HINT_COMPASS_CALIB_ASK:
        if(btn_idx == 0U) {
            char msg[512];
            snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s",
                     ui_i18n_tr("请先将设备水平旋转360度"),
                     ui_i18n_tr("再将设备抬头45°旋转360度"),
                     ui_i18n_tr("最后将设备低头45°旋转360度"),
                     ui_i18n_tr("校准中"));
            UiRequestStartCompassCalibration req = { .method = 0U, .number = -1 };
            (void)ui_ipc_send_start_compass_calibration(&req);
            open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_RUN, msg, false, true, RG_HINT_CALIB_OFFSET_X);
        } else {
            close_window_to_submenu(ctx);
        }
        break;

    case RG_HINT_COMPASS_CALIB_RUN: {
        UiRequestStopCompassCalibration req = { .saveFlag = 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        close_window_to_submenu(ctx);
        break;
    }

    case RG_HINT_COMPASS_CALIB_END: {
        UiRequestStopCompassCalibration req = { .saveFlag = (btn_idx == 0U) ? 1U : 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        close_window_to_submenu(ctx);
        break;
    }

    case RG_HINT_COMPASS_SAVE:
        if(btn_idx == 0U) {
            (void)ui_ipc_send_save_compass_config();
        }
        close_window_to_submenu(ctx);
        break;

    case RG_HINT_FACTORY_RESET_ASK:
        if(btn_idx == 0U) {
            st->hint_mode = RG_HINT_FACTORY_RESET_RUN;
            lv_obj_set_hidden(mv->window_cancel, true);
            lv_group_remove_all_objs(ui_keypad_get_group());
            (void)ui_ipc_send_restore_factory();
        } else {
            close_window_to_submenu(ctx);
        }
        break;

    case RG_HINT_FORMAT_SD_ASK:
        if(btn_idx == 0U) {
            st->hint_mode = RG_HINT_FORMAT_SD_RUN;
            rg_menu_view_show_window(mv, ui_i18n_tr("正在格式化，请勿进行任何操作"),
                                     false, false, RG_HINT_OFFSET_X);
            lv_group_remove_all_objs(ui_keypad_get_group());
            (void)ui_ipc_send_format_disk();
        } else {
            close_window_to_submenu(ctx);
        }
        break;

    case RG_HINT_FACTORY_RESET_END:
    case RG_HINT_FORMAT_SD_END:
    case RG_HINT_WIFI_INFO:
    case RG_HINT_VERSION_INFO:
    default:
        close_window_to_submenu(ctx);
        break;
    }
}

/* ---- 4. 日期时间设置弹窗（date_box，对应原工程 ui_Setdate）控制 ---- */
/* 日期编辑器 8 个焦点槽：0..5=年月日时分秒数字框，6=确定，7=取消 */
static lv_obj_t * date_editor_focus_obj(rg_menu_view_t * mv, uint8_t idx)
{
    if(idx < 6U) return mv->date_spins[idx].num_label;
    if(idx == 6U) return mv->date_ok;
    return mv->date_cancel;
}

/* single_editing=true：仅当前字段入组并显示上下箭头（调值态）；
 * false：8 槽全部入组（选字段态），箭头全部隐藏。 */
static void bind_date_editor_focus(rg_app_ctx_t * ctx, bool single_editing)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    for(uint8_t i = 0U; i < 6U; i++) {
        rg_date_spin_set_editing(&mv->date_spins[i], single_editing && i == st->date_editor_index, false);
    }
    if(single_editing) {
        lv_obj_t * obj = date_editor_focus_obj(mv, st->date_editor_index);
        lv_group_add_obj(grp, obj);
        lv_group_focus_obj(obj);
    } else {
        for(uint8_t i = 0U; i < 8U; i++) {
            lv_group_add_obj(grp, date_editor_focus_obj(mv, i));
        }
        lv_group_focus_obj(date_editor_focus_obj(mv, st->date_editor_index));
    }
}

/* 打开日期编辑器：以当前时钟为初值（年份下限 2025，防 RTC 未同步的脏值），
 * 面板对齐到 L2 左侧。 */
static void open_date_editor(rg_app_ctx_t * ctx)
{
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    ui_clock_now(&st->edit_dt);
    if(st->edit_dt.year < 2025) st->edit_dt.year = 2025;
    st->date_editor_open = true;
    st->date_editor_index = 0U;
    st->date_editor_editing = false;

    rg_menu_view_sync_date_spins(mv, &st->edit_dt);
    lv_obj_set_hidden(mv->date_box, false);
    lv_obj_update_layout(mv->date_box);
    lv_obj_align_to(mv->date_box, mv->submenu_box, LV_ALIGN_OUT_LEFT_MID, RG_HINT_OFFSET_X, RG_HINT_OFFSET_Y);
    bind_date_editor_focus(ctx, false);
}

/* 日期编辑器按键：选字段态 UP/DOWN 在 8 槽环形移动，ENTER 进入字段编辑
 * 或触发确定/取消；编辑态 UP/DOWN 调值（年 2025..2199 截断、月/日回绕、
 * 时分秒模回绕），ENTER 退回选字段态。确定槽发 SetSystemTime 后关闭。 */
static void date_editor_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(!st->date_editor_editing) {
        if(key == LV_KEY_UP) {
            st->date_editor_index = (uint8_t)((st->date_editor_index + 7U) % 8U);
            lv_group_focus_obj(date_editor_focus_obj(mv, st->date_editor_index));
        } else if(key == LV_KEY_DOWN) {
            st->date_editor_index = (uint8_t)((st->date_editor_index + 1U) % 8U);
            lv_group_focus_obj(date_editor_focus_obj(mv, st->date_editor_index));
        } else if(key == LV_KEY_ENTER) {
            if(st->date_editor_index < 6U) {
                st->date_editor_editing = true;
                bind_date_editor_focus(ctx, true);
            } else {
                if(st->date_editor_index == 6U) {
                    UiRequestSetSystemTime req = {
                        .year   = (ROE_S16)st->edit_dt.year,
                        .month  = (ROE_S8)st->edit_dt.month,
                        .day    = (ROE_S8)st->edit_dt.day,
                        .hour   = (ROE_S8)st->edit_dt.hour,
                        .minute = (ROE_S8)st->edit_dt.minute,
                        .second = (ROE_S8)st->edit_dt.second,
                    };
                    (void)ui_ipc_send_set_system_time(&req);
                }
                st->date_editor_open = false;
                lv_obj_set_hidden(mv->date_box, true);
                st->submenu_item_state = RG_ITEM_NAV_STATE;
                bind_submenu_focus(ctx, false);
            }
        }
    } else {
        if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
            int d = (key == LV_KEY_DOWN) ? 1 : -1;
            switch(st->date_editor_index) {
            case 0U:
                st->edit_dt.year += d;
                if(st->edit_dt.year < 2025) st->edit_dt.year = 2025;
                if(st->edit_dt.year > 2199) st->edit_dt.year = 2199;
                break;
            case 1U:
                st->edit_dt.month += d;
                if(st->edit_dt.month < 1) st->edit_dt.month = 12;
                if(st->edit_dt.month > 12) st->edit_dt.month = 1;
                break;
            case 2U: {
                int max_d = (int)ui_media_days_in_month(st->edit_dt.year, st->edit_dt.month);
                st->edit_dt.day += d;
                if(st->edit_dt.day < 1) st->edit_dt.day = (int8_t)max_d;
                if(st->edit_dt.day > max_d) st->edit_dt.day = 1;
                break;
            }
            case 3U:
                st->edit_dt.hour = (int8_t)((st->edit_dt.hour + d + 24) % 24);
                break;
            case 4U:
                st->edit_dt.minute = (int8_t)((st->edit_dt.minute + d + 60) % 60);
                break;
            case 5U:
                st->edit_dt.second = (int8_t)((st->edit_dt.second + d + 60) % 60);
                break;
            default:
                break;
            }
            int max_day = (int)ui_media_days_in_month(st->edit_dt.year, st->edit_dt.month);
            /* 改年/月后钳制日（如 1 月 31 日切到 2 月），避免非法日期下发 */
            if(st->edit_dt.day > max_day) st->edit_dt.day = (int8_t)max_day;
            rg_menu_view_sync_date_spins(mv, &st->edit_dt);
        } else if(key == LV_KEY_ENTER) {
            st->date_editor_editing = false;
            bind_date_editor_focus(ctx, false);
        }
    }
}

/* ---- 5. L2 子菜单行按键处理 ---- */
/* 亮度/对比度/透雾强度等 0..8 共 9 档，UP/DOWN 环形回绕 */
static int step_wrap_0_8(int val, uint32_t key)
{
    int next = val + ((key == LV_KEY_DOWN) ? 1 : -1);
    if(next < 0) next = 8;
    if(next > 8) next = 0;
    return next;
}

/* SELECT 态调值总分派：按 current_menu_state + submenu_index 定位参数，
 * 本地乐观更新后立即发对应 9341 请求；末尾统一重填 L2 并恢复选中高亮
 * （populate 会重置行样式）。个别分支提前 return，把刷新交给 IPC 回调。
 *
 * 强耦合约束：各域 idx == N 分支与 menu_view.c（populate_submenu 行序）及
 * rg_ipc_bridge.c:108（显示域下标 2 放大倍率直写 submenu_rows[2]）按裸下标强耦合。
 * 3 键调值方向约定：常规参数/枚举/档位统一 DOWN +1、UP -1（由 dir 驱动），
 * 唯独罗盘磁偏角两行（idx 2/3）相反：UP +1°/+0.01°、DOWN -1°/-0.01°。 */
static void handle_submenu_adjust_key(rg_app_ctx_t * ctx, uint32_t key)
{
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint8_t idx = st->submenu_index;
    int dir = (key == LV_KEY_DOWN) ? 1 : -1;

    switch(st->current_menu_state) {
    case RG_MENU_IMAGE_MODE:
        if(idx == 0U) { /* 0: 日夜切换 */
            st->day_night_idx ^= 1U;
            UiRequestAdjustDayNight req = { .mode = st->day_night_idx };
            (void)ui_ipc_send_day_night(&req);
        } else if(idx == 1U) { /* 1: 模式切换 */
            /* 融合模式档数随 MCF 能力为 3（含融合）或 2；OSD 图标先行切换，
             * 主控 ObserveMode 通知到达后再次校准 */
            uint8_t cnt = (st->fusion_mode_count >= 2U) ? st->fusion_mode_count : 2U;
            st->fusion_mode_idx = (uint8_t)(((int)st->fusion_mode_idx + dir + (int)cnt) % (int)cnt);
            rg_osd_set_observe_mode(&ctx->views.osd, st->fusion_mode_idx);
            UiRequestSwitchMainObserveMode req = { .mainObserveMode = st->fusion_mode_idx };
            (void)ui_ipc_send_observe_mode(&req);
        } else if(idx == 2U) { /* 2: 目标识别 */
            st->detect_sw_idx ^= 1U;
            /* UI 索引与协议开关值相反：UI 0=开，协议 sw 1=开 */
            UiRequestAdjustRecognitionSwitch req = { .sw = (st->detect_sw_idx == 0U) ? 1U : 0U };
            (void)ui_ipc_send_recognition_switch(&req);
        }
        break;

    case RG_MENU_VISIBLE_PAR:
        /* 0..8 档 × 12.5 = 协议 0..100 百分比（亮度/对比度/透雾强度同此换算） */
        if(idx == 0U) { /* 0: 亮度 */
            st->vis_brightness = step_wrap_0_8(st->vis_brightness, key);
            UiRequestAdjustCameraBrightness req = { .brightness = (ROE_U8)((float)st->vis_brightness * 12.5f) };
            (void)ui_ipc_send_camera_brightness(&req);
        } else if(idx == 1U) { /* 1: 对比度 */
            st->vis_contrast = step_wrap_0_8(st->vis_contrast, key);
            UiRequestAdjustCameraContrast req = { .contrast = (ROE_U8)((float)st->vis_contrast * 12.5f) };
            (void)ui_ipc_send_camera_contrast(&req);
        } else if(idx == 2U) { /* 2: 透雾开关 */
            st->vis_fog_sw_idx ^= 1U;
            UiRequestAdjustFogSwitch req = { .sw = (st->vis_fog_sw_idx == 0U) ? 1U : 0U };
            (void)ui_ipc_send_fog_switch(&req);
        } else if(idx == 3U) { /* 3: 透雾强度 */
            st->vis_fog_strength = step_wrap_0_8(st->vis_fog_strength, key);
            UiRequestAdjustFogIntensity req = { .intensity = (ROE_U8)((float)st->vis_fog_strength * 12.5f) };
            (void)ui_ipc_send_fog_intensity(&req);
        }
        break;

    case RG_MENU_INFRARED_PAR:
        if(idx == 0U) { /* 0: 亮度 */
            st->ir_brightness = step_wrap_0_8(st->ir_brightness, key);
            UiRequestAdjustInfraredBrightness req = { .brightness = (ROE_U8)((float)st->ir_brightness * 12.5f) };
            (void)ui_ipc_send_infrared_brightness(&req);
        } else if(idx == 1U) { /* 1: 对比度 */
            st->ir_contrast = step_wrap_0_8(st->ir_contrast, key);
            UiRequestAdjustInfraredContrast req = { .contrast = (ROE_U8)((float)st->ir_contrast * 12.5f) };
            (void)ui_ipc_send_infrared_contrast(&req);
        }
        break;

    case RG_MENU_GNSS:
        if(idx == 0U) { /* 0: 开关 */
            st->gnss_power_idx ^= 1U;
            bool on = (st->gnss_power_idx == 0U);
            if(on) st->gnss_first_fix = false;
            rg_osd_set_gnss_switch(&ctx->views.osd, on);
            UiRequestAdjustGnssSwitch req = { .sw = on ? 1U : 0U };
            (void)ui_ipc_send_gnss_switch(&req);
        } else if(idx == 1U) { /* 1: 定位系统 */
            st->gnss_sys_idx = (uint8_t)(((int)st->gnss_sys_idx + dir + 4) % 4);
            UiRequestAdjustGnssSystem req = { .system = st->gnss_sys_idx };
            (void)ui_ipc_send_gnss_system(&req);
        }
        break;

    case RG_MENU_COMPASS:
        if(idx == 0U) { /* 0: 开关 */
            st->compass_power_idx ^= 1U;
            bool on = (st->compass_power_idx == 0U);
            rg_osd_set_compass_visible(&ctx->views.osd, on, true);
            UiRequestAdjustCompassSwitch req = { .sw = on ? 1U : 0U };
            (void)ui_ipc_send_compass_switch(&req);
        } else if(idx == 2U) { /* 2: 磁偏角补偿（整数段，UP +1° / DOWN -1°） */
            /* 磁偏角整数行：UP 加 1°（total 单位 0.01°，+100）。
             * 仅 ≤17900 时允许再加，最大恰达 18000（±180°），防止整度步进越界 */
            if(key == LV_KEY_UP && st->declination_total <= 17900) st->declination_total += 100;
            if(key == LV_KEY_DOWN && st->declination_total >= -17900) st->declination_total -= 100;
            UiRequestSetCompassDeclination req = { .declination = (float)st->declination_total / 100.0f };
            (void)ui_ipc_send_set_compass_declination(&req);
        } else if(idx == 3U) { /* 3: 磁偏角补偿（小数段，UP +0.01° / DOWN -0.01°） */
            /* 磁偏角小数行：步进 0.01°，硬限幅 ±180.00° */
            if(key == LV_KEY_UP && st->declination_total < 18000) st->declination_total += 1;
            if(key == LV_KEY_DOWN && st->declination_total > -18000) st->declination_total -= 1;
            UiRequestSetCompassDeclination req = { .declination = (float)st->declination_total / 100.0f };
            (void)ui_ipc_send_set_compass_declination(&req);
        }
        break;

    case RG_MENU_SETTINGS:
        if(idx == 0U) { /* 0: 语言 */
            /* 动态语言包环形切换：按已加载包数步进 -> 持久化 pack_lang_id 到主控 -> 通知全视图重译 */
            int count = ui_i18n_pack_count();
            if(count > 1) {
                int cur = ui_i18n_current_index();
                int next = (cur + dir + count) % count;
                if(ui_i18n_load_index(next) == 0) {
                    int active = ui_i18n_current_index();
                    int pack_id = ui_i18n_pack_lang_id(active);
                    st->lang_idx = (pack_id >= 0) ? (uint8_t)pack_id : (uint8_t)active;
                    UiRequestSaveLanguageConfig req = { .langType = st->lang_idx };
                    (void)ui_ipc_send_save_language_config(&req);
                    ui_i18n_notify_listeners();
                }
            }
        } else if(idx == 4U) { /* 4: WIFI开关 */
            st->wifi_sw_idx ^= 1U;
            bool on = (st->wifi_sw_idx == 0U);
            rg_osd_set_wifi(&ctx->views.osd, on);
            UiRequestAdjustWifiSwitch req = { .sw = on ? 1U : 0U };
            (void)ui_ipc_send_wifi_switch(&req);
        }
        break;

    case RG_MENU_PSEUDOCOLOR:
        if(idx == 0U) { /* 0: 类型 */
            /* 先存旧值：切换失败响应到达时回滚（rg_menu_on_pseudocolor_rsp） */
            st->pseudo_pre_idx = st->pseudo_idx;
            st->pseudo_idx = (uint8_t)(((int)st->pseudo_idx + dir + 8) % 8);
            UiRequestAdjustInfraredPseudoColor req = { .mode = st->pseudo_idx };
            (void)ui_ipc_send_infrared_pseudo_color(&req);
            return; /* 伪彩标签由响应回调刷新 */
        }
        break;

    case RG_MENU_RANGEFINDER:
        if(idx == 0U) { /* 0: 开关 */
            st->range_power_idx ^= 1U;
            bool on = (st->range_power_idx == 0U);
            rg_osd_set_rangefinder_on(&ctx->views.osd, on);
            /* rangeSwitch=-1 表示本次只动电源开关、不改测距触发 */
            UiRequestRangeFinderOperate req = { .sw = on ? 1 : 0, .rangeSwitch = -1 };
            (void)ui_ipc_send_range_finder_operate(&req);
        } else if(idx == 1U) { /* 1: 测距频率 */
            /* 频率与时长强耦合：切回单次必须把时长归 0；切到 1HZ 且时长为单次时
             * 默认改为"一直"（协议 duration=-1），两条请求都要发 */
            st->range_freq_idx ^= 1U;
            if(st->range_freq_idx == 0U && st->range_dur_idx != 0U) {
                st->range_dur_idx = 0U;
                UiRequestAdjustRangeDuration dur = { .duration = 0 };
                (void)ui_ipc_send_adjust_range_duration(&dur);
            } else if(st->range_freq_idx == 1U && st->range_dur_idx == 0U) {
                st->range_dur_idx = 4U;
                UiRequestAdjustRangeDuration dur = { .duration = -1 };
                (void)ui_ipc_send_adjust_range_duration(&dur);
            }
            UiRequestAdjustRangeFrequency freq = { .freq = st->range_freq_idx };
            (void)ui_ipc_send_range_frequency(&freq);
        } else if(idx == 2U) { /* 2: 测距时长（分钟） */
            /* 时长档位 → 协议值映射：0=单次 10/30/60 分钟 -1=一直；
             * 反向联动：选单次则频率归单次，选非单次则频率切 1HZ */
            static const ROE_S8 k_dur_vals[5] = { 0, 10, 30, 60, -1 };
            st->range_dur_idx = (uint8_t)(((int)st->range_dur_idx + dir + 5) % 5);
            if(st->range_dur_idx == 0U && st->range_freq_idx != 0U) {
                st->range_freq_idx = 0U;
                UiRequestAdjustRangeFrequency freq = { .freq = 0U };
                (void)ui_ipc_send_range_frequency(&freq);
            } else if(st->range_dur_idx != 0U && st->range_freq_idx == 0U) {
                st->range_freq_idx = 1U;
                UiRequestAdjustRangeFrequency freq = { .freq = 1U };
                (void)ui_ipc_send_range_frequency(&freq);
            }
            UiRequestAdjustRangeDuration dur = { .duration = k_dur_vals[st->range_dur_idx] };
            (void)ui_ipc_send_adjust_range_duration(&dur);
        }
        break;

    case RG_MENU_DISPLAY:
        if(idx == 0U) { /* 0: 画中画 */
            st->pip_power_idx ^= 1U;
            UiRequestAdjustPipSwitch req = { .sw = (st->pip_power_idx == 0U) ? 1U : 0U };
            (void)ui_ipc_send_pip_switch(&req);
        } else if(idx == 1U) { /* 1: 扩展 */
            st->exp_power_idx ^= 1U;
            UiRequestAdjustExtendDisplaySwitch req = { .sw = (st->exp_power_idx == 0U) ? 1U : 0U };
            (void)ui_ipc_send_extend_display_switch(&req);
        } else if(idx == 2U) { /* 2: 放大倍率（与 rg_ipc_bridge.c:108 下标 2 强耦合） */
            /* 变倍只发方向（0=缩小 1=放大），实际倍率由 VideoZoomInfo 通知异步回填 */
            UiRequestAdjustVideoZoom req = { .direction = (key == LV_KEY_DOWN) ? 1U : 0U };
            (void)ui_ipc_send_video_zoom(&req);
            return;
        } else if(idx == 3U) { /* 3: 亮度 */
            st->disp_brightness = step_wrap_0_8(st->disp_brightness, key);
            UiRequestAdjustMainDisplayBrightness req = { .brightness = (ROE_U8)((float)st->disp_brightness * 12.5f) };
            (void)ui_ipc_send_main_display_brightness(&req);
        } else if(idx == 4U) { /* 4: 对比度 */
            st->disp_contrast = step_wrap_0_8(st->disp_contrast, key);
            UiRequestAdjustMainDisplayContrast req = { .contrast = (ROE_U8)((float)st->disp_contrast * 12.5f) };
            (void)ui_ipc_send_main_display_contrast(&req);
        }
        break;

    case RG_MENU_PANTILT:
        if(idx <= 3U) { /* 0: 上 / 1: 下 / 2: 左 / 3: 右 */
            /* 行文本显示"下一步可执行动作"：运行中显示停止、停止时显示开始。
             * direction：1=垂直轴(上/下) 0=水平轴(左/右)；
             * ctrlType 与运行状态通知编码一致：垂直 1=上 2=下，水平 1=右 2=左，0=停止 */
            uint8_t * ptrs[4] = { &st->ptz_up_idx, &st->ptz_down_idx, &st->ptz_left_idx, &st->ptz_right_idx };
            uint8_t toggled = (*ptrs[idx]) ^ 1U;
            ROE_U8 p_dir = (idx < 2U) ? 1U : 0U;
            ROE_U8 active_cmd = (idx == 0U || idx == 3U) ? 1U : 2U;
            UiRequestPanTiltMoveControl req = {
                .direction = p_dir,
                .ctrlType  = (toggled == 0U) ? active_cmd : 0U,
            };
            (void)ui_ipc_send_pantilt_move_control(&req);
            return; /* 云台运行状态由 PANTILT_H/V_RUNNING 通知刷新 */
        } else if(idx == 4U) { /* 4: 水平速度 */
            /* 速度 1..8 档截断（不回绕）；协议速度码 = 档位*13-1（12..103） */
            st->ptz_h_speed += dir;
            if(st->ptz_h_speed < 1) st->ptz_h_speed = 1;
            if(st->ptz_h_speed > 8) st->ptz_h_speed = 8;
            UiRequestPanTiltSpeedControl req = {
                .direction = 0U,
                .ctrlType  = (ROE_U8)(st->ptz_h_speed * 13 - 1),
            };
            (void)ui_ipc_send_pantilt_speed_control(&req);
        } else if(idx == 5U) { /* 5: 垂直速度 */
            st->ptz_v_speed += dir;
            if(st->ptz_v_speed < 1) st->ptz_v_speed = 1;
            if(st->ptz_v_speed > 8) st->ptz_v_speed = 8;
            UiRequestPanTiltSpeedControl req = {
                .direction = 1U,
                .ctrlType  = (ROE_U8)(st->ptz_v_speed * 13 - 1),
            };
            (void)ui_ipc_send_pantilt_speed_control(&req);
        }
        break;

    default:
        break;
    }

    rg_menu_view_populate_submenu(mv, st, st->current_menu_state);
}

/* L2 行按键：NAV 态 UP/DOWN 环形移行，ENTER 末行返回 L1、其余行进入 SELECT；
 * 部分特殊行 ENTER 即触发 L3 面板/确认弹窗/日期编辑器/信息查询请求。
 * SELECT 态 UP/DOWN 交给 handle_submenu_adjust_key 调值，ENTER 退回 NAV。 */
static void submenu_row_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(st->submenu_item_state == RG_ITEM_NAV_STATE) {
        if(key == LV_KEY_UP) {
            st->submenu_index = (uint8_t)((st->submenu_index + st->submenu_count - 1U) % st->submenu_count);
            lv_group_focus_obj(mv->submenu_rows[st->submenu_index].root);
        } else if(key == LV_KEY_DOWN) {
            st->submenu_index = (uint8_t)((st->submenu_index + 1U) % st->submenu_count);
            lv_group_focus_obj(mv->submenu_rows[st->submenu_index].root);
        } else if(key == LV_KEY_ENTER) {
            if(st->submenu_index == st->submenu_count - 1U) {
                rg_menu_return_to_top(ctx, st->current_menu_state);
                return;
            }
            st->submenu_item_state = RG_ITEM_SELECT_STATE;
            bind_submenu_focus(ctx, true);

            /* 处理点击即触发 L3 面板或弹窗的特殊行（行下标与 menu_view.c 的 populate_submenu 强耦合） */
            if(st->current_menu_state == RG_MENU_INFRARED_PAR && st->submenu_index == 2U) { /* 2: 坏点清除 */
                open_badpixel_l3(ctx);
            } else if(st->current_menu_state == RG_MENU_COMPASS && st->submenu_index == 1U) { /* 1: 校正 */
                open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_ASK,
                                   ui_i18n_tr("确定进行电子罗盘校准？"), true, true, RG_HINT_OFFSET_X);
            } else if(st->current_menu_state == RG_MENU_COMPASS && st->submenu_index == 4U) { /* 4: 保存 */
                open_window_dialog(ctx, RG_HINT_COMPASS_SAVE,
                                   ui_i18n_tr("确定保存结果？"), true, true, RG_HINT_OFFSET_X);
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 1U) { /* 1: 恢复出厂设置 */
                open_window_dialog(ctx, RG_HINT_FACTORY_RESET_ASK,
                                   ui_i18n_tr("确定恢复出厂设置？"), true, true, RG_HINT_OFFSET_X);
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 2U) { /* 2: 格式化 */
                open_window_dialog(ctx, RG_HINT_FORMAT_SD_ASK,
                                   ui_i18n_tr("确定格式化SD卡？"), true, true, RG_HINT_OFFSET_X);
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 3U) { /* 3: 日期时间设置 */
                open_date_editor(ctx);
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 5U) { /* 5: WIFI信息显示 */
                (void)ui_ipc_send_get_wifi_info();
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 6U) { /* 6: 版本 */
                (void)ui_ipc_send_get_app_version();
            }
        }
    } else {
        if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
            handle_submenu_adjust_key(ctx, key);
        } else if(key == LV_KEY_ENTER) {
            st->submenu_item_state = RG_ITEM_NAV_STATE;
            bind_submenu_focus(ctx, false);
        }
    }
}

/* ---- 6. 全局关机弹窗、测距提示与自检确认事件 ---- */
/* 全局弹窗全部关闭后按"最深层优先"恢复焦点：
 * L3 坏点 > 日期编辑器 > 菜单弹窗 > L2 > L1 > 回放 > 空组（纯 OSD 态） */
static void restore_focus_after_global_dlg(rg_app_ctx_t * ctx)
{
    rg_state_t * st = &ctx->state;
    if(st->badpixel_open) {
        bind_badpixel_focus(ctx, st->badpixel_item_state == RG_ITEM_SELECT_STATE);
    } else if(st->date_editor_open) {
        bind_date_editor_focus(ctx, st->date_editor_editing);
    } else if(st->hint_mode != RG_HINT_NONE) {
        bool ok_v = !lv_obj_is_hidden(ctx->views.menu.window_ok);
        bool can_v = !lv_obj_is_hidden(ctx->views.menu.window_cancel);
        bind_window_focus(ctx, ok_v, can_v, st->hint_btn_index);
    } else if(st->current_menu_state != RG_MENU_NONE) {
        bind_submenu_focus(ctx, st->submenu_item_state == RG_ITEM_SELECT_STATE);
    } else if(st->top_menu_open) {
        bind_top_focus_group(ctx, st->top_current_slot, false);
    } else if(st->in_playback_list || st->in_video_play) {
        rg_playback_restore_focus(ctx);
    } else {
        lv_group_t * grp = ui_keypad_get_group();
        if(grp != NULL) lv_group_remove_all_objs(grp);
    }
}

/* 关闭自检屏并清理自检定时器，仅清除 SELFTEST 位，不改动其它外置弹窗 */
static void dismiss_self_test_only(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    if(ctx->views.self_test.confirm_box != NULL) {
        lv_obj_set_hidden(ctx->views.self_test.confirm_box, true);
    }
    if(ctx->views.self_test.screen != NULL &&
       lv_screen_active() == ctx->views.self_test.screen &&
       ctx->views.osd.main_screen != NULL) {
        lv_screen_load(ctx->views.osd.main_screen);
    }
    ctx->state.dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SELFTEST;
}

static void focus_range_tip_dialog(rg_menu_view_t * mv, lv_group_t * grp)
{
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);
    lv_group_add_obj(grp, mv->hint_box);
    lv_group_focus_obj(mv->hint_box);
}

static void focus_shutdown_dialog(rg_state_t * st, rg_menu_view_t * mv, lv_group_t * grp)
{
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);
    lv_group_add_obj(grp, mv->dialog_ok);
    lv_group_add_obj(grp, mv->dialog_cancel);
    lv_group_focus_obj(st->shutdown_btn_index == 0U ? mv->dialog_ok : mv->dialog_cancel);
}

/* 外置弹窗存在时按后弹先聚焦顺序恢复焦点，仅当 dialog_layer_mask 归零才退回底层菜单/OSD */
static void restore_dialog_or_underlying_focus(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    lv_group_t * grp = ui_keypad_get_group();

    if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTTING_DOWN) != 0U) {
        if(grp != NULL) lv_group_remove_all_objs(grp);
    } else if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTDOWN) != 0U &&
              (st->shutdown_over_range_tip || (st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) == 0U)) {
        focus_shutdown_dialog(st, mv, grp);
    } else if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) != 0U) {
        focus_range_tip_dialog(mv, grp);
    } else if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTDOWN) != 0U) {
        focus_shutdown_dialog(st, mv, grp);
    } else if((st->dialog_layer_mask & RG_DLG_LAYER_SELFTEST) != 0U) {
        if(grp != NULL) {
            lv_group_remove_all_objs(grp);
            if(ctx->views.self_test.confirm_box != NULL &&
               !lv_obj_is_hidden(ctx->views.self_test.confirm_box)) {
                lv_group_add_obj(grp, ctx->views.self_test.confirm_box);
                lv_group_focus_obj(ctx->views.self_test.confirm_box);
            }
        }
    } else {
        restore_focus_after_global_dlg(ctx);
    }
}

/* 关机确认弹窗按键：确定→发关机请求并换成常驻"正在关机"提示（不再可关）；
 * 取消→清 SHUTDOWN 位。仅当 dialog_layer_mask 归零才发 exit_dialog_box 并
 * 恢复底层焦点；若测距提示仍叠加则把焦点交还 hint_box。 */
static void shutdown_dlg_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint8_t btn_idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        st->shutdown_btn_index = (btn_idx == 0U) ? 1U : 0U;
        lv_group_focus_obj(st->shutdown_btn_index == 0U ? mv->dialog_ok : mv->dialog_cancel);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(btn_idx == 0U) {
        (void)ui_ipc_send_shutdown();
        lv_obj_set_hidden(mv->dialog_box, true);
        st->dialog_layer_mask = (uint8_t)((st->dialog_layer_mask & ~RG_DLG_LAYER_SHUTDOWN) |
                                          RG_DLG_LAYER_SHUTTING_DOWN);
        st->shutdown_over_range_tip = false;
        lv_label_set_text(mv->hint_label, ui_i18n_tr("正在关机，请勿进行任何操作"));
        /* 关机提示改挂屏幕中央偏上（-100），区别于测距提示的顶部位置 */
        lv_obj_align(mv->hint_box, LV_ALIGN_CENTER, 0, -100);
        lv_obj_set_hidden(mv->hint_box, false);
        restore_dialog_or_underlying_focus(ctx);
    } else {
        lv_obj_set_hidden(mv->dialog_box, true);
        st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTDOWN;
        st->shutdown_over_range_tip = false;
        if(st->dialog_layer_mask == 0U) {
            (void)ui_ipc_send_exit_dialog_box();
        }
        restore_dialog_or_underlying_focus(ctx);
    }
}

/* 轻提示条（如"请先打开测距机"）只响应 ENTER 撤销；正在关机期间拒绝按键关闭。 */
static void hint_tip_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTTING_DOWN) != 0U) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key != LV_KEY_ENTER) return;

    lv_obj_set_hidden(mv->hint_box, true);
    st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_RANGE_TIP;
    if(st->dialog_layer_mask == 0U) {
        (void)ui_ipc_send_exit_dialog_box();
    }
    restore_dialog_or_underlying_focus(ctx);
}

/* 退出自检：删自动退出定时器、切回主屏。若自检关闭后掩码归零则发 exit_dialog_box，
 * 并按剩余外置弹窗或底层菜单恢复焦点。 */
void rg_menu_exit_self_test(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bool had_selftest = ((ctx->state.dialog_layer_mask & RG_DLG_LAYER_SELFTEST) != 0U) ||
                        (ctx->views.self_test.screen != NULL &&
                         lv_screen_active() == ctx->views.self_test.screen);
    dismiss_self_test_only(ctx);
    if(had_selftest && ctx->state.dialog_layer_mask == 0U) {
        (void)ui_ipc_send_exit_dialog_box();
    }
    restore_dialog_or_underlying_focus(ctx);
}

void rg_menu_sync_dialog_focus(rg_app_ctx_t * ctx)
{
    restore_dialog_or_underlying_focus(ctx);
}

static void self_test_btn_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    if(lv_indev_get_key(lv_indev_active()) == LV_KEY_ENTER) {
        rg_menu_exit_self_test(ctx);
    }
}

/* ---- 7. IPC 通知/响应驱动的弹窗更新 ---- */
/* 罗盘校准得分通知：score>100 是"仍在采样"哨兵值（只刷进度，仅取消键可中止）；
 * score<=100 为终态——<10 判失败，>=10 成功并追加"确定保存结果？"询问行。
 * 两种终态都切到 CALIB_END，由确定/取消决定 saveFlag。 */
void rg_menu_on_calibration_score(rg_app_ctx_t * ctx, const UiNotificationCompassCalibrationScore * score)
{
    if(ctx == NULL || score == NULL) return;
    char msg[512];
    if(score->score <= 100U) {
        if(score->score < 10U) {
            snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s%u\n%s%u\n%s%u",
                     ui_i18n_tr("请先将设备水平旋转360度"),
                     ui_i18n_tr("再将设备抬头45°旋转360度"),
                     ui_i18n_tr("最后将设备低头45°旋转360度"),
                     ui_i18n_tr("校准失败 得分："), (unsigned)score->score,
                     ui_i18n_tr("总采样点数："), (unsigned)score->totalPoints,
                     ui_i18n_tr("已采样点数："), (unsigned)score->calibratedPoints);
        } else {
            snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s%u\n%s%u\n%s%u\n%s",
                     ui_i18n_tr("请先将设备水平旋转360度"),
                     ui_i18n_tr("再将设备抬头45°旋转360度"),
                     ui_i18n_tr("最后将设备低头45°旋转360度"),
                     ui_i18n_tr("校准成功 得分："), (unsigned)score->score,
                     ui_i18n_tr("总采样点数："), (unsigned)score->totalPoints,
                     ui_i18n_tr("已采样点数："), (unsigned)score->calibratedPoints,
                     ui_i18n_tr("确定保存结果？"));
        }
        open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_END, msg, true, true, RG_HINT_CALIB_OFFSET_X);
    } else {
        snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s\n%s%u\n%s%u",
                 ui_i18n_tr("请先将设备水平旋转360度"),
                 ui_i18n_tr("再将设备抬头45°旋转360度"),
                 ui_i18n_tr("最后将设备低头45°旋转360度"),
                 ui_i18n_tr("校准中"),
                 ui_i18n_tr("总采样点数："), (unsigned)score->totalPoints,
                 ui_i18n_tr("已采样点数："), (unsigned)score->calibratedPoints);
        open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_RUN, msg, false, true, RG_HINT_CALIB_OFFSET_X);
    }
}

/* WIFI 信息响应：缓存三段字符串并弹只读信息窗（仅确定键） */
void rg_menu_on_wifi_info(rg_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi)
{
    if(ctx == NULL || wifi == NULL) return;
    memcpy(ctx->state.wifi_ssid, wifi->ssid, sizeof(ctx->state.wifi_ssid));
    memcpy(ctx->state.wifi_password, wifi->password, sizeof(ctx->state.wifi_password));
    memcpy(ctx->state.wifi_url, wifi->video_url, sizeof(ctx->state.wifi_url));

    char msg[1024];
    snprintf(msg, sizeof(msg), "%s%s\n%s%s\n%s%s",
             ui_i18n_tr("热点名称："), ctx->state.wifi_ssid,
             ui_i18n_tr("密码："), ctx->state.wifi_password,
             ui_i18n_tr("视频地址："), ctx->state.wifi_url);
    open_window_dialog(ctx, RG_HINT_WIFI_INFO, msg, true, false, RG_HINT_OFFSET_X);
}

void rg_menu_on_version_info(rg_app_ctx_t * ctx, const char * version)
{
    if(ctx == NULL || version == NULL) return;
    snprintf(ctx->state.version_str, sizeof(ctx->state.version_str), "%s", version);
    open_window_dialog(ctx, RG_HINT_VERSION_INFO, ctx->state.version_str, true, false, RG_HINT_OFFSET_X);
}

void rg_menu_on_restore_factory_rsp(rg_app_ctx_t * ctx, uint8_t result)
{
    if(ctx == NULL) return;
    const char * msg = (result == 0U) ? ui_i18n_tr("恢复出厂设置完成")
                                      : ui_i18n_tr("恢复出厂设置失败");
    open_window_dialog(ctx, RG_HINT_FACTORY_RESET_END, msg, true, false, RG_HINT_OFFSET_X);
}

void rg_menu_on_format_disk_rsp(rg_app_ctx_t * ctx, uint8_t result)
{
    if(ctx == NULL) return;
    const char * msg = (result == 0U) ? ui_i18n_tr("SD卡格式化完成")
                                      : ui_i18n_tr("SD卡格式化失败");
    open_window_dialog(ctx, RG_HINT_FORMAT_SD_END, msg, true, false, RG_HINT_OFFSET_X);
}

/* 伪彩切换响应：非 0 失败则回滚到切换前档位；若伪彩菜单仍打开则重填标签
 * （调值分支提前 return 未刷新，标签由此处统一落地） */
void rg_menu_on_pseudocolor_rsp(rg_app_ctx_t * ctx, uint8_t result)
{
    if(ctx == NULL) return;
    if(result != 0U) {
        ctx->state.pseudo_idx = ctx->state.pseudo_pre_idx;
    }
    if(ctx->state.current_menu_state == RG_MENU_PSEUDOCOLOR) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_PSEUDOCOLOR);
    }
}

/* 外设能力更新：重建顶层功能域后若菜单正打开，恢复当前 L1/L2 对应图标的 *-2.png 高亮与焦点；
 * 若当前所在 L2 功能域被新能力裁剪掉，则退回 L1 槽 0 */
void rg_menu_on_device_ability(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    rg_menu_domain_t prev_dom = RG_MENU_IMAGE_MODE;
    if(st->top_menu_open) {
        if(st->current_menu_state != RG_MENU_NONE) {
            prev_dom = st->current_menu_state;
        } else if(st->top_current_slot < st->top_icon_count) {
            prev_dom = st->top_domains[st->top_current_slot];
        }
    }

    rg_state_rebuild_top_domains(st);
    rg_menu_view_rebuild_top_icons(mv, st);

    if(!st->top_menu_open) return;

    int slot = rg_menu_view_find_domain_slot(st, prev_dom);
    if(st->current_menu_state != RG_MENU_NONE) {
        if(slot >= 0) {
            st->top_current_slot = (uint8_t)slot;
            rg_menu_view_update_ring_positions(mv, st);
            rg_menu_view_set_top_icon_hot(mv, st, (uint8_t)slot, true);
        } else {
            st->badpixel_open = false;
            st->badpixel_item_state = RG_ITEM_NAV_STATE;
            st->date_editor_open = false;
            st->date_editor_editing = false;
            st->hint_mode = RG_HINT_NONE;
            lv_obj_set_hidden(mv->badpixel_box, true);
            lv_obj_set_hidden(mv->date_box, true);
            rg_menu_view_hide_window(mv);
            lv_obj_set_hidden(mv->submenu_box, true);
            st->current_menu_state = RG_MENU_NONE;
            st->submenu_item_state = RG_ITEM_NAV_STATE;

            if(st->dialog_layer_mask == 0U && !st->in_playback_list && !st->in_video_play) {
                bind_top_focus_group(ctx, 0U, false);
            } else {
                st->top_current_slot = 0U;
                rg_menu_view_update_ring_positions(mv, st);
                rg_menu_view_set_top_icon_hot(mv, st, 0U, true);
            }
        }
        return;
    }

    uint8_t target = (slot >= 0) ? (uint8_t)slot : 0U;
    if(st->dialog_layer_mask == 0U && !st->in_playback_list && !st->in_video_play) {
        bind_top_focus_group(ctx, target, false);
    } else {
        st->top_current_slot = target;
        rg_menu_view_update_ring_positions(mv, st);
        rg_menu_view_set_top_icon_hot(mv, st, target, true);
        if(target < st->top_icon_count) {
            lv_label_set_text(mv->tooltip_label,
                              ui_i18n_tr(rg_menu_domain_title_zh(st->top_domains[target])));
        }
    }
}

/* 主控弹窗通知：
 * dialogType 1=正在关机（不可按键关闭）、2=关机确认（默认焦点在取消，防误关机）、
 * 4=测距轻提示（顶部 y=100）、0 且 option=0=退出顶层弹窗、0 且 option=1=退出全部弹窗（含自检屏）。 */
void rg_menu_on_dialog_display(rg_app_ctx_t * ctx, const UiNotificationDialogBoxDisplay * dlg)
{
    if(ctx == NULL || dlg == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    if(dlg->dialogType == UI_DIALOG_TYPE_SHUTTING_DOWN) {
        lv_obj_set_hidden(mv->dialog_box, true);
        st->dialog_layer_mask = (uint8_t)((st->dialog_layer_mask & ~RG_DLG_LAYER_SHUTDOWN) |
                                          RG_DLG_LAYER_SHUTTING_DOWN);
        lv_label_set_text(mv->hint_label, ui_i18n_tr("正在关机，请勿进行任何操作"));
        lv_obj_align(mv->hint_box, LV_ALIGN_CENTER, 0, -100);
        lv_obj_set_hidden(mv->hint_box, false);
        restore_dialog_or_underlying_focus(ctx);
    } else if(dlg->dialogType == UI_DIALOG_TYPE_POWER_OFF) {
        st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTTING_DOWN;
        if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) == 0U) {
            lv_obj_set_hidden(mv->hint_box, true);
        }
        st->dialog_layer_mask |= RG_DLG_LAYER_SHUTDOWN;
        st->shutdown_over_range_tip = true;
        st->shutdown_btn_index = 1U;
        lv_label_set_text(mv->dialog_text, ui_i18n_tr("确定关机？"));
        lv_obj_set_hidden(mv->dialog_box, false);
        lv_obj_move_foreground(mv->dialog_box);
        restore_dialog_or_underlying_focus(ctx);
    } else if(dlg->dialogType == UI_DIALOG_TYPE_LRF_NOT_OPEN) {
        st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTTING_DOWN;
        st->dialog_layer_mask |= RG_DLG_LAYER_RANGE_TIP;
        st->shutdown_over_range_tip = false;
        lv_label_set_text(mv->hint_label, ui_i18n_tr("请先打开测距机"));
        lv_obj_align(mv->hint_box, LV_ALIGN_TOP_MID, 0, 100);
        lv_obj_set_hidden(mv->hint_box, false);
        lv_obj_move_foreground(mv->hint_box);
        restore_dialog_or_underlying_focus(ctx);
    } else if(dlg->dialogType == UI_DIALOG_TYPE_CLOSE && dlg->option == UI_DIALOG_CLOSE_ALL) {
        lv_obj_set_hidden(mv->dialog_box, true);
        /* hint_box 亦用于菜单内本地提示：仅当其承载主控外部提示时才隐藏 */
        if((st->dialog_layer_mask & (RG_DLG_LAYER_RANGE_TIP | RG_DLG_LAYER_SHUTTING_DOWN)) != 0U) {
            lv_obj_set_hidden(mv->hint_box, true);
        }
        if((st->dialog_layer_mask & RG_DLG_LAYER_SELFTEST) != 0U ||
           lv_screen_active() == ctx->views.self_test.screen ||
           ctx->self_test_timer != NULL) {
            dismiss_self_test_only(ctx);
        }
        st->dialog_layer_mask = 0U;
        st->shutdown_over_range_tip = false;
        (void)ui_ipc_send_exit_dialog_box();
        restore_focus_after_global_dlg(ctx);
    } else if(dlg->dialogType == UI_DIALOG_TYPE_CLOSE && dlg->option == UI_DIALOG_CLOSE_TOP) {
        bool had_layer = (st->dialog_layer_mask != 0U) ||
                         (ctx->views.self_test.screen != NULL &&
                          lv_screen_active() == ctx->views.self_test.screen) ||
                         (ctx->self_test_timer != NULL);
        if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTTING_DOWN) != 0U) {
            st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTTING_DOWN;
            if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) != 0U) {
                lv_label_set_text(mv->hint_label, ui_i18n_tr("请先打开测距机"));
                lv_obj_align(mv->hint_box, LV_ALIGN_TOP_MID, 0, 100);
                lv_obj_set_hidden(mv->hint_box, false);
            } else {
                lv_obj_set_hidden(mv->hint_box, true);
            }
        } else if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTDOWN) != 0U &&
                  (st->shutdown_over_range_tip || (st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) == 0U)) {
            lv_obj_set_hidden(mv->dialog_box, true);
            st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTDOWN;
            st->shutdown_over_range_tip = false;
        } else if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) != 0U) {
            lv_obj_set_hidden(mv->hint_box, true);
            st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_RANGE_TIP;
        } else if((st->dialog_layer_mask & RG_DLG_LAYER_SELFTEST) != 0U ||
                  lv_screen_active() == ctx->views.self_test.screen ||
                  ctx->self_test_timer != NULL) {
            dismiss_self_test_only(ctx);
        }
        if(had_layer && st->dialog_layer_mask == 0U) {
            (void)ui_ipc_send_exit_dialog_box();
        }
        restore_dialog_or_underlying_focus(ctx);
    }
}

/* 一次性挂接全部菜单事件回调（按池容量全量挂接含隐藏对象，避免重建视图后漏挂）。
 * 注意：user_data 虽传入槽位/行号/按钮号，但 L2 子菜单行、L3 坏点行、日期编辑器回调
 * （以及顶层图标 KEY 分支）均直接读取 rg_state_t 中的当前索引而非 user_data
 * （仅顶层图标 FOCUSED/DEFOCUSED 与确认/关机弹窗按钮读 user_data），
 * 因此所有手动 lv_group_focus_obj 移焦处都必须与 rg_state_t 索引保持同步。 */
void rg_menu_ctrl_bind(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_menu_view_t * mv = &ctx->views.menu;

    for(uint32_t i = 0; i < RG_MAX_TOP_ICONS; i++) {
        lv_obj_add_event_cb(mv->top_icons[i], top_icon_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    for(uint32_t i = 0; i < RG_MAX_SUBMENU_ROWS; i++) {
        lv_obj_add_event_cb(mv->submenu_rows[i].root, submenu_row_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    for(uint32_t i = 1; i < RG_BADPIXEL_ROWS; i++) {
        lv_obj_add_event_cb(mv->badpixel_rows[i].root, badpixel_row_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    lv_obj_add_event_cb(mv->window_ok, window_btn_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(mv->window_cancel, window_btn_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);

    for(uint32_t i = 0; i < 6U; i++) {
        lv_obj_add_event_cb(mv->date_spins[i].num_label, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    lv_obj_add_event_cb(mv->date_ok, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)6U);
    lv_obj_add_event_cb(mv->date_cancel, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)7U);

    lv_obj_add_event_cb(mv->dialog_ok, shutdown_dlg_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(mv->dialog_cancel, shutdown_dlg_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(mv->hint_box, hint_tip_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_add_event_cb(ctx->views.self_test.confirm_box, self_test_btn_event_cb, LV_EVENT_ALL, NULL);
}

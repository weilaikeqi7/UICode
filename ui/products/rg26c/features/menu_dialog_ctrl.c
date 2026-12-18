/*
 * menu_dialog_ctrl.c —— RG26C 全局弹窗（关机/测距提示/自检）与 IPC 驱动的菜单弹窗更新。
 * 自 menu_ctrl.c 拆出；与 menu_ctrl.c 共享的内部函数声明见 menu_ctrl_internal.h。
 */
#include "ui/products/rg26c/features/menu_ctrl.h"
#include "ui/base/keypad_indev.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/kit/ext_dialog.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/rg26c/features/playback_ctrl.h"
#include "ui/products/rg26c/views/layout_metrics.h"
#include <stdio.h>
#include <string.h>
#include "ui/products/rg26c/features/menu_ctrl_internal.h"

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

/* 外置弹窗存在时按后弹先聚焦顺序恢复焦点，仅当 dialog_layer_mask 归零才退回底层菜单/OSD。
 * 注意：popup_stack 已经管理 indev group 的切换与恢复，此函数仅处理不在栈中的特殊情况
 * （SHUTTING_DOWN 无交互、SELFTEST 独立屏幕、或栈已空需回底层菜单），
 * 以及 hint_popup (group=NULL) 成为实质栈顶时需手动聚焦 hint_box 的情况。 */
void restore_dialog_or_underlying_focus(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    lv_group_t * grp = ui_keypad_get_group();

    /* SHUTTING_DOWN：无交互，清空 keypad 组防止误触；popup_stack 中 hint_popup group=NULL 不切 indev。 */
    if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTTING_DOWN) != 0U) {
        if(grp != NULL) lv_group_remove_all_objs(grp);
    }
    /* SELFTEST：独立屏幕有自己的 confirm_box 焦点逻辑，不走 popup_stack。 */
    else if((st->dialog_layer_mask & RG_DLG_LAYER_SELFTEST) != 0U) {
        if(grp != NULL) {
            lv_group_remove_all_objs(grp);
            if(ctx->views.self_test.confirm_box != NULL &&
               !lv_obj_is_hidden(ctx->views.self_test.confirm_box)) {
                lv_group_add_obj(grp, ctx->views.self_test.confirm_box);
                lv_group_focus_obj(ctx->views.self_test.confirm_box);
            }
        }
    }
    /* RANGE_TIP 为实质栈顶（mask 仅含 RANGE_TIP，或 SHUTDOWN 被移除后 RANGE_TIP 露出）：
     * hint_popup group=NULL 不由 popup_stack 管理焦点，需手动给 hint_box 聚焦。 */
    else if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) != 0U &&
            (st->dialog_layer_mask & ~RG_DLG_LAYER_RANGE_TIP) == 0U) {
        if(grp != NULL) {
            lv_group_remove_all_objs(grp);
            lv_group_add_obj(grp, mv->hint_box);
            lv_group_focus_obj(mv->hint_box);
        }
    }
    /* SHUTDOWN 为实质栈顶（mask 含 SHUTDOWN 且无 RANGE_TIP 覆盖）：
     * dialog_popup 有 group，popup_stack pop 后已恢复 indev group 与焦点，此处无需操作。
     * 只有在 SHUTDOWN 被 remove 后 mask 归零时才走下面的 mask==0 分支。 */
    else if(st->dialog_layer_mask == 0U) {
        restore_focus_after_global_dlg(ctx);
    }
    /* 其他组合层（如 SHUTDOWN+RANGE_TIP 同时存在且 SHUTDOWN 为栈顶）由 popup_stack 自动管理。 */
}

/* 关机确认弹窗按键：确定→发关机请求并换成常驻"正在关机"提示（不再可关）；
 * 取消→清 SHUTDOWN 位。仅当 dialog_layer_mask 归零才发 exit_dialog_box 并
 * 恢复底层焦点；若测距提示仍叠加则把焦点交还 hint_box。 */
void shutdown_dlg_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    ui_popup_stack_t * stack = &ctx->views.popup_stack;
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
        (void)ui_popup_stack_remove(stack, &mv->dialog_popup);
        st->dialog_layer_mask = (uint8_t)((st->dialog_layer_mask & ~RG_DLG_LAYER_SHUTDOWN) |
                                          RG_DLG_LAYER_SHUTTING_DOWN);
        st->shutdown_over_range_tip = false;
        lv_label_set_text(mv->hint_label, ui_i18n_text("warningShuttingDown"));
        /* 关机提示改挂屏幕中央偏上（-100），区别于测距提示的顶部位置 */
        lv_obj_align(mv->hint_box, LV_ALIGN_CENTER, 0, -100);
        lv_obj_set_hidden(mv->hint_box, false);
        (void)ui_popup_stack_push(stack, &mv->hint_popup);
    } else {
        (void)ui_popup_stack_remove(stack, &mv->dialog_popup);
        st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTDOWN;
        st->shutdown_over_range_tip = false;
        if(st->dialog_layer_mask == 0U) {
            (void)ui_ipc_send_exit_dialog_box();
        }
        restore_dialog_or_underlying_focus(ctx);
    }
}

/* 轻提示条（如"请先打开测距机"）只响应 ENTER 撤销；正在关机期间拒绝按键关闭。 */
void hint_tip_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    ui_popup_stack_t * stack = &ctx->views.popup_stack;
    if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTTING_DOWN) != 0U) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key != LV_KEY_ENTER) return;

    (void)ui_popup_stack_remove(stack, &mv->hint_popup);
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

void self_test_btn_event_cb(lv_event_t * e)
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
                     ui_i18n_text("tipCalibrationOperate1"),
                     ui_i18n_text("tipCalibrationOperate2"),
                     ui_i18n_text("tipCalibrationOperate3"),
                     ui_i18n_text("tipCalibrationFail"), (unsigned)score->score,
                     ui_i18n_text("tipTotalSampledCount"), (unsigned)score->totalPoints,
                     ui_i18n_text("tipSampledCount"), (unsigned)score->calibratedPoints);
        } else {
            snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s%u\n%s%u\n%s%u\n%s",
                     ui_i18n_text("tipCalibrationOperate1"),
                     ui_i18n_text("tipCalibrationOperate2"),
                     ui_i18n_text("tipCalibrationOperate3"),
                     ui_i18n_text("tipCalibrationSuccess"), (unsigned)score->score,
                     ui_i18n_text("tipTotalSampledCount"), (unsigned)score->totalPoints,
                     ui_i18n_text("tipSampledCount"), (unsigned)score->calibratedPoints,
                     ui_i18n_text("saveCalibrationQuestion"));
        }
        open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_END, msg, true, true, RG_HINT_CALIB_OFFSET_X);
    } else {
        snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s\n%s%u\n%s%u",
                 ui_i18n_text("tipCalibrationOperate1"),
                 ui_i18n_text("tipCalibrationOperate2"),
                 ui_i18n_text("tipCalibrationOperate3"),
                 ui_i18n_text("tipCalibrating"),
                 ui_i18n_text("tipTotalSampledCount"), (unsigned)score->totalPoints,
                 ui_i18n_text("tipSampledCount"), (unsigned)score->calibratedPoints);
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
             ui_i18n_text("wifiHotspotName"), ctx->state.wifi_ssid,
             ui_i18n_text("password"), ctx->state.wifi_password,
             ui_i18n_text("videoUrl"), ctx->state.wifi_url);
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
    const char * msg = (result == 0U) ? ui_i18n_text("tipRestoreFactorySuccess")
                                      : ui_i18n_text("tipRestoreFactoryFail");
    open_window_dialog(ctx, RG_HINT_FACTORY_RESET_END, msg, true, false, RG_HINT_OFFSET_X);
}

void rg_menu_on_format_disk_rsp(rg_app_ctx_t * ctx, uint8_t result)
{
    if(ctx == NULL) return;
    const char * msg = (result == 0U) ? ui_i18n_text("tipFormatSuccess")
                                      : ui_i18n_text("tipFormatFailure");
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
                              ui_i18n_text(rg_menu_domain_title_key(st->top_domains[target])));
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
    ui_popup_stack_t * stack = &ctx->views.popup_stack;

    if(dlg->dialogType == UI_DIALOG_TYPE_SHUTTING_DOWN) {
        /* 隐藏关机确认框，显示"正在关机"提示条 */
        (void)ui_popup_stack_remove(stack, &mv->dialog_popup);
        st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTDOWN;
        st->dialog_layer_mask |= RG_DLG_LAYER_SHUTTING_DOWN;
        st->shutdown_over_range_tip = false;
        lv_label_set_text(mv->hint_label, ui_i18n_text("warningShuttingDown"));
        lv_obj_align(mv->hint_box, LV_ALIGN_CENTER, 0, -100);
        lv_obj_set_hidden(mv->hint_box, false);
        (void)ui_popup_stack_push(stack, &mv->hint_popup);
    } else if(dlg->dialogType == UI_DIALOG_TYPE_POWER_OFF) {
        /* 关闭"正在关机"提示条，显示关机确认框 */
        (void)ui_popup_stack_remove(stack, &mv->hint_popup);
        st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTTING_DOWN;
        st->dialog_layer_mask |= RG_DLG_LAYER_SHUTDOWN;
        st->shutdown_btn_index = 1U;  /* 默认焦点在取消 */
        lv_label_set_text(mv->dialog_text, ui_i18n_text("confirmShutDown"));
        lv_obj_set_hidden(mv->dialog_box, false);
        lv_obj_move_foreground(mv->dialog_box);
        mv->dialog_popup.default_focus = mv->dialog_cancel;
        (void)ui_popup_stack_push(stack, &mv->dialog_popup);
    } else if(dlg->dialogType == UI_DIALOG_TYPE_LRF_NOT_OPEN) {
        /* 关闭"正在关机"提示条，显示测距提示 */
        bool had_shutdown = (st->dialog_layer_mask & RG_DLG_LAYER_SHUTDOWN) != 0U;
        (void)ui_popup_stack_remove(stack, &mv->hint_popup);
        st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTTING_DOWN;
        if(had_shutdown) {
            /* 保留 SHUTDOWN 位（隐藏在测距提示下层），标记覆盖关系 */
            st->shutdown_over_range_tip = true;
        } else {
            st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTDOWN;
            st->shutdown_over_range_tip = false;
        }
        st->dialog_layer_mask |= RG_DLG_LAYER_RANGE_TIP;
        lv_label_set_text(mv->hint_label, ui_i18n_text("tipTurnOnRangefinder"));
        lv_obj_align(mv->hint_box, LV_ALIGN_TOP_MID, 0, 100);
        lv_obj_set_hidden(mv->hint_box, false);
        lv_obj_move_foreground(mv->hint_box);
        (void)ui_popup_stack_push(stack, &mv->hint_popup);
    } else if(dlg->dialogType == UI_DIALOG_TYPE_CLOSE && dlg->option == UI_DIALOG_CLOSE_ALL) {
        /* 关闭所有外部弹窗层（关机确认/正在关机/测距提示）+ 自检屏 */
        (void)ui_popup_stack_remove(stack, &mv->dialog_popup);
        (void)ui_popup_stack_remove(stack, &mv->hint_popup);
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
        /* 仅关闭最顶层的外部弹窗层：按层级优先级 SHUTTING_DOWN > RANGE_TIP > SHUTDOWN > SELFTEST */
        bool had_layer = (st->dialog_layer_mask != 0U) ||
                         (ctx->views.self_test.screen != NULL &&
                          lv_screen_active() == ctx->views.self_test.screen) ||
                         (ctx->self_test_timer != NULL);
        if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTTING_DOWN) != 0U) {
            /* 顶层是 SHUTTING_DOWN，移除后若有 RANGE_TIP 则恢复显示 */
            st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTTING_DOWN;
            (void)ui_popup_stack_remove(stack, &mv->hint_popup);
            if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) != 0U) {
                lv_label_set_text(mv->hint_label, ui_i18n_text("tipTurnOnRangefinder"));
                lv_obj_align(mv->hint_box, LV_ALIGN_TOP_MID, 0, 100);
                lv_obj_set_hidden(mv->hint_box, false);
                (void)ui_popup_stack_push(stack, &mv->hint_popup);
            } else {
                lv_obj_set_hidden(mv->hint_box, true);
            }
        } else if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) != 0U) {
            /* 顶层是 RANGE_TIP，移除它；下层若有 SHUTDOWN 则保持隐藏（shutdown_over_range_tip 维持） */
            lv_obj_set_hidden(mv->hint_box, true);
            st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_RANGE_TIP;
            (void)ui_popup_stack_remove(stack, &mv->hint_popup);
        } else if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTDOWN) != 0U) {
            /* 顶层是 SHUTDOWN（无 RANGE_TIP 覆盖） */
            lv_obj_set_hidden(mv->dialog_box, true);
            st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTDOWN;
            st->shutdown_over_range_tip = false;
            (void)ui_popup_stack_remove(stack, &mv->dialog_popup);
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

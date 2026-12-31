/*
 * menu_nav.c —— BS7535 方案A 单抽屉导航与 4 键状态机实现。
 */
#include "ui/products/bs7535/features/bs_features.h"
#include "ui/products/bs7535/features/capture_ctrl.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/features/menu_schema.h"
#include "ui/products/bs7535/features/playback_ctrl.h"
#include "ui/products/bs7535/features/reticle_ctrl.h"

static bs_page_model_t s_cur_model;

void bs_sync_ui(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_views_sync_all(&ctx->views, &ctx->state, ctx->dist_digits, ctx->dist_active_digit);
}

static bool s_sync_pending;

static void deferred_sync_cb(void * user_data)
{
    s_sync_pending = false;
    bs_sync_ui((bs_app_ctx_t *)user_data);
}

/* 高频通知合并刷新：同一 UI tick 内多次调用只触发一次整屏同步（下一轮 LVGL 定时器处理时执行） */
void bs_sync_ui_deferred(bs_app_ctx_t * ctx)
{
    if(ctx == NULL || s_sync_pending) return;
    if(lv_async_call(deferred_sync_cb, ctx) == LV_RESULT_OK) {
        s_sync_pending = true;
    } else {
        bs_sync_ui(ctx);
    }
}

void bs_menu_nav_refresh(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;

    if(st->page == BS_PAGE_LIVE || st->page == BS_PAGE_PLAYBACK ||
       st->page == BS_PAGE_PLAYBACK_FULL || st->page == BS_PAGE_COMPASS_CAL ||
       st->page == BS_PAGE_CAPTURE || st->page == BS_PAGE_IR_BADPIXEL) {
        bs_drawer_set_visible(&ctx->views.drawer, false);
        bs_sync_ui(ctx);
        return;
    }

    bs_menu_build_page_model(st, st->page, &s_cur_model);
    if(s_cur_model.item_count == 0U) {
        st->focus_row = 0U;
    } else if(st->focus_row >= s_cur_model.item_count) {
        st->focus_row = (uint8_t)(s_cur_model.item_count - 1U);
    }

    bs_drawer_set_visible(&ctx->views.drawer, true);
    bs_drawer_set_header(&ctx->views.drawer, s_cur_model.icon,
                         s_cur_model.title, s_cur_model.tag);

    for(uint8_t i = 0; i < s_cur_model.item_count; i++) {
        const bs_drawer_item_t * it = &s_cur_model.items[i];
        bool focused = (i == st->focus_row);
        bs_drawer_config_row(&ctx->views.drawer, i, it->kind, it->icon,
                             it->label, it->value, it->sw_checked,
                             focused, st->lock_edit, it->indented);
    }
    bs_drawer_set_visible_rows(&ctx->views.drawer, s_cur_model.item_count, st->focus_row);

    if(st->aux_card == BS_AUX_NONE || st->aux_card == BS_AUX_NUC_STATUS || st->aux_card == BS_AUX_DEVICE_INFO) {
        lv_obj_t * objs[BS_DRAWER_MAX_ROWS];
        for(uint8_t i = 0; i < s_cur_model.item_count; i++) {
            objs[i] = ctx->views.drawer.rows[i].root;
        }
        lv_obj_t * target = (s_cur_model.item_count > 0U) ? objs[st->focus_row] : NULL;
        (void)ui_focus_set_list(objs, s_cur_model.item_count, target);
    }

    bs_sync_ui(ctx);
}

void bs_menu_nav_focus_aux(bs_app_ctx_t * ctx, bs_aux_card_kind_t kind)
{
    if(ctx == NULL) return;
    ctx->state.aux_card = kind;
    if(kind == BS_AUX_COMPASS_CAL) {
        lv_obj_t * btns[2] = {
            ctx->views.aux_cards.calib_btn_cancel.root,
            ctx->views.aux_cards.calib_btn_finish.root,
        };
        (void)ui_focus_set_list(btns, 2U, btns[1]);
    } else {
        lv_obj_t * target = NULL;
        if(kind == BS_AUX_DIST_EDITOR) target = ctx->views.aux_cards.dist_card;
        if(target != NULL) {
            (void)ui_focus_set_list(&target, 1U, target);
        }
    }
    bs_sync_ui(ctx);
}

void bs_menu_nav_open_page(bs_app_ctx_t * ctx, bs_menu_page_t page)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;

    /* 进分划页与 ZK1756 一致：先发 5.1.6 查询当前枪，响应到达才打开页面。
     * 从距离/校准子页返回不重发，直接打开。 */
    if(page == BS_PAGE_RETICLE_L2 &&
       st->page != BS_PAGE_RETICLE_L2 &&
       st->page != BS_PAGE_RETICLE_DIST &&
       st->page != BS_PAGE_RETICLE_CALIB &&
       !bs_reticle_begin_open(ctx)) {
        return;
    }

    /* 下钻前记录「当前页」的焦点行，供日后 ESC 返回本页时恢复。
     * 无论是进入子页还是返回父页都会经过这里：进入子页时当前页即父页，
     * 正好记下要恢复的行；返回父页时当前页是子页，记录子页行亦无副作用。 */
    if((size_t)st->page < (sizeof(st->return_focus) / sizeof(st->return_focus[0]))) st->return_focus[st->page] = st->focus_row;

    if(page == BS_PAGE_PLAYBACK) {
        st->lock_edit = false;
        st->aux_card = BS_AUX_NONE;
        bs_drawer_set_visible(&ctx->views.drawer, false);
        bs_playback_enter(ctx);
        return;
    }

    st->lock_edit = false;
    bs_menu_page_t prev_page = st->page;
    st->page = page;
    st->focus_row = 0U;

    if(page == BS_PAGE_RETICLE_L2 &&
       prev_page != BS_PAGE_RETICLE_L2 &&
       prev_page != BS_PAGE_RETICLE_DIST &&
       prev_page != BS_PAGE_RETICLE_CALIB) {
        bs_reticle_enter_session(&st->reticle);
    }

    /* 页面配套右侧/居中辅助卡状态联动 */
    if(page == BS_PAGE_IR_NUC) {
        st->aux_card = BS_AUX_NUC_STATUS;
    } else if(page == BS_PAGE_WIRELESS) {
        st->aux_card = BS_AUX_DEVICE_INFO;
        (void)ui_ipc_send_get_app_version();
        (void)ui_ipc_send_get_wifi_info();
    } else if(page == BS_PAGE_DATETIME) {
        st->edit_dt = st->now;
        st->aux_card = BS_AUX_NONE;
    } else if(page == BS_PAGE_COMPASS_CAL) {
        bs_drawer_set_visible(&ctx->views.drawer, false);
        bs_menu_nav_focus_aux(ctx, BS_AUX_COMPASS_CAL);
        return;
    } else if(page == BS_PAGE_CAPTURE) {
        /* 05 拍照与录像：无抽屉，操作项在底栏；焦点交给底栏两项。 */
        bs_capture_focus_enter(ctx);
        return;
    } else if(page == BS_PAGE_IR_BADPIXEL) {
        /* 手动去坏点：隐藏抽屉与底栏既有状态，8 项紧凑铺满底栏。 */
        st->aux_card = BS_AUX_NONE;
        bs_badpixel_focus_enter(ctx);
        return;
    } else {
        st->aux_card = BS_AUX_NONE;
    }

    bs_menu_nav_refresh(ctx);
}

void bs_menu_nav_go_back(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;

    if(st->page == BS_PAGE_LIVE) return;

    /* ESC 返回时取消进分划页的等待，下次进入重新查询（同 ZK1756 退出重进） */
    bs_reticle_cancel_open();

    if(st->page == BS_PAGE_RETICLE_CALIB) {
        UiRequestWeaponSetShootPosition req = { 0, (ROE_U8)(st->reticle.cur_gun + 1U),
                                                (ROE_U8)(st->reticle.active_dist_tag + 1U), -1 };
        (void)ui_ipc_send_weapon_set_shoot_position(&req);
        st->lock_edit = false;
        st->page = BS_PAGE_RETICLE_DIST;
        st->reticle.dist_stage2_actions = true;
        st->focus_row = st->return_focus[BS_PAGE_RETICLE_DIST];
        bs_menu_nav_refresh(ctx);
        return;
    }

    if(st->page == BS_PAGE_RETICLE_DIST && st->reticle.dist_stage2_actions) {
        st->reticle.dist_stage2_actions = false;
        st->focus_row = st->reticle.dist_list_focus;
        bs_menu_nav_refresh(ctx);
        return;
    }

    if(st->page == BS_PAGE_RETICLE_L2 && st->reticle.dirty) {
        bs_open_modal(ctx, BS_MODAL_RETICLE_EXIT_DIRTY, "dlgRetDirty", "save", "cancel", false);
        return;
    }

    if(st->page == BS_PAGE_IR_BADPIXEL) {
        UiRequestInfraredManualRemoveBadPixel req = { 1U, 0U, 0U, 0U };
        (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
        st->manual_bp_active = false;
    }

    if(st->page == BS_PAGE_RETICLE_L2) {
        bs_reticle_clear_session(&st->reticle);
    }

    bs_menu_build_page_model(st, st->page, &s_cur_model);
    bs_menu_page_t next = s_cur_model.parent_page;
    st->lock_edit = false;
    st->aux_card = BS_AUX_NONE;

    if(next == BS_PAGE_LIVE) {
        st->page = BS_PAGE_LIVE;
        ui_focus_clear();
        bs_menu_nav_refresh(ctx);
        (void)ui_ipc_send_exit_menu();
    } else {
        bs_menu_nav_open_page(ctx, next);
        /* 恢复进入子页前父页所在的焦点行（refresh 会按行数钳制，防越界）。 */
        st->focus_row = ((size_t)next < (sizeof(st->return_focus) / sizeof(st->return_focus[0]))) ? st->return_focus[next] : 0U;
        bs_menu_nav_refresh(ctx);
    }
}

void bs_menu_nav_force_close_all(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;

    if(st->page == BS_PAGE_RETICLE_CALIB) {
        UiRequestWeaponSetShootPosition req = { 0, (ROE_U8)(st->reticle.cur_gun + 1U),
                                                (ROE_U8)(st->reticle.active_dist_tag + 1U), -1 };
        (void)ui_ipc_send_weapon_set_shoot_position(&req);
    }
    if(st->page == BS_PAGE_COMPASS_CAL) {
        UiRequestStopCompassCalibration req = { 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        st->compass_calib_step = 0U;
        st->compass_calib_auto_prompted = false;
    }
    if(st->page == BS_PAGE_IR_BADPIXEL) {
        UiRequestInfraredManualRemoveBadPixel req = { 1U, 0U, 0U, 0U };
        (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
        st->manual_bp_active = false;
    }
    bs_reticle_cancel_open();
    if(st->in_fullscreen_play) {
        (void)ui_ipc_send_stop_media_file_play();
    }
    if(st->in_playback_page) {
        bs_playback_exit(ctx, false);
    }

    /* 仅收起菜单内部弹窗；外置弹窗（开机自检、关机确认）归 DIALOG_BOX_DISP 状态机管理，
     * 防止 60s 超时先发 MAIN_MENU_OPERATE(0,1) 抢先清空弹窗栈导致自检屏残留且按钮消失。 */
    if(ui_popup_stack_contains(&ctx->views.popup_stack, &ctx->views.aux_cards.calib_save_popup)) {
        (void)ui_popup_stack_remove(&ctx->views.popup_stack, &ctx->views.aux_cards.calib_save_popup);
    }
    if(st->active_modal != BS_MODAL_NONE && !bs_modal_is_external(st->active_modal)) {
        bs_close_modal(ctx);
    }
    bs_reticle_clear_session(&st->reticle);
    st->reticle.dist_stage2_actions = false;
    st->reticle.dist_list_focus = 0U;
    st->lock_edit = false;
    st->aux_card = BS_AUX_NONE;
    st->page = BS_PAGE_LIVE;
    ctx->dist_editor_open = false;
    ui_focus_clear();
    bs_menu_nav_refresh(ctx);
}

static void on_drawer_row_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_state_t * st = &ctx->state;
    if(st->page == BS_PAGE_LIVE || s_cur_model.item_count == 0U) return;

    uint32_t key = lv_event_get_key(e);
    uint8_t idx = st->focus_row;
    if(idx >= s_cur_model.item_count) idx = 0U;
    const bs_drawer_item_t * item = &s_cur_model.items[idx];

    if(st->lock_edit) {
        if(key == LV_KEY_UP) {
            bs_menu_dispatch_step(ctx, st->page, item->cmd_id, +1);
            bs_menu_nav_refresh(ctx);
        } else if(key == LV_KEY_DOWN) {
            bs_menu_dispatch_step(ctx, st->page, item->cmd_id, -1);
            bs_menu_nav_refresh(ctx);
        } else if(key == LV_KEY_ENTER) {
            st->lock_edit = false;
            (void)bs_menu_dispatch_enter(ctx, st->page, item->cmd_id, item->kind, false);
            bs_menu_nav_refresh(ctx);
        } else if(key == LV_KEY_ESC) {
            bs_menu_dispatch_cancel_lock(ctx, st->page, item->cmd_id);
            st->lock_edit = false;
            bs_menu_nav_refresh(ctx);
        }
        return;
    }

    if(key == LV_KEY_UP) {
        st->focus_row = (uint8_t)bs_state_step_int((int)idx, -1, 0, (int)s_cur_model.item_count - 1, true);
        bs_menu_nav_refresh(ctx);
    } else if(key == LV_KEY_DOWN) {
        st->focus_row = (uint8_t)bs_state_step_int((int)idx, +1, 0, (int)s_cur_model.item_count - 1, true);
        bs_menu_nav_refresh(ctx);
    } else if(key == LV_KEY_ENTER) {
        if(item->kind == BS_ROW_INFO) {
            return;
        }
        if(item->kind == BS_ROW_VALUE) {
            st->lock_edit = true;
            (void)bs_menu_dispatch_enter(ctx, st->page, item->cmd_id, item->kind, true);
            bs_menu_nav_refresh(ctx);
        } else {
            (void)bs_menu_dispatch_enter(ctx, st->page, item->cmd_id, item->kind, false);
            bs_menu_nav_refresh(ctx);
        }
    } else if(key == LV_KEY_ESC) {
        bs_menu_nav_go_back(ctx);
    }
}

void bs_menu_nav_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    for(uint8_t i = 0; i < BS_DRAWER_MAX_ROWS; i++) {
        lv_obj_add_event_cb(ctx->views.drawer.rows[i].root, on_drawer_row_key, LV_EVENT_KEY, ctx);
    }
}

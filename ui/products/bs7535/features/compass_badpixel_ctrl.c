/*
 * compass_badpixel_ctrl.c —— A09/A21 红外 ISP、NUC、手动去坏点；A10/A17 罗盘与 24 点校准。
 * HM-TM36 自己绘制并管理去坏点光标，UI 只发送协议规定的功能/方向/去除操作。
 */
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/menu_schema.h"

#include <math.h>

static void step_declination_centideg(bs_declination_state_t * d, int delta)
{
    int32_t cdeg = (int32_t)lroundf(d->editing_deg * 100.0f) + delta;
    if(cdeg > 18000) cdeg = 18000;
    if(cdeg < -18000) cdeg = -18000;
    bs_declination_from_deg(d, (cdeg == 0) ? 0.0f : ((float)cdeg / 100.0f), false);
}

void bs_compass_open_save_modal(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_aux_cards_view_t * v = &ctx->views.aux_cards;
    ctx->state.compass_calib_step = 2U;
    lv_obj_move_foreground(v->calib_save_card);
    if(!ui_popup_stack_contains(&ctx->views.popup_stack, &v->calib_save_popup)) {
        (void)ui_popup_stack_push(&ctx->views.popup_stack, &v->calib_save_popup);
    }
    bool valid_done = (ctx->state.compass_calib_total > 0U) &&
                      (ctx->state.compass_calib_pts >= ctx->state.compass_calib_total) &&
                      (ctx->state.compass_calib_score >= 10U) &&
                      (ctx->state.compass_calib_score <= 100U);
    lv_group_focus_obj(valid_done ? v->calib_btn_save.root : v->calib_btn_discard.root);
    bs_sync_ui(ctx);
}

void bs_compass_close_save_modal(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    ui_popup_stack_t * stack = &ctx->views.popup_stack;
    ui_popup_desc_t * pop = &ctx->views.aux_cards.calib_save_popup;
    if(ui_popup_stack_top(stack) == pop) {
        (void)ui_popup_stack_pop(stack);
    } else if(ui_popup_stack_contains(stack, pop)) {
        (void)ui_popup_stack_remove(stack, pop);
    }
    ctx->state.compass_calib_step = 1U;
    bs_sync_ui(ctx);
}

static void finish_compass_calib(bs_app_ctx_t * ctx, bool save_flag)
{
    UiRequestStopCompassCalibration req = { save_flag ? 1U : 0U };
    (void)ui_ipc_send_stop_compass_calibration(&req);
    bs_compass_close_save_modal(ctx);
    ctx->state.compass_calib_step = 0U;
    ctx->state.compass_calib_auto_prompted = false;
    bs_menu_nav_open_page(ctx, BS_PAGE_COMPASS);
    if(save_flag) {
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
    }
}

static void on_calib_btn_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    if(ctx->state.page != BS_PAGE_COMPASS_CAL) return;

    lv_obj_t * tgt = lv_event_get_target_obj(e);
    bs_aux_cards_view_t * v = &ctx->views.aux_cards;
    uint32_t key = lv_event_get_key(e);

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        lv_group_focus_obj((tgt == v->calib_btn_cancel.root) ? v->calib_btn_finish.root : v->calib_btn_cancel.root);
    } else if(key == LV_KEY_ENTER) {
        if(tgt == v->calib_btn_cancel.root) {
            finish_compass_calib(ctx, false);
        } else {
            bs_compass_open_save_modal(ctx);
        }
    } else if(key == LV_KEY_ESC) {
        finish_compass_calib(ctx, false);
    }
}

static void on_calib_save_btn_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    if(ctx->state.page != BS_PAGE_COMPASS_CAL) return;

    lv_obj_t * tgt = lv_event_get_target_obj(e);
    bs_aux_cards_view_t * v = &ctx->views.aux_cards;
    uint32_t key = lv_event_get_key(e);

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        lv_group_focus_obj((tgt == v->calib_btn_discard.root) ? v->calib_btn_save.root : v->calib_btn_discard.root);
    } else if(key == LV_KEY_ENTER) {
        finish_compass_calib(ctx, tgt == v->calib_btn_save.root);
    } else if(key == LV_KEY_ESC) {
        bs_compass_close_save_modal(ctx);
    }
}

static void send_bp_function(bool enabled)
{
    UiRequestInfraredManualRemoveBadPixel req = { 1U, enabled ? 1U : 0U, 0U, 0U };
    (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
}

static void send_bp_cursor(uint8_t direction)
{
    UiRequestInfraredManualRemoveBadPixel req = { 2U, 0U, direction, 0U };
    (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
}

static void exec_ir_isp(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U && is_step) {
        st->ir_brightness = (uint8_t)bs_state_step_int((int)st->ir_brightness, delta, 0, 10, false);
        UiRequestAdjustInfraredBrightness req = { (uint8_t)(st->ir_brightness * 10U) };
        (void)ui_ipc_send_infrared_brightness(&req);
    } else if(cmd_id == 1U && is_step) {
        st->ir_contrast = (uint8_t)bs_state_step_int((int)st->ir_contrast, delta, 0, 10, false);
        UiRequestAdjustInfraredContrast req = { (uint8_t)(st->ir_contrast * 10U) };
        (void)ui_ipc_send_infrared_contrast(&req);
    } else if(cmd_id == 2U && is_step) {
        /* UI 0..10 步进 1；9341 协议值 = UI 值 * 10。 */
        st->ir_enhance = (uint8_t)bs_state_step_int((int)st->ir_enhance, delta, 0, 10, false);
        UiRequestInfraredEnhanceImage req = { (uint8_t)(st->ir_enhance * 10U) };
        (void)ui_ipc_send_infrared_enhance_image(&req);
    } else if(cmd_id == 3U && !is_step) {
        st->hot_track_on = !st->hot_track_on;
        UiRequestInfraredHotspotTrackingSwitch req = { st->hot_track_on ? 1U : 0U };
        (void)ui_ipc_send_infrared_hotspot_tracking_switch(&req);
    } else if(cmd_id == 4U && !is_step) {
        (void)ui_ipc_send_get_peripheral_infrared_module_parameters();
        bs_menu_nav_open_page(ctx, BS_PAGE_IR_BADPIXEL);
    } else if(cmd_id == 5U && !is_step) {
        (void)ui_ipc_send_get_peripheral_infrared_module_parameters();
        bs_menu_nav_open_page(ctx, BS_PAGE_IR_NUC);
    }
}

static void exec_ir_nuc(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U && is_step) {
        st->nuc_mode = bs_nuc_mode_step(st->nuc_mode, delta);
    } else if(cmd_id == 1U && !is_step) {
        UiRequestInfraredSdNuc req = { st->nuc_mode };
        st->nuc_status = 0U;
        (void)ui_ipc_send_infrared_sd_nuc(&req);
    }
}

static void exec_ir_badpixel(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U && !is_step) {
        st->manual_bp_active = !st->manual_bp_active;
        send_bp_function(st->manual_bp_active);
    } else if(cmd_id == 1U && !is_step) {
        send_bp_cursor(0U);
    } else if(cmd_id == 2U && is_step) {
        /* 按主控通知的 [bad_pixel_min, bad_pixel_max] 原值步进 1，直接下发协议阈值（与 zk1756 一致）。 */
        if(st->bad_pixel_min <= st->bad_pixel_max) {
            if(delta > 0) {
                if(st->bad_pixel_threshold < st->bad_pixel_min) {
                    st->bad_pixel_threshold = st->bad_pixel_min;
                } else if(st->bad_pixel_threshold < st->bad_pixel_max) {
                    st->bad_pixel_threshold++;
                } else {
                    st->bad_pixel_threshold = st->bad_pixel_max;
                }
            } else if(delta < 0) {
                if(st->bad_pixel_threshold > st->bad_pixel_max) {
                    st->bad_pixel_threshold = st->bad_pixel_max;
                } else if(st->bad_pixel_threshold > st->bad_pixel_min) {
                    st->bad_pixel_threshold--;
                } else {
                    st->bad_pixel_threshold = st->bad_pixel_min;
                }
            }
        }
        UiRequestInfraredSetBadPixelThreshold req = { st->bad_pixel_threshold };
        (void)ui_ipc_send_infrared_set_bad_pixel_threshold(&req);
    } else if(cmd_id == 3U && is_step) {
        send_bp_cursor(delta > 0 ? 4U : 3U); /* 右 / 左 */
    } else if(cmd_id == 4U && is_step) {
        send_bp_cursor(delta > 0 ? 1U : 2U); /* 上 / 下 */
    } else if(cmd_id == 5U && !is_step) {
        UiRequestInfraredManualRemoveBadPixel req = { 3U, 0U, 0U, 1U };
        (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
    } else if(cmd_id == 6U && !is_step) {
        UiRequestInfraredBadPixelOperate req = { 1U };
        (void)ui_ipc_send_infrared_bad_pixel_operate(&req);
    } else if(cmd_id == 7U && !is_step) {
        bs_open_modal(ctx, BS_MODAL_IR_CLEAR_BP, "dlgClearBp", "clear", "cancel", true);
    }
}

static void exec_compass(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta,
                         bool is_lock_enter, bool is_cancel)
{
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U && !is_step && !is_cancel) {
        st->compass_on = !st->compass_on;
        UiRequestAdjustCompassSwitch req = { st->compass_on ? 1U : 0U };
        (void)ui_ipc_send_compass_switch(&req);
    } else if(cmd_id == 1U) {
        if(is_lock_enter) {
            ctx->snap_f = st->declination.committed_deg;
        } else if(is_cancel) {
            bs_declination_from_deg(&st->declination, ctx->snap_f, false);
        } else if(is_step) {
            step_declination_centideg(&st->declination, delta);
        } else {
            float deg = st->declination.editing_deg;
            bs_declination_from_deg(&st->declination, deg, true);
            UiRequestSetCompassDeclination req = { deg };
            (void)ui_ipc_send_set_compass_declination(&req);
        }
    } else if(cmd_id == 2U && !is_step && !is_cancel) {
        st->compass_calib_step = 1U;
        st->compass_calib_pts = 0U;
        st->compass_calib_total = 24U;
        st->compass_calib_score = 255U;
        st->compass_calib_auto_prompted = false;
        UiRequestStartCompassCalibration req = { 0U, 24 };
        (void)ui_ipc_send_start_compass_calibration(&req);
        bs_menu_nav_open_page(ctx, BS_PAGE_COMPASS_CAL);
    } else if(cmd_id == 3U && !is_step && !is_cancel) {
        (void)ui_ipc_send_save_compass_config();
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
    }
}

void bs_ir_compass_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                        bool is_step, int delta, bool is_lock_enter, bool is_cancel)
{
    if(ctx == NULL) return;
    if(page == BS_PAGE_IR_ISP) exec_ir_isp(ctx, cmd_id, is_step, delta);
    else if(page == BS_PAGE_IR_NUC) exec_ir_nuc(ctx, cmd_id, is_step, delta);
    else if(page == BS_PAGE_IR_BADPIXEL) exec_ir_badpixel(ctx, cmd_id, is_step, delta);
    else if(page == BS_PAGE_COMPASS) exec_compass(ctx, cmd_id, is_step, delta, is_lock_enter, is_cancel);
}

static bool bp_item_is_value(uint8_t idx)
{
    return (idx == 2U || idx == 3U || idx == 4U);
}

void bs_badpixel_focus_enter(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;
    bs_hud_bar_view_t * hud = &ctx->views.hud;
    lv_obj_t * objs[BS_BP_BAR_ITEM_COUNT];
    for(uint8_t i = 0; i < BS_BP_BAR_ITEM_COUNT; i++) {
        objs[i] = hud->bp_items[i].root;
    }
    if(st->focus_row >= BS_BP_BAR_ITEM_COUNT) st->focus_row = 0U;
    bs_drawer_set_visible(&ctx->views.drawer, false);
    bs_sync_ui(ctx);
    (void)ui_focus_set_list(objs, BS_BP_BAR_ITEM_COUNT, objs[st->focus_row]);
}

static void on_bp_item_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_state_t * st = &ctx->state;
    if(st->page != BS_PAGE_IR_BADPIXEL) return;

    uint32_t key = lv_event_get_key(e);
    uint8_t idx = st->focus_row;
    if(idx >= BS_BP_BAR_ITEM_COUNT) idx = 0U;

    if(st->lock_edit) {
        if(key == LV_KEY_UP) {
            exec_ir_badpixel(ctx, idx, true, +1);
            bs_sync_ui(ctx);
        } else if(key == LV_KEY_DOWN) {
            exec_ir_badpixel(ctx, idx, true, -1);
            bs_sync_ui(ctx);
        } else if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
            st->lock_edit = false;
            bs_sync_ui(ctx);
        }
        return;
    }

    if(key == LV_KEY_UP) {
        st->focus_row = (uint8_t)bs_state_step_int((int)idx, -1, 0, (int)BS_BP_BAR_ITEM_COUNT - 1, true);
        bs_sync_ui(ctx);
        (void)ui_focus_obj(ctx->views.hud.bp_items[st->focus_row].root);
    } else if(key == LV_KEY_DOWN) {
        st->focus_row = (uint8_t)bs_state_step_int((int)idx, +1, 0, (int)BS_BP_BAR_ITEM_COUNT - 1, true);
        bs_sync_ui(ctx);
        (void)ui_focus_obj(ctx->views.hud.bp_items[st->focus_row].root);
    } else if(key == LV_KEY_ENTER) {
        if(bp_item_is_value(idx)) {
            st->lock_edit = true;
            bs_sync_ui(ctx);
        } else {
            exec_ir_badpixel(ctx, idx, false, 0);
            bs_sync_ui(ctx);
        }
    } else if(key == LV_KEY_ESC) {
        bs_menu_nav_go_back(ctx);
    }
}

void bs_compass_badpixel_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    lv_obj_add_event_cb(ctx->views.aux_cards.calib_btn_cancel.root, on_calib_btn_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(ctx->views.aux_cards.calib_btn_finish.root, on_calib_btn_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(ctx->views.aux_cards.calib_btn_discard.root, on_calib_save_btn_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(ctx->views.aux_cards.calib_btn_save.root, on_calib_save_btn_key, LV_EVENT_KEY, ctx);
    for(uint8_t i = 0; i < BS_BP_BAR_ITEM_COUNT; i++) {
        if(ctx->views.hud.bp_items[i].root != NULL) {
            lv_obj_add_event_cb(ctx->views.hud.bp_items[i].root, on_bp_item_key, LV_EVENT_KEY, ctx);
        }
    }
}

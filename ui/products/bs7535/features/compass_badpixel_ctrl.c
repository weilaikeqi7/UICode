/*
 * compass_badpixel_ctrl.c —— A09/A21 红外 ISP & NUC/坏点(含手动光标) + A10/A17 罗盘与 24 点校准。
 */
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/menu_schema.h"

static void step_declination_digit(bs_declination_state_t * d, uint8_t pos, int delta)
{
    if(pos == 0U) {
        d->sign = (d->sign == '+') ? '-' : '+';
    } else if(pos == 1U) {
        d->hundreds = bs_state_step_int(d->hundreds, delta, 0, 1, true);
    } else if(pos == 2U) {
        d->tens = bs_state_step_int(d->tens, delta, 0, 9, true);
    } else if(pos == 3U) {
        d->ones = bs_state_step_int(d->ones, delta, 0, 9, true);
    } else if(pos == 4U) {
        d->tenths = bs_state_step_int(d->tenths, delta, 0, 9, true);
    } else if(pos == 5U) {
        d->hundredths = bs_state_step_int(d->hundredths, delta, 0, 9, true);
    }
    d->editing_deg = bs_declination_to_deg(d);
}

static void on_calib_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    if(ctx->state.page != BS_PAGE_COMPASS_CAL) return;

    uint32_t key = lv_event_get_key(e);
    if(key == LV_KEY_ENTER) {
        ctx->state.compass_calib_step = 2U;
        bs_open_modal(ctx, BS_MODAL_COMPASS_CAL_SAVE, "dlgCalSave", "save", "cancel", false);
    } else if(key == LV_KEY_ESC) {
        UiRequestStopCompassCalibration req = { 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        ctx->state.compass_calib_step = 0U;
        bs_menu_nav_open_page(ctx, BS_PAGE_COMPASS);
    }
}

static void on_bp_cursor_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_state_t * st = &ctx->state;
    if(st->aux_card != BS_AUX_BADPIXEL_CURSOR) return;

    uint32_t key = lv_event_get_key(e);
    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        uint8_t dir = (key == LV_KEY_UP) ? st->manual_bp_dir : (uint8_t)((st->manual_bp_dir + 1U) % 5U);
        UiRequestInfraredManualRemoveBadPixel req = { 2U, 1U, dir, 0U };
        (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
    } else if(key == LV_KEY_ENTER) {
        st->manual_bp_dir = (uint8_t)((st->manual_bp_dir + 1U) % 5U);
        if(st->manual_bp_dir == 0U) {
            UiRequestInfraredManualRemoveBadPixel req = { 3U, 1U, 0U, 1U };
            (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
            bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
        }
    } else if(key == LV_KEY_ESC) {
        UiRequestInfraredManualRemoveBadPixel req = { 1U, 0U, 0U, 0U };
        (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
        st->manual_bp_active = false;
        st->aux_card = BS_AUX_NUC_STATUS;
        bs_menu_nav_refresh(ctx);
    }
}

static void exec_ir_isp(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U && is_step) {
        st->ir_brightness = (uint8_t)bs_state_step_int((int)st->ir_brightness, delta * 5, 0, 100, false);
        UiRequestAdjustInfraredBrightness req = { st->ir_brightness };
        (void)ui_ipc_send_infrared_brightness(&req);
    } else if(cmd_id == 1U && is_step) {
        st->ir_contrast = (uint8_t)bs_state_step_int((int)st->ir_contrast, delta * 5, 0, 100, false);
        UiRequestAdjustInfraredContrast req = { st->ir_contrast };
        (void)ui_ipc_send_infrared_contrast(&req);
    } else if(cmd_id == 2U && is_step) {
        st->ir_enhance = (uint8_t)bs_state_step_int((int)st->ir_enhance, delta, 0, 10, false);
        UiRequestInfraredEnhanceImage req = { st->ir_enhance };
        (void)ui_ipc_send_infrared_enhance_image(&req);
    } else if(cmd_id == 3U && is_step) {
        st->ir_scenario = (uint8_t)((st->ir_scenario == 0U) ? 1U : 0U);
        UiRequestInfraredScenarioMode req = { st->ir_scenario };
        (void)ui_ipc_send_infrared_scenario_mode(&req);
    } else if(cmd_id == 4U && !is_step) {
        st->hot_track_on = !st->hot_track_on;
        UiRequestInfraredHotspotTrackingSwitch req = { st->hot_track_on ? 1U : 0U };
        (void)ui_ipc_send_infrared_hotspot_tracking_switch(&req);
    } else if(cmd_id == 5U && !is_step) {
        bs_menu_nav_open_page(ctx, BS_PAGE_IR_NUC);
        (void)ui_ipc_send_get_peripheral_infrared_module_parameters();
    }
}

static void exec_ir_nuc(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U && is_step) {
        st->nuc_mode = (uint8_t)bs_state_step_int((int)st->nuc_mode, delta, 0, 3, true);
    } else if(cmd_id == 1U && !is_step) {
        UiRequestInfraredSdNuc req = { st->nuc_mode <= 3U ? st->nuc_mode : 0U };
        st->nuc_status = 0U;
        (void)ui_ipc_send_infrared_sd_nuc(&req);
    } else if(cmd_id == 2U && is_step) {
        int max_v = (int)(st->bad_pixel_max > st->bad_pixel_min ? st->bad_pixel_max : 100U);
        st->bad_pixel_threshold = (uint32_t)bs_state_step_int((int)st->bad_pixel_threshold,
                                                              delta * 5,
                                                              (int)st->bad_pixel_min, max_v, false);
        UiRequestInfraredSetBadPixelThreshold req = { st->bad_pixel_threshold };
        (void)ui_ipc_send_infrared_set_bad_pixel_threshold(&req);
    } else if(cmd_id == 3U && !is_step) {
        st->manual_bp_active = true;
        st->manual_bp_dir = 0U;
        UiRequestInfraredManualRemoveBadPixel req = { 1U, 1U, 0U, 0U };
        (void)ui_ipc_send_infrared_manual_remove_bad_pixel(&req);
        bs_menu_nav_focus_aux(ctx, BS_AUX_BADPIXEL_CURSOR);
    } else if(cmd_id == 4U && !is_step) {
        UiRequestInfraredBadPixelOperate req = { 2U };
        (void)ui_ipc_send_infrared_bad_pixel_operate(&req);
    } else if(cmd_id == 5U && !is_step) {
        UiRequestInfraredBadPixelOperate req = { 1U };
        (void)ui_ipc_send_infrared_bad_pixel_operate(&req);
    } else if(cmd_id == 6U && !is_step) {
        bs_open_modal(ctx, BS_MODAL_IR_CLEAR_BP, "dlgClearBp", "clear", "cancel", true);
    } else if(cmd_id == 7U && !is_step) {
        UiRequestInfraredHotPixelRepair req = { 2U };
        (void)ui_ipc_send_infrared_hot_pixel_repair(&req);
    } else if(cmd_id == 8U && !is_step) {
        UiRequestInfraredHotPixelRepair req = { 0U };
        (void)ui_ipc_send_infrared_hot_pixel_repair(&req);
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
    } else if(cmd_id == 1U && !is_step && !is_cancel) {
        st->tilt_on = !st->tilt_on;
    } else if(cmd_id == 2U) {
        if(is_lock_enter) {
            ctx->snap_f = st->declination.committed_deg;
            ctx->dec_active_digit = 0U;
        } else if(is_cancel) {
            bs_declination_from_deg(&st->declination, ctx->snap_f, false);
        } else if(is_step) {
            step_declination_digit(&st->declination, ctx->dec_active_digit, delta);
        } else {
            float deg = bs_declination_to_deg(&st->declination);
            bs_declination_from_deg(&st->declination, deg, true);
            UiRequestSetCompassDeclination req = { deg };
            (void)ui_ipc_send_set_compass_declination(&req);
        }
    } else if(cmd_id == 3U && !is_step && !is_cancel) {
        (void)ui_ipc_send_save_compass_config();
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
    } else if(cmd_id == 4U && !is_step && !is_cancel) {
        st->compass_calib_step = 1U;
        st->compass_calib_pts = 0U;
        st->compass_calib_total = 24U;
        st->compass_calib_score = 0U;
        UiRequestStartCompassCalibration req = { 0U, 24 };
        (void)ui_ipc_send_start_compass_calibration(&req);
        bs_menu_nav_open_page(ctx, BS_PAGE_COMPASS_CAL);
    }
}

void bs_ir_compass_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                        bool is_step, int delta, bool is_lock_enter, bool is_cancel)
{
    if(ctx == NULL) return;
    if(page == BS_PAGE_IR_ISP) exec_ir_isp(ctx, cmd_id, is_step, delta);
    else if(page == BS_PAGE_IR_NUC) exec_ir_nuc(ctx, cmd_id, is_step, delta);
    else if(page == BS_PAGE_COMPASS) exec_compass(ctx, cmd_id, is_step, delta, is_lock_enter, is_cancel);
}

void bs_compass_badpixel_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    lv_obj_add_event_cb(ctx->views.aux_cards.calib_card, on_calib_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(ctx->views.aux_cards.bp_cursor_layer, on_bp_cursor_key, LV_EVENT_KEY, ctx);
}

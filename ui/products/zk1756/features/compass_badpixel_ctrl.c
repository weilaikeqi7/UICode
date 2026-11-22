#include "ui/products/zk1756/features/menu_nav.h"
#include "ui/products/zk1756/features/zk_features.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/i18n.h"

static void unify_mc_panel_widths(lv_obj_t * panel,
                                  lv_obj_t * const * rows,
                                  uint32_t count,
                                  lv_obj_t * ref_row)
{
    if(panel == NULL || ref_row == NULL) return;
    lv_obj_update_layout(panel);
    int32_t w = lv_obj_get_width(ref_row);
    if(w <= 0) return;
    for(uint32_t i = 0; i < count; i++) {
        if(rows[i] != NULL && rows[i] != ref_row) {
            lv_obj_set_width(rows[i], w);
        }
    }
}

/* ---- 1. 顶层 Compass Calibration & Dead Pixel Repair ---- */
static void top_compass_badpixel_cb(lv_event_t * e)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    bool is_badpixel = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        zk_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src),
                               is_badpixel ? "Dead Pixel Repair" : "Compass Calibration");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        zk_menu_hide_top(ctx);
    } else if(key == LV_KEY_ENTER) {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        if(is_badpixel) zk_menu_show_bad_pixel_submenu(ctx);
        else zk_menu_show_compass_submenu(ctx);
    }
}

/* ---- 2. 罗盘校准二级菜单与 3 步状态机弹框 ---- */
static void reset_compass_calib_dialog(zk_app_ctx_t * ctx)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    ctx->state.compass_calib_step = 0U;
    zk_apply_dialog_text(d->compass_calib.text_label,
                         "Rotate 360° around the three \naxes(X, Y, Z) for three times each.");
    lv_label_set_text(d->compass_calib.ok_btn.label, ui_i18n_tr_literal("Start"));
}

static void show_compass_calib_dialog(zk_app_ctx_t * ctx)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    reset_compass_calib_dialog(ctx);
    lv_obj_set_hidden(d->compass_calib.root, false);
    lv_obj_t * objs[] = { d->compass_calib.ok_btn.root, d->compass_calib.cancel_btn.root };
    (void)ui_focus_set_list(objs, 2U, objs[0]);
    zk_menu_relayout(ctx);
}

static void hide_compass_calib_dialog(zk_app_ctx_t * ctx, bool cancel_active)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    zk_menu_view_t * m = &ctx->views.menu;

    if(cancel_active && ctx->state.compass_calib_step == 1U) {
        UiRequestStopCompassCalibration req = { .saveFlag = 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
    }
    reset_compass_calib_dialog(ctx);
    lv_obj_set_hidden(d->compass_calib.root, true);
    lv_obj_set_state(m->compass_start.root, LV_STATE_USER_1, false);
    zk_menu_show_compass_submenu(ctx);
    (void)ui_focus_obj(m->compass_start.root);
}

static void compass_calib_dialog_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC || (key == LV_KEY_ENTER && !is_ok)) {
        /* 修复历史 Bug：ESC 与 Cancel 一致终止校准并重置 step=0 */
        hide_compass_calib_dialog(ctx, true);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(ctx->state.compass_calib_step == 0U) {
        ctx->state.compass_calib_step = 1U;
        UiRequestStartCompassCalibration req = { .method = 0, .number = -1 };
        (void)ui_ipc_send_start_compass_calibration(&req);
        lv_label_set_text(d->compass_calib.ok_btn.label, ui_i18n_tr_literal("Stop"));
    } else if(ctx->state.compass_calib_step == 1U) {
        ctx->state.compass_calib_step = 2U;
        UiRequestStopCompassCalibration req = { .saveFlag = 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        zk_apply_dialog_text(d->compass_calib.text_label, "Confirm saving the result?");
        lv_label_set_text(d->compass_calib.ok_btn.label, ui_i18n_tr_literal("Ok"));
    } else {
        UiRequestStopCompassCalibration req = { .saveFlag = 1U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        hide_compass_calib_dialog(ctx, false);
    }
}

/* ---- 3. 磁偏角 6 位编辑器（草稿/提交分离） ---- */
static void show_declination_editor(zk_app_ctx_t * ctx)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    zk_declination_from_deg(&ctx->state.declination,
                            ctx->state.declination.committed_deg,
                            false);
    zk_dialogs_sync_declination_digits(d, &ctx->state.declination);
    for(int i = 0; i < 6; i++) {
        zk_num_cell_set_editing(&d->declination.digits[i], false);
    }
    lv_obj_set_hidden(d->declination.root, false);

    lv_obj_t * objs[8] = {
        d->declination.digits[0].box, d->declination.digits[1].box,
        d->declination.digits[2].box, d->declination.digits[3].box,
        d->declination.digits[4].box, d->declination.digits[5].box,
        d->declination.ok_btn.root,   d->declination.cancel_btn.root,
    };
    (void)ui_focus_set_list(objs, 8U, objs[0]);
    zk_menu_relayout(ctx);
}

static void hide_declination_editor(zk_app_ctx_t * ctx, bool rollback)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    zk_menu_view_t * m = &ctx->views.menu;

    for(int i = 0; i < 6; i++) {
        zk_num_cell_set_editing(&d->declination.digits[i], false);
    }
    if(rollback) {
        /* 还原到 committed_deg 并同步回发，确保取消后主控与 UI 完全回退 */
        zk_declination_from_deg(&ctx->state.declination,
                                ctx->state.declination.committed_deg,
                                false);
        zk_dialogs_sync_declination_digits(d, &ctx->state.declination);
        UiRequestSetCompassDeclination req = {
            .declination = ctx->state.declination.committed_deg
        };
        (void)ui_ipc_send_set_compass_declination(&req);
    }

    lv_obj_set_hidden(d->declination.root, true);
    lv_obj_set_state(m->compass_declination.root, LV_STATE_USER_1, false);
    zk_menu_show_compass_submenu(ctx);
    (void)ui_focus_obj(m->compass_declination.root);
}

static void declination_digit_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if(idx >= 6U) return;

    zk_num_cell_t * cell = &d->declination.digits[idx];
    bool editing = zk_num_cell_is_editing(cell);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_ESC) {
        zk_num_cell_set_editing(cell, false);
        hide_declination_editor(ctx, true);
        return;
    }
    if(key == LV_KEY_ENTER) {
        zk_num_cell_set_editing(cell, !editing);
        return;
    }
    if(key != LV_KEY_UP && key != LV_KEY_DOWN) return;

    if(!editing) {
        if(key == LV_KEY_UP) (void)ui_focus_next();
        else (void)ui_focus_prev();
        return;
    }

    zk_declination_state_t * dec = &ctx->state.declination;
    int delta = (key == LV_KEY_UP) ? 1 : 9;
    if(idx == 0U) {
        dec->sign = (dec->sign == '+') ? '-' : '+';
    } else if(idx == 1U) {
        dec->hundreds = (dec->hundreds + delta) % 10;
    } else if(idx == 2U) {
        dec->tens = (dec->tens + delta) % 10;
    } else if(idx == 3U) {
        dec->ones = (dec->ones + delta) % 10;
    } else if(idx == 4U) {
        dec->tenths = (dec->tenths + delta) % 10;
    } else if(idx == 5U) {
        dec->hundredths = (dec->hundredths + delta) % 10;
    }

    dec->editing_deg = zk_declination_to_deg(dec);
    zk_dialogs_sync_declination_digits(d, dec);

    UiRequestSetCompassDeclination req = { .declination = dec->editing_deg };
    (void)ui_ipc_send_set_compass_declination(&req);
}

static void declination_btn_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC || (key == LV_KEY_ENTER && !is_ok)) {
        hide_declination_editor(ctx, true);
    } else if(key == LV_KEY_ENTER && is_ok) {
        float val = zk_declination_to_deg(&ctx->state.declination);
        ctx->state.declination.editing_deg = val;
        ctx->state.declination.committed_deg = val;
        hide_declination_editor(ctx, false);

        UiRequestSetCompassDeclination req = { .declination = val };
        (void)ui_ipc_send_set_compass_declination(&req);
        (void)ui_ipc_send_save_compass_config();
    }
}

static void compass_sub_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        zk_menu_hide_compass_submenu(ctx);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(idx == 0U) {
        lv_obj_set_state(row, LV_STATE_USER_1, true);
        show_compass_calib_dialog(ctx);
    } else if(idx == 1U) {
        lv_obj_set_state(row, LV_STATE_USER_1, true);
        show_declination_editor(ctx);
    } else {
        zk_menu_hide_compass_submenu(ctx);
    }
}

/* ---- 4. 坏点修复与热像素修复面板 ---- */
static void show_bad_pixel_panel(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->bad_pixel_panel, false);
    lv_obj_t * const bad_rows[] = {
        m->bp_count.root,   m->bp_threshold.root, m->bp_clear.root,
        m->bp_restore.root, m->bp_save.root,      m->bp_return.root,
    };
    unify_mc_panel_widths(m->bad_pixel_panel, bad_rows, 6U, m->bp_threshold.root);
    zk_menu_relayout(ctx);

    lv_obj_t * focus_objs[] = {
        m->bp_threshold.root, m->bp_clear.root, m->bp_restore.root,
        m->bp_save.root,      m->bp_return.root,
    };
    (void)ui_focus_set_list(focus_objs, 5U, focus_objs[0]);
}

static void hide_bad_pixel_panel(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->bad_pixel_panel, true);
    lv_obj_set_state(m->bp_threshold.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->bad_pixel_repair_row.root, LV_STATE_USER_1, false);
    zk_menu_show_bad_pixel_submenu(ctx);
    (void)ui_focus_obj(m->bad_pixel_repair_row.root);
}

static void show_hot_pixel_panel(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->hot_pixel_panel, false);
    lv_obj_t * const hot_rows[] = {
        m->hp_correction.root, m->hp_clear.root, m->hp_restore.root,
        m->hp_save.root,       m->hp_return.root,
    };
    unify_mc_panel_widths(m->hot_pixel_panel, hot_rows, 5U, m->hp_clear.root);
    zk_menu_relayout(ctx);

    lv_obj_t * focus_objs[] = {
        m->hp_clear.root, m->hp_restore.root, m->hp_save.root, m->hp_return.root,
    };
    (void)ui_focus_set_list(focus_objs, 4U, focus_objs[0]);
}

static void hide_hot_pixel_panel(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->hot_pixel_panel, true);
    lv_obj_set_state(m->hot_pixel_repair_row.root, LV_STATE_USER_1, false);
    zk_menu_show_bad_pixel_submenu(ctx);
    (void)ui_focus_obj(m->hot_pixel_repair_row.root);
}

static void bad_pixel_sub_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        zk_menu_hide_bad_pixel_submenu(ctx);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(idx == 0U) {
        lv_obj_set_state(row, LV_STATE_USER_1, true);
        show_bad_pixel_panel(ctx);
    } else if(idx == 1U) {
        lv_obj_set_state(row, LV_STATE_USER_1, true);
        show_hot_pixel_panel(ctx);
    } else {
        zk_menu_hide_bad_pixel_submenu(ctx);
    }
}

static void bp_panel_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        hide_bad_pixel_panel(ctx);
        return;
    }

    if(!lv_obj_has_state(row, LV_STATE_USER_1)) {
        if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
        if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    } else if(idx == 0U && (key == LV_KEY_UP || key == LV_KEY_DOWN)) {
        if(key == LV_KEY_UP) {
            if(ctx->state.bad_pixel_threshold < ctx->state.bad_pixel_max) {
                ctx->state.bad_pixel_threshold++;
            }
        } else {
            if(ctx->state.bad_pixel_threshold > 0U &&
               ctx->state.bad_pixel_threshold > ctx->state.bad_pixel_min) {
                ctx->state.bad_pixel_threshold--;
            }
        }
        lv_label_set_text_fmt(m->bp_threshold.value_label, "%u",
                              (unsigned)ctx->state.bad_pixel_threshold);
        UiRequestInfraredSetBadPixelThreshold req = {
            .threshold = ctx->state.bad_pixel_threshold
        };
        (void)ui_ipc_send_infrared_set_bad_pixel_threshold(&req);
        return;
    }

    if(key != LV_KEY_ENTER) return;
    if(idx == 0U) {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
    } else if(idx >= 1U && idx <= 3U) {
        UiRequestInfraredBadPixelOperate req = { .opType = (ROE_U8)(idx - 1U) };
        (void)ui_ipc_send_infrared_bad_pixel_operate(&req);
    } else if(idx == 4U) {
        hide_bad_pixel_panel(ctx);
    }
}

static void hp_panel_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        hide_hot_pixel_panel(ctx);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(idx < 3U) {
        UiRequestInfraredHotPixelRepair req = { .opType = (ROE_U8)idx };
        (void)ui_ipc_send_infrared_hot_pixel_repair(&req);
    } else {
        hide_hot_pixel_panel(ctx);
    }
}

void zk_compass_badpixel_ctrl_bind(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    zk_dialogs_view_t * d = &ctx->views.dialogs;

    lv_obj_add_event_cb(m->row_compass_calib.root, top_compass_badpixel_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->row_dead_pixel.root, top_compass_badpixel_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);

    lv_obj_add_event_cb(m->compass_start.root, compass_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->compass_declination.root, compass_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->compass_return.root, compass_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);

    lv_obj_add_event_cb(d->compass_calib.ok_btn.root, compass_calib_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->compass_calib.cancel_btn.root, compass_calib_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);

    for(uint32_t i = 0; i < 6U; i++) {
        lv_obj_add_event_cb(d->declination.digits[i].box, declination_digit_event_cb,
                            LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    lv_obj_add_event_cb(d->declination.ok_btn.root, declination_btn_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->declination.cancel_btn.root, declination_btn_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);

    lv_obj_add_event_cb(m->bad_pixel_repair_row.root, bad_pixel_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->hot_pixel_repair_row.root, bad_pixel_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->bad_pixel_menu_return.root, bad_pixel_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);

    lv_obj_add_event_cb(m->bp_threshold.root, bp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->bp_clear.root, bp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->bp_restore.root, bp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(m->bp_save.root, bp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);
    lv_obj_add_event_cb(m->bp_return.root, bp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)4U);

    lv_obj_add_event_cb(m->hp_clear.root, hp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->hp_restore.root, hp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->hp_save.root, hp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(m->hp_return.root, hp_panel_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);
}

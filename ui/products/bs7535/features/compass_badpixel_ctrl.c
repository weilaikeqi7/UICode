/*
 * compass_badpixel_ctrl.c — 罗盘校准 / 磁偏角编辑 / 坏点与热像素修复控制器
 *
 * 业务职责：
 *   - 罗盘校准三步弹框状态机（compass_calib_step）：
 *       0=未开始（按钮 Start）→ ENTER 发 start_compass_calibration(method=0,
 *         number=-1 不指定采样点数，由主控决定)，step=1（按钮变 Stop）；
 *       1=采集中 → ENTER 发 stop(saveFlag=0) 停止但不保存，step=2
 *         （文案换成"确认保存？"，按钮变 Ok）；
 *       2=待确认 → ENTER 再发 stop(saveFlag=1) 保存并关闭。
 *     采集中 ESC/Cancel 会补发 stop(saveFlag=0) 终止主控采集（历史 Bug 修复）。
 *   - 磁偏角 6 位编辑器（符号 + 百/十/个/十分/百分位）：
 *     每次改位即发 set_compass_declination 让罗盘实时预览草稿值，
 *     但 committed_deg 只在 Ok 时更新并追加 save_compass_config 落盘；
 *     ESC/Cancel 回滚 UI 数字并回发 committed_deg，主控与 UI 同步还原。
 *   - 坏点面板：阈值行编辑态内 UP/DOWN 步进（夹在 bad_pixel_min/max 之间，
 *     上下界由 MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD 通知经桥回调
 *     on_bad_pixel_threshold 刷新），每步即发 set_bad_pixel_threshold；
 *     Clear/Restore/Save 三键映射 bad_pixel_operate opType=0/1/2。
 *   - 热像素面板：Clear/Restore/Save 映射 hot_pixel_repair opType=0/1/2，
 *     无阈值行。坏点面板由红外坏点通知回刷计数，热像素面板由红外热像素通知
 *     回刷修正值（Correction）。
 *
 * 与其他层关系：读写 bs_state、发 ui_ipc 请求；面板/弹框控件由 views 创建，
 * 显隐与行切换调 menu_nav 的 show/hide 辅助函数。
 */
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/bs_features.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/i18n.h"

/* 以参考行实际渲染宽度统一同面板各行宽度（内容长短不一会导致焦点框宽窄不齐）；
 * 必须先 update_layout 才能取到布局后的宽度 */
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
/* 两个顶层入口共用回调：user_data 0=罗盘校准子菜单，非 0=坏点修复子菜单 */
static void top_compass_badpixel_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bool is_badpixel = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        bs_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src),
                               is_badpixel ? "Dead Pixel Repair" : "Compass Calibration");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_top(ctx);
    } else if(key == LV_KEY_ENTER) {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        if(is_badpixel) bs_menu_show_bad_pixel_submenu(ctx);
        else bs_menu_show_compass_submenu(ctx);
    }
}

/* ---- 2. 罗盘校准二级菜单与 3 步状态机弹框 ---- */
/* 弹框复位到初始态：step=0、说明文案与 Start 按钮 */
static void reset_compass_calib_dialog(bs_app_ctx_t * ctx)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    ctx->state.compass_calib_step = 0U;
    bs_apply_dialog_text(d->compass_calib.text_label,
                         "Rotate 360° around the three \naxes(X, Y, Z) for three times each.");
    lv_label_set_text(d->compass_calib.ok_btn.label, ui_i18n_tr_literal("Start"));
}

static void show_compass_calib_dialog(bs_app_ctx_t * ctx)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    reset_compass_calib_dialog(ctx);
    lv_obj_set_hidden(d->compass_calib.root, false);
    lv_obj_t * objs[] = { d->compass_calib.ok_btn.root, d->compass_calib.cancel_btn.root };
    (void)ui_focus_set_list(objs, 2U, objs[0]);
    bs_menu_relayout(ctx);
}

/* 关闭校准弹框回到罗盘子菜单；cancel_active=true（ESC/Cancel 路径）且仍在
 * 采集中（step==1）时补发 stop(saveFlag=0)，避免主控继续后台采集 */
static void hide_compass_calib_dialog(bs_app_ctx_t * ctx, bool cancel_active)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    bs_menu_view_t * m = &ctx->views.menu;

    if(cancel_active && ctx->state.compass_calib_step == 1U) {
        UiRequestStopCompassCalibration req = { .saveFlag = 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
    }
    reset_compass_calib_dialog(ctx);
    lv_obj_set_hidden(d->compass_calib.root, true);
    lv_obj_set_state(m->compass_start.root, LV_STATE_USER_1, false);
    bs_menu_show_compass_submenu(ctx);
    (void)ui_focus_obj(m->compass_start.root);
}

/* Ok/Cancel 共用回调（user_data 非 0=Ok）。Ok 按 step 推进三步状态机：
 * 0→1 启动采集、1→2 停止待确认、2→保存关闭（详见文件头） */
static void compass_calib_dialog_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_dialogs_view_t * d = &ctx->views.dialogs;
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
        bs_apply_dialog_text(d->compass_calib.text_label, "Confirm saving the result?");
        lv_label_set_text(d->compass_calib.ok_btn.label, ui_i18n_tr_literal("Ok"));
    } else {
        UiRequestStopCompassCalibration req = { .saveFlag = 1U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        hide_compass_calib_dialog(ctx, false);
    }
}

/* ---- 3. 磁偏角 6 位编辑器（草稿/提交分离） ---- */
/* 打开编辑器：用已提交值 committed_deg 重建各位数字（丢弃上次未提交草稿），
 * 焦点序=6 个数字位 + Ok + Cancel */
static void show_declination_editor(bs_app_ctx_t * ctx)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    bs_declination_from_deg(&ctx->state.declination,
                            ctx->state.declination.committed_deg,
                            false);
    bs_dialogs_sync_declination_digits(d, &ctx->state.declination);
    for(int i = 0; i < 6; i++) {
        bs_num_cell_set_editing(&d->declination.digits[i], false);
    }
    lv_obj_set_hidden(d->declination.root, false);

    lv_obj_t * objs[8] = {
        d->declination.digits[0].box, d->declination.digits[1].box,
        d->declination.digits[2].box, d->declination.digits[3].box,
        d->declination.digits[4].box, d->declination.digits[5].box,
        d->declination.ok_btn.root,   d->declination.cancel_btn.root,
    };
    (void)ui_focus_set_list(objs, 8U, objs[0]);
    bs_menu_relayout(ctx);
}

/* 关闭编辑器回罗盘子菜单；rollback=true 时回滚草稿并回发 committed_deg */
static void hide_declination_editor(bs_app_ctx_t * ctx, bool rollback)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    bs_menu_view_t * m = &ctx->views.menu;

    for(int i = 0; i < 6; i++) {
        bs_num_cell_set_editing(&d->declination.digits[i], false);
    }
    if(rollback) {
        /* 还原到 committed_deg 并同步回发，确保取消后主控与 UI 完全回退 */
        bs_declination_from_deg(&ctx->state.declination,
                                ctx->state.declination.committed_deg,
                                false);
        bs_dialogs_sync_declination_digits(d, &ctx->state.declination);
        UiRequestSetCompassDeclination req = {
            .declination = ctx->state.declination.committed_deg
        };
        (void)ui_ipc_send_set_compass_declination(&req);
    }

    lv_obj_set_hidden(d->declination.root, true);
    lv_obj_set_state(m->compass_declination.root, LV_STATE_USER_1, false);
    bs_menu_show_compass_submenu(ctx);
    (void)ui_focus_obj(m->compass_declination.root);
}

/* 单个数字位回调（user_data=位下标 0..5：0 符号，1..5 百/十/个/十分/百分位）。
 * ENTER 切换该位编辑态；编辑态内 UP/DOWN 环形 +1/-1（DOWN 用 +9 实现借位减一），
 * 改完立即回发 set_compass_declination 让主控实时预览草稿值（不落盘） */
static void declination_digit_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if(idx >= 6U) return;

    bs_num_cell_t * cell = &d->declination.digits[idx];
    bool editing = bs_num_cell_is_editing(cell);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_ESC) {
        bs_num_cell_set_editing(cell, false);
        hide_declination_editor(ctx, true);
        return;
    }
    if(key == LV_KEY_ENTER) {
        bs_num_cell_set_editing(cell, !editing);
        return;
    }
    if(key != LV_KEY_UP && key != LV_KEY_DOWN) return;

    if(!editing) {
        if(key == LV_KEY_UP) (void)ui_focus_next();
        else (void)ui_focus_prev();
        return;
    }

    bs_declination_state_t * dec = &ctx->state.declination;
    int delta = (key == LV_KEY_UP) ? 1 : 9; /* +9 mod 10 等价 -1，实现环形递减 */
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

    dec->editing_deg = bs_declination_to_deg(dec);
    bs_dialogs_sync_declination_digits(d, dec);

    UiRequestSetCompassDeclination req = { .declination = dec->editing_deg };
    (void)ui_ipc_send_set_compass_declination(&req);
}

/* 编辑器 Ok/Cancel 共用回调（user_data 非 0=Ok）。
 * Ok：草稿提升为 committed_deg，再发 set + save_compass_config 持久化；
 * ESC/Cancel：整体回滚（含回发已提交值给主控） */
static void declination_btn_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC || (key == LV_KEY_ENTER && !is_ok)) {
        hide_declination_editor(ctx, true);
    } else if(key == LV_KEY_ENTER && is_ok) {
        float val = bs_declination_to_deg(&ctx->state.declination);
        ctx->state.declination.editing_deg = val;
        ctx->state.declination.committed_deg = val;
        hide_declination_editor(ctx, false);

        UiRequestSetCompassDeclination req = { .declination = val };
        (void)ui_ipc_send_set_compass_declination(&req);
        (void)ui_ipc_send_save_compass_config();
    }
}

/* 罗盘子菜单行回调（user_data=行下标）：0=Start Calibration 弹框，
 * 1=Declination 编辑器，2=Return 回顶层 */
static void compass_sub_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_compass_submenu(ctx);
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
        bs_menu_hide_compass_submenu(ctx);
    }
}

/* ---- 4. 坏点修复与热像素修复面板 ---- */
/* 打开坏点面板：bp_count（计数显示行）不参与焦点环，仅作展示 */
static void show_bad_pixel_panel(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->bad_pixel_panel, false);
    lv_obj_t * const bad_rows[] = {
        m->bp_count.root,   m->bp_threshold.root, m->bp_clear.root,
        m->bp_restore.root, m->bp_save.root,      m->bp_return.root,
    };
    unify_mc_panel_widths(m->bad_pixel_panel, bad_rows, 6U, m->bp_threshold.root);
    bs_menu_relayout(ctx);

    lv_obj_t * focus_objs[] = {
        m->bp_threshold.root, m->bp_clear.root, m->bp_restore.root,
        m->bp_save.root,      m->bp_return.root,
    };
    (void)ui_focus_set_list(focus_objs, 5U, focus_objs[0]);
}

static void hide_bad_pixel_panel(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->bad_pixel_panel, true);
    lv_obj_set_state(m->bp_threshold.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->bad_pixel_repair_row.root, LV_STATE_USER_1, false);
    bs_menu_show_bad_pixel_submenu(ctx);
    (void)ui_focus_obj(m->bad_pixel_repair_row.root);
}

static void show_hot_pixel_panel(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->hot_pixel_panel, false);
    lv_obj_t * const hot_rows[] = {
        m->hp_correction.root, m->hp_clear.root, m->hp_restore.root,
        m->hp_save.root,       m->hp_return.root,
    };
    unify_mc_panel_widths(m->hot_pixel_panel, hot_rows, 5U, m->hp_clear.root);
    bs_menu_relayout(ctx);

    lv_obj_t * focus_objs[] = {
        m->hp_clear.root, m->hp_restore.root, m->hp_save.root, m->hp_return.root,
    };
    (void)ui_focus_set_list(focus_objs, 4U, focus_objs[0]);
}

static void hide_hot_pixel_panel(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->hot_pixel_panel, true);
    lv_obj_set_state(m->hot_pixel_repair_row.root, LV_STATE_USER_1, false);
    bs_menu_show_bad_pixel_submenu(ctx);
    (void)ui_focus_obj(m->hot_pixel_repair_row.root);
}

/* 坏点二级子菜单行回调（user_data=行下标）：0=坏点面板，1=热像素面板，
 * 2=Return 回顶层 */
static void bad_pixel_sub_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_bad_pixel_submenu(ctx);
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
        bs_menu_hide_bad_pixel_submenu(ctx);
    }
}

/* 坏点面板行回调（user_data=行下标：0 阈值、1 Clear、2 Restore、3 Save、4 Return）。
 * 阈值行编辑态内 UP/DOWN 步进并即时下发；注意下限条件是 >0 且 >min 双重夹紧，
 * 上限用通知回刷的 bad_pixel_max。Clear/Restore/Save → opType=idx-1(0/1/2) */
static void bp_panel_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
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

/* 热像素面板行回调（user_data=行下标：0 Clear、1 Restore、2 Save、3 Return）。
 * 前三行直接发 hot_pixel_repair opType=0/1/2，无编辑态行 */
static void hp_panel_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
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

/* 绑定本模块全部控件回调；user_data 统一编码"行下标/位下标/是否 Ok" */
void bs_compass_badpixel_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bs_dialogs_view_t * d = &ctx->views.dialogs;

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

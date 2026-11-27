/*
 * settings_ctrl.c —— A20/A22/A23/A24 系统设置、日期时间、无线、媒体配置与统一弹窗。
 * 普通编辑使用 saveFlag=0 实时预览；只有明确“保存”行使用 saveFlag=1。
 */
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/i18n.h"
#include "ui/kit/media_browser/media_paging.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/menu_schema.h"
#include "ui/products/bs7535/features/playback_ctrl.h"
#include "ui/products/bs7535/features/reticle_ctrl.h"

#include <stdio.h>
#include <string.h>

static void send_common_timers(const bs_state_t * st, bool save_flag)
{
    UiRequestSetUserCommonConfig req;
    req.saveFlag = save_flag ? 1U : 0U;
    req.showDateTime = -1;
    req.standbyTimeout = st->standby_sec;
    req.shutdownTimeout = st->shutdown_sec;
    req.distanceUnit = -1;
    req.batteryLevel = -1;
    (void)ui_ipc_send_set_user_common_config(&req);
}

static void send_common_unit(const bs_state_t * st, bool save_flag)
{
    UiRequestSetUserCommonConfig req;
    req.saveFlag = save_flag ? 1U : 0U;
    req.showDateTime = -1;
    req.standbyTimeout = -1;
    req.shutdownTimeout = -1;
    req.distanceUnit = (ROE_S8)st->distance_unit;
    req.batteryLevel = (ROE_S8)st->battery_display_mode;
    (void)ui_ipc_send_set_user_common_config(&req);
}

static void send_common_all(const bs_state_t * st)
{
    UiRequestSetUserCommonConfig req;
    req.saveFlag = 1U;
    req.showDateTime = st->osd_datetime_on ? 1 : 0;
    req.standbyTimeout = st->standby_sec;
    req.shutdownTimeout = st->shutdown_sec;
    req.distanceUnit = (ROE_S8)st->distance_unit;
    req.batteryLevel = (ROE_S8)st->battery_display_mode;
    (void)ui_ipc_send_set_user_common_config(&req);
}

static void send_media_cfg(const bs_state_t * st, bool save_flag)
{
    UiRequestSetUserMediaConfig req;
    req.saveFlag = save_flag ? 1U : 0U;
    req.burstCount = (ROE_S8)st->burst_count;
    req.maxRecordDuration = st->max_record_sec;
    req.recoilPreRecordSwitch = st->rav_on ? 1 : 0;
    req.recoilPreRecordDuration = st->rav_duration_sec;
    req.micSwitch = st->mic_on ? 1 : 0;
    (void)ui_ipc_send_set_user_media_config(&req);
}

void bs_open_modal(bs_app_ctx_t * ctx, bs_modal_kind_t kind, const char * msg_key,
                   const char * confirm_key, const char * cancel_key, bool danger)
{
    if(ctx == NULL) return;
    ctx->state.active_modal = kind;
    bs_dialogs_show_modal(&ctx->views.dialogs, &ctx->views.popup_stack,
                          ui_i18n_text(msg_key),
                          ui_i18n_text(confirm_key),
                          ui_i18n_text(cancel_key),
                          danger);
}

void bs_close_modal(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    ctx->state.active_modal = BS_MODAL_NONE;
    bs_dialogs_close_modal(&ctx->views.dialogs, &ctx->views.popup_stack);
    if(ui_popup_stack_depth(&ctx->views.popup_stack) == 0U) {
        (void)ui_ipc_send_exit_dialog_box();
    }
}

static void execute_modal_confirm(bs_app_ctx_t * ctx)
{
    bs_modal_kind_t kind = ctx->state.active_modal;
    bs_close_modal(ctx);

    switch(kind) {
        case BS_MODAL_POWER_OFF:
            (void)ui_ipc_send_shutdown();
            break;
        case BS_MODAL_FORMAT_SD:
            (void)ui_ipc_send_format_disk();
            break;
        case BS_MODAL_FACTORY_RESET:
            (void)ui_ipc_send_restore_factory();
            break;
        case BS_MODAL_RETICLE_RESET_WEAPON: {
            UiRequestWeaponMarkConfigOperate req = { 0U, (ROE_U8)(ctx->state.reticle.cur_gun + 1U), 2U };
            ctx->state.reticle.pending_mark_op = 2U;
            (void)ui_ipc_send_weapon_mark_config_operate(&req);
            break;
        }
        case BS_MODAL_RETICLE_EXIT_DIRTY:
            ctx->state.reticle.save_pending = 1U;
            (void)ui_ipc_send_weapon_save_config();
            break;
        case BS_MODAL_RETICLE_ZERO_ACTION: {
            UiRequestWeaponSetShootZero req = {
                0U, (ROE_U8)(ctx->state.reticle.cur_gun + 1U),
                (ROE_U8)(ctx->state.reticle.active_dist_tag + 1U), 1U
            };
            (void)ui_ipc_send_weapon_set_shoot_zero(&req);
            break;
        }
        case BS_MODAL_RETICLE_DEL_DIST: {
            UiRequestWeaponOperateShootDistance req = {
                0U, (ROE_U8)(ctx->state.reticle.cur_gun + 1U),
                (ROE_U8)(ctx->state.reticle.active_dist_tag + 1U), 0U, 2U, 0U
            };
            ctx->state.reticle.pending_dist_op = 2U;
            (void)ui_ipc_send_weapon_operate_shoot_distance(&req);
            break;
        }
        case BS_MODAL_DIST_EDITOR_DISCARD:
            ctx->dist_editor_open = false;
            ctx->state.aux_card = BS_AUX_NONE;
            bs_menu_nav_refresh(ctx);
            break;
        case BS_MODAL_IR_CLEAR_BP: {
            UiRequestInfraredBadPixelOperate req = { 0U };
            (void)ui_ipc_send_infrared_bad_pixel_operate(&req);
            break;
        }
        case BS_MODAL_COMPASS_CAL_SAVE: {
            UiRequestStopCompassCalibration req = { 1U };
            (void)ui_ipc_send_stop_compass_calibration(&req);
            ctx->state.compass_calib_step = 0U;
            bs_menu_nav_open_page(ctx, BS_PAGE_COMPASS);
            break;
        }
        case BS_MODAL_PB_DELETE:
            bs_playback_confirm_delete(ctx);
            break;
        default:
            break;
    }
}

static void on_modal_btn_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;

    lv_obj_t * tgt = lv_event_get_target_obj(e);
    uint32_t key = lv_event_get_key(e);

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        lv_group_t * grp = ctx->views.dialogs.modal_popup.group;
        if(grp != NULL) lv_group_focus_next(grp);
    } else if(key == LV_KEY_ENTER) {
        if(tgt == ctx->views.dialogs.btn_confirm.root) {
            execute_modal_confirm(ctx);
        } else {
            if(ctx->state.active_modal == BS_MODAL_RETICLE_EXIT_DIRTY) {
                ctx->state.reticle.dirty = false;
                bs_close_modal(ctx);
                bs_menu_nav_go_back(ctx);
                return;
            }
            if(ctx->state.active_modal == BS_MODAL_COMPASS_CAL_SAVE) {
                UiRequestStopCompassCalibration req = { 0U };
                (void)ui_ipc_send_stop_compass_calibration(&req);
                ctx->state.compass_calib_step = 0U;
                bs_close_modal(ctx);
                bs_menu_nav_open_page(ctx, BS_PAGE_COMPASS);
                return;
            }
            if(ctx->state.active_modal == BS_MODAL_RETICLE_ZERO_ACTION) {
                ctx->state.reticle.save_pending = 0U;
            }
            bs_close_modal(ctx);
        }
    } else if(key == LV_KEY_ESC) {
        bs_close_modal(ctx);
    }
}

static void on_self_test_confirm_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    uint32_t key = lv_event_get_key(e);
    if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
        ctx->state.self_test_active = false;
        lv_screen_load(ctx->state.osd_all_on ? ctx->views.main_screen : ctx->views.hud.osd_off_screen);
        (void)ui_popup_stack_pop(&ctx->views.popup_stack);
        bs_sync_ui(ctx);
    }
}

static void exec_system(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    if(cmd_id == 0U && is_step) {
        int cnt = ui_i18n_pack_count();
        if(cnt > 0) {
            int cur = ui_i18n_current_index();
            int next = bs_state_step_int(cur, delta, 0, cnt - 1, true);
            if(ui_i18n_load_index(next) == 0) {
                ui_i18n_notify_listeners();
                UiRequestSaveLanguageConfig req = { (ROE_U8)ui_i18n_current_lang_id() };
                (void)ui_ipc_send_save_language_config(&req);
            }
        }
    } else if(cmd_id == 1U && !is_step) {
        bs_menu_nav_open_page(ctx, BS_PAGE_DATETIME);
    } else if(cmd_id == 2U && !is_step) {
        bs_menu_nav_open_page(ctx, BS_PAGE_WIRELESS);
    } else if(cmd_id == 3U && !is_step) {
        bs_menu_nav_open_page(ctx, BS_PAGE_MEDIA_CFG);
    } else if(cmd_id == 4U && !is_step) {
        bs_open_modal(ctx, BS_MODAL_FORMAT_SD, "dlgFormat", "confirm", "cancel", true);
    } else if(cmd_id == 5U && !is_step) {
        bs_open_modal(ctx, BS_MODAL_FACTORY_RESET, "dlgFactory", "confirm", "cancel", true);
    } else if(cmd_id == 6U && !is_step) {
        (void)ui_ipc_send_get_app_version();
        (void)ui_ipc_send_get_wifi_info();
        bs_menu_nav_open_page(ctx, BS_PAGE_SYSTEM_INFO);
    }
}

static int common_value(const bs_state_t * st, uint16_t cmd_id)
{
    if(cmd_id == 6U) return st->standby_sec;
    if(cmd_id == 7U) return st->shutdown_sec;
    if(cmd_id == 8U) return st->distance_unit;
    if(cmd_id == 9U) return st->battery_display_mode;
    return 0;
}

static void restore_common_value(bs_state_t * st, uint16_t cmd_id, int value)
{
    if(cmd_id == 6U) st->standby_sec = (int16_t)value;
    else if(cmd_id == 7U) st->shutdown_sec = (int16_t)value;
    else if(cmd_id == 8U) st->distance_unit = (uint8_t)value;
    else if(cmd_id == 9U) st->battery_display_mode = (uint8_t)value;
}

static void exec_datetime(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta,
                          bool is_lock_enter, bool is_cancel)
{
    bs_state_t * st = &ctx->state;
    static const int16_t k_standby[6] = { 0, 60, 300, 600, 1200, 3600 };
    static const int16_t k_shutdown[4] = { 0, 900, 1800, 3600 };

    if(cmd_id >= 6U && cmd_id <= 9U) {
        if(is_lock_enter) {
            ctx->snap_i = common_value(st, cmd_id);
            return;
        }
        if(is_cancel) {
            restore_common_value(st, cmd_id, ctx->snap_i);
            if(cmd_id <= 7U) send_common_timers(st, false);
            else send_common_unit(st, false);
            return;
        }
    }

    if(is_cancel) {
        st->edit_dt = st->now;
        return;
    }
    if(is_step) {
        if(cmd_id == 0U) {
            st->edit_dt.year = (int16_t)bs_state_step_int(st->edit_dt.year, delta, 2024, 2099, false);
        } else if(cmd_id == 1U) {
            st->edit_dt.month = (int8_t)bs_state_step_int(st->edit_dt.month, delta, 1, 12, true);
        } else if(cmd_id == 2U) {
            int max_d = ui_media_days_in_month(st->edit_dt.year, st->edit_dt.month);
            st->edit_dt.day = (int8_t)bs_state_step_int(st->edit_dt.day, delta, 1, max_d, true);
        } else if(cmd_id == 3U) {
            st->edit_dt.hour = (int8_t)bs_state_step_int(st->edit_dt.hour, delta, 0, 23, true);
        } else if(cmd_id == 4U) {
            st->edit_dt.minute = (int8_t)bs_state_step_int(st->edit_dt.minute, delta, 0, 59, true);
        } else if(cmd_id == 5U) {
            st->edit_dt.second = (int8_t)bs_state_step_int(st->edit_dt.second, delta, 0, 59, true);
        } else if(cmd_id == 6U) {
            int cur = 0;
            for(int i = 0; i < 6; i++) if(k_standby[i] == st->standby_sec) { cur = i; break; }
            st->standby_sec = k_standby[bs_state_step_int(cur, delta, 0, 5, true)];
            send_common_timers(st, false);
        } else if(cmd_id == 7U) {
            int cur = 0;
            for(int i = 0; i < 4; i++) if(k_shutdown[i] == st->shutdown_sec) { cur = i; break; }
            st->shutdown_sec = k_shutdown[bs_state_step_int(cur, delta, 0, 3, true)];
            send_common_timers(st, false);
        } else if(cmd_id == 8U) {
            st->distance_unit = (uint8_t)((st->distance_unit == 0U) ? 1U : 0U);
            send_common_unit(st, false);
        } else if(cmd_id == 9U) {
            st->battery_display_mode = (uint8_t)((st->battery_display_mode == 0U) ? 1U : 0U);
            send_common_unit(st, false);
        }
        int8_t md = ui_media_days_in_month(st->edit_dt.year, st->edit_dt.month);
        if(st->edit_dt.day > md) st->edit_dt.day = md;
    } else if(cmd_id == 10U) {
        st->now = st->edit_dt;
        UiRequestSetSystemTime req = {
            st->edit_dt.year, st->edit_dt.month, st->edit_dt.day,
            st->edit_dt.hour, st->edit_dt.minute, st->edit_dt.second
        };
        (void)ui_ipc_send_set_system_time(&req);
        send_common_all(st);
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
    }
}

static void exec_wireless(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step)
{
    if(is_step) return;
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U) {
        st->wifi_on = !st->wifi_on;
        UiRequestAdjustWifiSwitch req = { st->wifi_on ? 1U : 0U };
        (void)ui_ipc_send_wifi_switch(&req);
    } else if(cmd_id == 1U) {
        st->bt_on = !st->bt_on;
        UiRequestAdjustBluetoothSwitch req = { st->bt_on ? 1U : 0U };
        (void)ui_ipc_send_bluetooth_switch(&req);
    } else if(cmd_id == 2U) {
        st->sle_on = !st->sle_on;
        UiRequestAdjustStarFlashSwitch req = { st->sle_on ? 1U : 0U };
        (void)ui_ipc_send_star_flash_switch(&req);
    } else if(cmd_id == 3U) {
        (void)ui_ipc_send_get_app_version();
        (void)ui_ipc_send_get_wifi_info();
        bs_menu_nav_open_page(ctx, BS_PAGE_SYSTEM_INFO);
    }
}

static void exec_media_cfg(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta,
                           bool is_lock_enter, bool is_cancel)
{
    bs_state_t * st = &ctx->state;
    static const uint8_t k_burst[3] = { 0U, 3U, 5U };
    static const int16_t k_maxrec[4] = { 0, 300, 600, 1800 };
    static const int16_t k_rav[3] = { 10, 15, 30 };

    if(cmd_id <= 4U) {
        if(is_lock_enter) {
            ctx->snap_i = cmd_id == 0U ? st->burst_count :
                          cmd_id == 1U ? st->max_record_sec :
                          cmd_id == 2U ? st->rav_on :
                          cmd_id == 3U ? st->rav_duration_sec : st->mic_on;
            return;
        }
        if(is_cancel) {
            if(cmd_id == 0U) st->burst_count = (uint8_t)ctx->snap_i;
            else if(cmd_id == 1U) st->max_record_sec = (int16_t)ctx->snap_i;
            else if(cmd_id == 2U) st->rav_on = (ctx->snap_i != 0U);
            else if(cmd_id == 3U) st->rav_duration_sec = (int16_t)ctx->snap_i;
            else st->mic_on = (ctx->snap_i != 0U);
            send_media_cfg(st, false);
            return;
        }
    }

    if(cmd_id == 0U && is_step) {
        int cur = 0;
        for(int i = 0; i < 3; i++) if(k_burst[i] == st->burst_count) { cur = i; break; }
        st->burst_count = k_burst[bs_state_step_int(cur, delta, 0, 2, true)];
        send_media_cfg(st, false);
    } else if(cmd_id == 1U && is_step) {
        int cur = 0;
        for(int i = 0; i < 4; i++) if(k_maxrec[i] == st->max_record_sec) { cur = i; break; }
        st->max_record_sec = k_maxrec[bs_state_step_int(cur, delta, 0, 3, true)];
        send_media_cfg(st, false);
    } else if(cmd_id == 2U && !is_step) {
        st->rav_on = !st->rav_on;
        send_media_cfg(st, false);
    } else if(cmd_id == 3U && is_step) {
        int cur = 0;
        for(int i = 0; i < 3; i++) if(k_rav[i] == st->rav_duration_sec) { cur = i; break; }
        st->rav_duration_sec = k_rav[bs_state_step_int(cur, delta, 0, 2, true)];
        send_media_cfg(st, false);
    } else if(cmd_id == 4U && !is_step) {
        st->mic_on = !st->mic_on;
        send_media_cfg(st, false);
    } else if(cmd_id == 5U && !is_step) {
        send_media_cfg(st, true);
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
    }
}

void bs_settings_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                      bool is_step, int delta, bool is_lock_enter, bool is_cancel)
{
    if(ctx == NULL) return;
    if(page == BS_PAGE_SYSTEM) exec_system(ctx, cmd_id, is_step, delta);
    else if(page == BS_PAGE_DATETIME) exec_datetime(ctx, cmd_id, is_step, delta, is_lock_enter, is_cancel);
    else if(page == BS_PAGE_WIRELESS) exec_wireless(ctx, cmd_id, is_step);
    else if(page == BS_PAGE_MEDIA_CFG) exec_media_cfg(ctx, cmd_id, is_step, delta, is_lock_enter, is_cancel);
    else if(page == BS_PAGE_SYSTEM_INFO) {
        /* 只读页：版本与开机自检结果均由控制器推送或本地产品信息提供。 */
    }
}

void bs_settings_apply_user_common(bs_app_ctx_t * ctx, const UiResponseGetUserCommonConfig * cfg)
{
    if(ctx == NULL || cfg == NULL) return;
    bs_state_t * st = &ctx->state;
    st->osd_datetime_on = (cfg->showDateTime != 0U);
    st->standby_sec = (int16_t)cfg->standbyTimeout;
    st->shutdown_sec = (int16_t)cfg->shutdownTimeout;
    st->distance_unit = cfg->distanceUnit;
    if(cfg->batteryLevel <= 1U) {
        st->battery_display_mode = (uint8_t)cfg->batteryLevel;
    }
    bs_sync_ui(ctx);
}

void bs_settings_apply_user_media(bs_app_ctx_t * ctx, const UiResponseGetUserMediaConfig * cfg)
{
    if(ctx == NULL || cfg == NULL) return;
    bs_state_t * st = &ctx->state;
    st->burst_count = cfg->burstCount;
    st->max_record_sec = (int16_t)cfg->maxRecordDuration;
    st->rav_on = (cfg->recoilPreRecordSwitch != 0U);
    st->rav_duration_sec = (int16_t)cfg->recoilPreRecordDuration;
    st->mic_on = (cfg->micSwitch != 0U);
    bs_sync_ui(ctx);
}

void bs_settings_show_wifi_info(bs_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi)
{
    if(ctx == NULL || wifi == NULL) return;
    snprintf(ctx->state.wifi_ssid, sizeof(ctx->state.wifi_ssid), "%s", wifi->ssid);
    snprintf(ctx->state.wifi_password, sizeof(ctx->state.wifi_password), "%s", wifi->password);
    snprintf(ctx->state.wifi_video_url, sizeof(ctx->state.wifi_video_url), "%s", wifi->video_url);
    bs_sync_ui(ctx);
}

void bs_settings_show_app_version(bs_app_ctx_t * ctx, const char * version)
{
    if(ctx == NULL || version == NULL) return;
    snprintf(ctx->state.app_version, sizeof(ctx->state.app_version), "%s", version);
    bs_sync_ui(ctx);
}

void bs_settings_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    lv_obj_add_event_cb(ctx->views.dialogs.btn_cancel.root, on_modal_btn_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(ctx->views.dialogs.btn_confirm.root, on_modal_btn_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(ctx->views.self_test.confirm_btn.root, on_self_test_confirm_key, LV_EVENT_KEY, ctx);
}

#include "ui/products/zk1756/features/menu_nav.h"
#include "ui/products/zk1756/features/zk_features.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/i18n.h"
#include "ui/kit/media_browser/media_paging.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ZK_YARDS_PER_METER 1.09361
#define ZK_METERS_PER_YARD 0.9144

static void convert_distance_label_unit(lv_obj_t * label, uint8_t target_unit)
{
    if(label == NULL) return;
    const char * txt = lv_label_get_text(label);
    if(txt == NULL || txt[0] == '\0') return;

    if(strstr(txt, "----") != NULL) {
        lv_label_set_text(label, target_unit == 0U ? "----M" : "----Y");
        return;
    }
    size_t len = strlen(txt);
    char cur_unit = txt[len - 1U];
    double val = atof(txt);
    if(cur_unit == 'Y' && target_unit == 0U) {
        lv_label_set_text_fmt(label, "%.1fM", val * ZK_METERS_PER_YARD);
    } else if(cur_unit == 'M' && target_unit == 1U) {
        lv_label_set_text_fmt(label, "%.1fY", val * ZK_YARDS_PER_METER);
    }
}

static int standby_sec_to_min(uint16_t sec, int current_min)
{
    if(sec == 0U) return (current_min > 0) ? current_min : 5;
    int m = ((int)sec + 59) / 60;
    if(m < 1) m = 1;
    if(m > 60) m = 60;
    return m;
}

static int step_standby_minutes(int cur_min, int dir)
{
    if(dir > 0) {
        if(cur_min <= 0) return 1;
        int rem = cur_min % 5;
        int next = (rem == 0) ? (cur_min + 5) : (cur_min + (5 - rem));
        return (next > 60) ? 1 : next;
    } else {
        if(cur_min <= 1) return 60;
        if(cur_min % 5 != 0) {
            int prev = (cur_min / 5) * 5;
            return (prev <= 0) ? 1 : prev;
        }
        return (cur_min == 5) ? 1 : (cur_min - 5);
    }
}

static void send_common_cfg_partial(int8_t show_dt, int16_t standby_sec, int8_t dist_unit)
{
    UiRequestSetUserCommonConfig req = {
        .saveFlag = 1U,
        .showDateTime = show_dt,
        .standbyTimeout = standby_sec,
        .shutdownTimeout = -1,
        .distanceUnit = dist_unit,
        .batteryLevel = -1,
    };
    (void)ui_ipc_send_set_user_common_config(&req);
}

static void send_media_cfg_partial(int8_t rav_sw, int8_t mic_sw)
{
    UiRequestSetUserMediaConfig req = {
        .saveFlag = 1U,
        .burstCount = -1,
        .maxRecordDuration = -1,
        .recoilPreRecordSwitch = rav_sw,
        .recoilPreRecordDuration = -1,
        .micSwitch = mic_sw,
    };
    (void)ui_ipc_send_set_user_media_config(&req);
}

void zk_settings_apply_user_common(zk_app_ctx_t * ctx, const UiResponseGetUserCommonConfig * cfg)
{
    if(ctx == NULL || cfg == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    zk_status_bar_view_t * sb = &ctx->views.status_bar;

    ctx->state.distance_unit = (cfg->distanceUnit < 2U) ? cfg->distanceUnit : 0U;
    ctx->state.osd_datetime_on = (cfg->showDateTime != 0U);
    if(sb->date_item != NULL) lv_obj_set_hidden(sb->date_item, !ctx->state.osd_datetime_on);
    if(sb->time_item != NULL) lv_obj_set_hidden(sb->time_item, !ctx->state.osd_datetime_on);

    lv_label_set_text(m->lrf_unit.label, ctx->state.distance_unit == 0U ? "M" : "Y");
    convert_distance_label_unit(sb->range_label, ctx->state.distance_unit);
    convert_distance_label_unit(sb->osd_off_range_label, ctx->state.distance_unit);

    ctx->state.standby_on = (cfg->standbyTimeout != 0U);
    ctx->state.standby_min = standby_sec_to_min(cfg->standbyTimeout, ctx->state.standby_min);
    zk_row_switch_set_checked(&m->standby_switch, ctx->state.standby_on);
    zk_menu_view_refresh_standby_minutes(m, ctx->state.standby_min);
}

void zk_settings_apply_user_media(zk_app_ctx_t * ctx, const UiResponseGetUserMediaConfig * cfg)
{
    if(ctx == NULL || cfg == NULL) return;
    ctx->state.mic_on = (cfg->micSwitch != 0U);
    ctx->state.rav_on = (cfg->recoilPreRecordSwitch != 0U);
    zk_row_switch_set_checked(&ctx->views.menu.row_mic, ctx->state.mic_on);
    zk_row_switch_set_checked(&ctx->views.menu.row_rav, ctx->state.rav_on);
}

/* ---- 1. 顶层 Mic / RAV / Standby / Setting ---- */
static void top_mic_rav_event_cb(lv_event_t * e)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    bool is_rav = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        zk_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src),
                               is_rav ? "RAV Recording" : "Microphone");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        zk_menu_hide_top(ctx);
    } else if(key == LV_KEY_ENTER) {
        /* 不改本地 UI，发 IPC 等待通知/响应回刷 */
        if(is_rav) {
            bool cur = zk_row_switch_is_checked(&m->row_rav);
            send_media_cfg_partial(cur ? 0 : 1, -1);
        } else {
            bool cur = zk_row_switch_is_checked(&m->row_mic);
            send_media_cfg_partial(-1, cur ? 0 : 1);
        }
    }
}

static void top_standby_event_cb(lv_event_t * e)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * row = m->row_standby.root;
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        zk_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src), "Standby Timer");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER) {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        zk_menu_show_standby_submenu(ctx);
    } else if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        zk_menu_hide_top(ctx);
    }
}

static void standby_sub_event_cb(lv_event_t * e)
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
        zk_menu_hide_standby_submenu(ctx);
        return;
    }

    if(!lv_obj_has_state(row, LV_STATE_USER_1)) {
        if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
        if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    } else if(idx == 1U && (key == LV_KEY_UP || key == LV_KEY_DOWN)) {
        ctx->state.standby_min = step_standby_minutes(ctx->state.standby_min,
                                                      (key == LV_KEY_UP) ? 1 : -1);
        zk_menu_view_refresh_standby_minutes(m, ctx->state.standby_min);
        if(ctx->state.standby_on) {
            send_common_cfg_partial(-1, (int16_t)(ctx->state.standby_min * 60), -1);
        }
        return;
    }

    if(key != LV_KEY_ENTER) return;
    if(idx == 0U) {
        bool next = !zk_row_switch_is_checked(&m->standby_switch);
        ctx->state.standby_on = next;
        zk_row_switch_set_checked(&m->standby_switch, next);
        int16_t sec = next ? (int16_t)(ctx->state.standby_min * 60) : 0;
        send_common_cfg_partial(-1, sec, -1);
    } else if(idx == 1U) {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
    } else if(idx == 2U) {
        zk_menu_hide_standby_submenu(ctx);
    }
}

/* ---- 2. 设置二级菜单与 5 个下挂弹框/编辑器 ---- */
static void show_date_editor(zk_app_ctx_t * ctx)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    ctx->state.edit_dt = ctx->state.now;
    ctx->state.edit_dt.second = 0;

    lv_label_set_text_fmt(d->date_editor.year.label, "%d", ctx->state.edit_dt.year);
    lv_label_set_text_fmt(d->date_editor.month.label, "%d", ctx->state.edit_dt.month);
    lv_label_set_text_fmt(d->date_editor.day.label, "%d", ctx->state.edit_dt.day);
    lv_obj_set_hidden(d->date_editor.root, false);

    lv_obj_t * objs[] = {
        d->date_editor.year.root,  d->date_editor.month.root,
        d->date_editor.day.root,   d->date_editor.confirm.root,
    };
    (void)ui_focus_set_list(objs, 4U, objs[0]);
    zk_menu_relayout(ctx);
}

static void hide_date_editor(zk_app_ctx_t * ctx)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(d->date_editor.root, true);
    lv_obj_set_state(d->date_editor.year.root, LV_STATE_USER_1, false);
    lv_obj_set_state(d->date_editor.month.root, LV_STATE_USER_1, false);
    lv_obj_set_state(d->date_editor.day.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->settings_date.root, LV_STATE_USER_1, false);
    zk_menu_show_settings_submenu(ctx);
    (void)ui_focus_obj(m->settings_date.root);
}

static void show_time_editor(zk_app_ctx_t * ctx)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    ctx->state.edit_dt = ctx->state.now;
    ctx->state.edit_dt.second = 0;

    lv_label_set_text_fmt(d->time_editor.hour.label, "%02d", ctx->state.edit_dt.hour);
    lv_label_set_text_fmt(d->time_editor.minute.label, "%02d", ctx->state.edit_dt.minute);
    lv_obj_set_hidden(d->time_editor.root, false);

    lv_obj_t * objs[] = {
        d->time_editor.hour.root, d->time_editor.minute.root, d->time_editor.confirm.root
    };
    (void)ui_focus_set_list(objs, 3U, objs[0]);
    zk_menu_relayout(ctx);
}

static void hide_time_editor(zk_app_ctx_t * ctx)
{
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(d->time_editor.root, true);
    lv_obj_set_state(d->time_editor.hour.root, LV_STATE_USER_1, false);
    lv_obj_set_state(d->time_editor.minute.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->settings_time.root, LV_STATE_USER_1, false);
    zk_menu_show_settings_submenu(ctx);
    (void)ui_focus_obj(m->settings_time.root);
}

static void show_settings_dialog(zk_app_ctx_t * ctx, lv_obj_t * dlg_root,
                                 lv_obj_t * ok_root, lv_obj_t * cancel_root)
{
    lv_obj_set_hidden(dlg_root, false);
    if(cancel_root != NULL) {
        lv_obj_t * objs[] = { ok_root, cancel_root };
        (void)ui_focus_set_list(objs, 2U, cancel_root);
    } else {
        lv_obj_t * objs[] = { ok_root };
        (void)ui_focus_set_list(objs, 1U, ok_root);
    }
    zk_menu_relayout(ctx);
}

static void hide_settings_dialog(zk_app_ctx_t * ctx, lv_obj_t * dlg_root, lv_obj_t * owner_row)
{
    lv_obj_set_hidden(dlg_root, true);
    if(owner_row != NULL) lv_obj_set_state(owner_row, LV_STATE_USER_1, false);
    zk_menu_show_settings_submenu(ctx);
    if(owner_row != NULL) (void)ui_focus_obj(owner_row);
}

void zk_settings_show_wifi_info(zk_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi)
{
    if(ctx == NULL || wifi == NULL) return;
    snprintf(ctx->state.info_ssid, sizeof(ctx->state.info_ssid), "%s", wifi->ssid);
    snprintf(ctx->state.info_password, sizeof(ctx->state.info_password), "%s", wifi->password);
    snprintf(ctx->state.info_video_url, sizeof(ctx->state.info_video_url), "%s", wifi->video_url);
    ctx->state.info_has_wifi = true;
    zk_dialogs_refresh_info_text(&ctx->views.dialogs, &ctx->state);
    show_settings_dialog(ctx,
                         ctx->views.dialogs.info.root,
                         ctx->views.dialogs.info.ok_btn.root,
                         NULL);
}

void zk_settings_show_app_version(zk_app_ctx_t * ctx, const char * version)
{
    if(ctx == NULL || version == NULL) return;
    snprintf(ctx->state.info_version, sizeof(ctx->state.info_version), "%s", version);
    ctx->state.info_has_wifi = false;
    zk_dialogs_refresh_info_text(&ctx->views.dialogs, &ctx->state);
}

static void top_settings_event_cb(lv_event_t * e)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * row = m->row_setting.root;
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        zk_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src), "Setting");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER) {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        zk_menu_show_settings_submenu(ctx);
    } else if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        zk_menu_hide_top(ctx);
    }
}

static void step_language(zk_app_ctx_t * ctx, int delta)
{
    int count = ui_i18n_pack_count();
    if(count <= 1) return;
    int cur = ui_i18n_current_index();
    int next = (cur + delta + count) % count;
    if(ui_i18n_load_index(next) != 0) return;

    int active = ui_i18n_current_index();
    lv_label_set_text(ctx->views.menu.settings_language.label,
                      ui_i18n_pack_lang_name(active));
    int pack_id = ui_i18n_pack_lang_id(active);
    UiRequestSaveLanguageConfig req = {
        .langType = (pack_id >= 0) ? (ROE_U8)pack_id : (ROE_U8)active,
    };
    (void)ui_ipc_send_save_language_config(&req);
    ui_i18n_notify_listeners();
}

static void settings_sub_event_cb(lv_event_t * e)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_set_titles[6] = {
        "Date", "Time", "Language", "Factory Reset", "Formatting SD", "System Info"
    };
    if(code == LV_EVENT_FOCUSED && idx < 6U) {
        zk_menu_view_set_title(m->settings_title, m->settings_title_src,
                               sizeof(m->settings_title_src), k_set_titles[idx]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        zk_menu_hide_settings_submenu(ctx);
        return;
    }

    if(!lv_obj_has_state(row, LV_STATE_USER_1)) {
        if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
        if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    } else if(idx == 2U && (key == LV_KEY_UP || key == LV_KEY_DOWN)) {
        step_language(ctx, (key == LV_KEY_UP) ? 1 : -1);
        return;
    }

    if(key != LV_KEY_ENTER) return;
    lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));

    switch(idx) {
    case 0U: show_date_editor(ctx); break;
    case 1U: show_time_editor(ctx); break;
    case 2U: break; /* Language 仅切换 USER_1 编辑态 */
    case 3U:
        show_settings_dialog(ctx, d->factory_reset.root,
                             d->factory_reset.ok_btn.root,
                             d->factory_reset.cancel_btn.root);
        break;
    case 4U:
        show_settings_dialog(ctx, d->format_sd.root,
                             d->format_sd.ok_btn.root,
                             d->format_sd.cancel_btn.root);
        break;
    case 5U:
        (void)ui_ipc_send_get_app_version();
        (void)ui_ipc_send_get_wifi_info();
        break;
    default:
        break;
    }
}

/* ---- 3. 日期 / 时间编辑器回调 ---- */
static void send_system_time(const ui_datetime_t * dt)
{
    UiRequestSetSystemTime req = {
        .year   = (ROE_U16)dt->year,
        .month  = (ROE_U8)dt->month,
        .day    = (ROE_U8)dt->day,
        .hour   = (ROE_U8)dt->hour,
        .minute = (ROE_U8)dt->minute,
        .second = (ROE_U8)dt->second,
    };
    (void)ui_ipc_send_set_system_time(&req);
}

static void date_editor_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    uint32_t field = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        hide_date_editor(ctx);
        return;
    }

    if(!lv_obj_has_state(row, LV_STATE_USER_1)) {
        if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
        if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    } else if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        int step = (key == LV_KEY_UP) ? 1 : -1;
        ui_datetime_t * dt = &ctx->state.edit_dt;
        if(field == 0U) {
            dt->year += step;
            if(dt->year > 2099) dt->year = 2026;
            if(dt->year < 2026) dt->year = 2099;
        } else if(field == 1U) {
            dt->month += step;
            if(dt->month > 12) dt->month = 1;
            if(dt->month < 1) dt->month = 12;
        } else if(field == 2U) {
            int dim = (int)ui_media_days_in_month((int16_t)dt->year, (int8_t)dt->month);
            dt->day += step;
            if(dt->day > dim) dt->day = 1;
            if(dt->day < 1) dt->day = dim;
        }
        int dim = (int)ui_media_days_in_month((int16_t)dt->year, (int8_t)dt->month);
        if(dt->day > dim) dt->day = dim;

        lv_label_set_text_fmt(d->date_editor.year.label, "%d", dt->year);
        lv_label_set_text_fmt(d->date_editor.month.label, "%d", dt->month);
        lv_label_set_text_fmt(d->date_editor.day.label, "%d", dt->day);
        return;
    }

    if(key != LV_KEY_ENTER) return;
    if(field == 3U) {
        send_system_time(&ctx->state.edit_dt);
        ctx->state.now = ctx->state.edit_dt;
        zk_status_bar_set_datetime(&ctx->views.status_bar, &ctx->state.now, ctx->state.osd_datetime_on);
        hide_date_editor(ctx);
    } else {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
    }
}

static void time_editor_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_dialogs_view_t * d = &ctx->views.dialogs;
    uint32_t field = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        hide_time_editor(ctx);
        return;
    }

    if(!lv_obj_has_state(row, LV_STATE_USER_1)) {
        if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
        if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    } else if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        int step = (key == LV_KEY_UP) ? 1 : -1;
        ui_datetime_t * dt = &ctx->state.edit_dt;
        if(field == 0U) {
            dt->hour = (dt->hour + step + 24) % 24;
            lv_label_set_text_fmt(d->time_editor.hour.label, "%02d", dt->hour);
        } else if(field == 1U) {
            dt->minute = (dt->minute + step + 60) % 60;
            lv_label_set_text_fmt(d->time_editor.minute.label, "%02d", dt->minute);
        }
        return;
    }

    if(key != LV_KEY_ENTER) return;
    if(field == 2U) {
        send_system_time(&ctx->state.edit_dt);
        ctx->state.now = ctx->state.edit_dt;
        zk_status_bar_set_datetime(&ctx->views.status_bar, &ctx->state.now, ctx->state.osd_datetime_on);
        hide_time_editor(ctx);
    } else {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
    }
}

/* ---- 4. FactoryReset / FormatSD / SystemInfo / PowerOff / SelfTest 弹框 ---- */
static void factory_reset_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC || (key == LV_KEY_ENTER && !is_ok)) {
        hide_settings_dialog(ctx, ctx->views.dialogs.factory_reset.root,
                             ctx->views.menu.settings_factory_reset.root);
    } else if(key == LV_KEY_ENTER && is_ok) {
        hide_settings_dialog(ctx, ctx->views.dialogs.factory_reset.root,
                             ctx->views.menu.settings_factory_reset.root);
        (void)ui_ipc_send_restore_factory();
    }
}

static void format_sd_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC || (key == LV_KEY_ENTER && !is_ok)) {
        hide_settings_dialog(ctx, ctx->views.dialogs.format_sd.root,
                             ctx->views.menu.settings_format_sd.root);
    } else if(key == LV_KEY_ENTER && is_ok) {
        hide_settings_dialog(ctx, ctx->views.dialogs.format_sd.root,
                             ctx->views.menu.settings_format_sd.root);
        (void)ui_ipc_send_format_disk();
    }
}

static void info_ok_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
        hide_settings_dialog(ctx, ctx->views.dialogs.info.root,
                             ctx->views.menu.settings_system_info.root);
    }
}

static void power_off_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    lv_group_t * grp = ctx->views.dialogs.power_off_popup.group;
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) {
        if(grp != NULL) lv_group_focus_next(grp);
    } else if(key == LV_KEY_DOWN) {
        if(grp != NULL) lv_group_focus_prev(grp);
    } else if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
        if(key == LV_KEY_ENTER && is_ok) {
            (void)ui_ipc_send_shutdown();
        }
        (void)ui_popup_stack_pop(&ctx->views.popup_stack);
        if(ui_popup_stack_depth(&ctx->views.popup_stack) == 0U) {
            (void)ui_ipc_send_exit_dialog_box();
        }
    }
}

static void self_test_confirm_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
        (void)ui_popup_stack_pop(&ctx->views.popup_stack);
        if(ui_popup_stack_depth(&ctx->views.popup_stack) == 0U) {
            (void)ui_ipc_send_exit_dialog_box();
        }
        lv_screen_load(ctx->views.main_screen);
    }
}

void zk_settings_ctrl_bind(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    zk_dialogs_view_t * d = &ctx->views.dialogs;

    lv_obj_add_event_cb(m->row_mic.root, top_mic_rav_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->row_rav.root, top_mic_rav_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->row_standby.root, top_standby_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(m->row_setting.root, top_settings_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_add_event_cb(m->standby_switch.root, standby_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->standby_time.root, standby_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->standby_return.root, standby_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);

    lv_obj_add_event_cb(m->settings_date.root, settings_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->settings_time.root, settings_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->settings_language.root, settings_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(m->settings_factory_reset.root, settings_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);
    lv_obj_add_event_cb(m->settings_format_sd.root, settings_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)4U);
    lv_obj_add_event_cb(m->settings_system_info.root, settings_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)5U);

    lv_obj_add_event_cb(d->date_editor.year.root, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(d->date_editor.month.root, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->date_editor.day.root, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(d->date_editor.confirm.root, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);

    lv_obj_add_event_cb(d->time_editor.hour.root, time_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(d->time_editor.minute.root, time_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->time_editor.confirm.root, time_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);

    lv_obj_add_event_cb(d->factory_reset.ok_btn.root, factory_reset_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->factory_reset.cancel_btn.root, factory_reset_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);

    lv_obj_add_event_cb(d->format_sd.ok_btn.root, format_sd_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->format_sd.cancel_btn.root, format_sd_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);

    lv_obj_add_event_cb(d->info.ok_btn.root, info_ok_btn_cb, LV_EVENT_ALL, NULL);

    lv_obj_add_event_cb(d->power_off.ok_btn.root, power_off_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->power_off.cancel_btn.root, power_off_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);

    lv_obj_add_event_cb(ctx->views.self_test.confirm_label, self_test_confirm_cb, LV_EVENT_ALL, NULL);
}

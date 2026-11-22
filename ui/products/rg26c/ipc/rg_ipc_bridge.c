#include "ui/products/rg26c/ipc/rg_ipc_bridge.h"
#include "ui/base/keypad_indev.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/features/menu_ctrl.h"
#include "ui/products/rg26c/features/playback_ctrl.h"

#include <stdio.h>
#include <string.h>

static void self_test_timer_cb(lv_timer_t * timer)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)lv_timer_get_user_data(timer);
    if(ctx == NULL) return;
    rg_menu_exit_self_test(ctx);
}

/* ---- 1. 系统与菜单导航通知 ---- */
static void on_device_init_config(void * user_ctx, const UiNotificationDeviceInitConfig * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.gnss_sys_idx = msg->satelliteSystem & 3U;
    ctx->state.detect_sw_idx = (msg->targetRecognitionSwitch != 0U) ? 0U : 1U;
    if(msg->language <= 3U && msg->language != ctx->state.lang_idx) {
        ctx->state.lang_idx = msg->language;
        if(ui_i18n_select_by_lang_id((int)msg->language) == 0) {
            ui_i18n_notify_listeners();
        }
    }
}

static void on_resource_path(void * user_ctx, const ui_ipc_resource_paths_t * paths)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || paths == NULL) return;
    rg_state_set_thumbnail_dir(&ctx->state, paths->album, paths->thumbnail);
}

static void on_key_event(void * user_ctx, const UiNotificationKeyEventInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    /* 严格二选一：inMenu == 1 注入按键导航，否则仅刷新带边条模式的硬件按键图标 */
    if(msg->inMenu == 1U) {
        ui_keypad_inject_ipc_code(msg->keyCode);
    } else {
        rg_frame_bar_set_key_status(&ctx->views.frame_bar, msg->keyCode, msg->keyEvent);
    }
}

static void on_main_menu_operate(void * user_ctx, const UiNotificationMainMenuOperate * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    if(msg->action == 0U && msg->option == 1U) {
        rg_menu_close_all(ctx, true);
    } else if(msg->action == 1U) {
        rg_menu_open_top(ctx);
    }
}

static void on_dialog_box_display(void * user_ctx, const UiNotificationDialogBoxDisplay * msg)
{
    rg_menu_on_dialog_display((rg_app_ctx_t *)user_ctx, msg);
}

/* ---- 2. 视频 / 媒体 / 外设通知 ---- */
static void on_main_display_status(void * user_ctx, const UiNotificationMainDisplayStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_frame_bar_set_oled_status(&ctx->views.frame_bar, msg->state);
}

static void on_video_zoom(void * user_ctx, const UiNotificationVideoZoomInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.zoom_value = msg->zoomValue;
    ctx->state.zoom_precision = msg->precision;
    rg_osd_set_zoom(&ctx->views.osd, msg->zoomValue, msg->precision);
    if(ctx->state.current_menu_state == RG_MENU_DISPLAY) {
        lv_label_set_text_fmt(ctx->views.menu.submenu_rows[2].value_label,
                              "x%.*f", (int)msg->precision, (double)msg->zoomValue);
    }
}

static void on_observe_mode(void * user_ctx, const UiNotificationObserveMode * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.fusion_mode_idx = msg->mainScreenMode % 3U;
    rg_osd_set_observe_mode(&ctx->views.osd, ctx->state.fusion_mode_idx);
}

static void on_capture_status(void * user_ctx, const UiNotificationCaptureStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_capture(&ctx->views.osd, msg->action);
}

static void on_record_status(void * user_ctx, const UiNotificationRecordStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_record(&ctx->views.osd, &ctx->state, msg->countUpTime);
}

static void on_device_ability(void * user_ctx, const UiNotificationDeviceAbility * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.has_mcf = (msg->mcfVideoInputCount == 1U);
    ctx->state.fusion_mode_count = ctx->state.has_mcf ? 3U : 2U;
    ctx->state.has_gnss = (msg->gnssCount == 1U);
    ctx->state.has_compass = (msg->compassCount == 1U);
    ctx->state.has_pantilt = (msg->panTiltCount == 1U);

    rg_state_rebuild_top_domains(&ctx->state);
    rg_menu_view_rebuild_top_icons(&ctx->views.menu, &ctx->state);
}

static void on_self_test(void * user_ctx, const UiNotificationPeripheralSelfTestInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    for(uint32_t i = 0; i < RG_SELF_TEST_ITEMS; i++) {
        ctx->state.self_test_items[i] = (msg->selfItem[i] < 3U) ? msg->selfItem[i] : 0U;
    }
    rg_self_test_view_apply_states(&ctx->views.self_test, ctx->state.self_test_items);

    if(msg->selfCheckState == 0U) return;

    rg_osd_set_sd_state(&ctx->views.osd, ctx->state.self_test_items[2] == 1U);

    int sum = 0;
    for(uint32_t i = 0; i < RG_SELF_TEST_ITEMS; i++) {
        sum += (int)ctx->state.self_test_items[i];
    }

    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }

    if(sum == 7) {
        ctx->self_test_timer = lv_timer_create(self_test_timer_cb, 1000U, ctx);
    } else {
        lv_obj_set_hidden(ctx->views.self_test.confirm_box, false);
        lv_group_t * grp = ui_keypad_get_group();
        if(grp != NULL) {
            lv_group_remove_all_objs(grp);
            lv_group_add_obj(grp, ctx->views.self_test.confirm_box);
            lv_group_focus_obj(ctx->views.self_test.confirm_box);
        }
        ctx->self_test_timer = lv_timer_create(self_test_timer_cb, 60000U, ctx);
    }
}

static void on_peripheral_realtime(void * user_ctx, const UiNotificationPeripheralRealTimeInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.sd_percent = msg->sdPercent;
    ctx->state.external_power = msg->externalPower;
    ctx->state.battery_percent = msg->batteryPercent;
    rg_osd_set_realtime(&ctx->views.osd, msg->sdPercent, msg->externalPower, msg->batteryPercent);
}

static void on_battery_info(void * user_ctx, const UiNotificationPeripheralBatteryInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_ext_battery(&ctx->views.osd, msg->deviceType, msg->batteryPercent);
}

static void on_bad_pixel_threshold(void * user_ctx, const UiNotificationInfraredBadPixelThreshold * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.bp_min = msg->minValue;
    ctx->state.bp_max = msg->maxValue;
    ctx->state.bp_threshold = msg->defaultValue;
    if(ctx->state.badpixel_open) {
        lv_label_set_text_fmt(ctx->views.menu.badpixel_rows[1].value_label,
                              "%u", (unsigned)msg->defaultValue);
    }
}

static void on_bad_pixel_count(void * user_ctx, const UiNotificationInfraredBadPixelCount * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.bp_count = msg->badPixelCount;
    lv_label_set_text_fmt(ctx->views.menu.badpixel_rows[0].value_label,
                          "%u", (unsigned)msg->badPixelCount);
}

/* ---- 3. 罗盘 / GNSS / 测距 / 云台通知 ---- */
static void on_compass_data(void * user_ctx, const UiNotificationCompassData * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.yaw_deg = msg->yaw;
    ctx->state.pitch_deg = msg->pitch;
    ctx->state.roll_deg = msg->roll;
    rg_osd_set_compass_angles(&ctx->views.osd, msg->yaw, msg->pitch, msg->roll);
}

static void on_magnetic_declination(void * user_ctx, const UiNotificationInitialMagneticDeclination * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.declination_total = (int32_t)(msg->magneticDeclination * 100.0f);
    if(ctx->state.current_menu_state == RG_MENU_COMPASS) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_COMPASS);
    }
}

static void on_compass_calibration_score(void * user_ctx, const UiNotificationCompassCalibrationScore * msg)
{
    rg_menu_on_calibration_score((rg_app_ctx_t *)user_ctx, msg);
}

static void on_gnss_data(void * user_ctx, const UiNotificationGnssData * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_gnss_data(&ctx->views.osd, &ctx->state, msg);
}

static void on_range_finder_status(void * user_ctx, const UiNotificationRangeFinderStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.range_power_idx = (msg->state != 0U) ? 0U : 1U;
    rg_osd_set_rangefinder_on(&ctx->views.osd, msg->state != 0U);
    if(ctx->state.current_menu_state == RG_MENU_RANGEFINDER) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_RANGEFINDER);
    }
}

static void on_range_data(void * user_ctx, const UiNotificationRangeData * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_range_data(&ctx->views.osd, msg);
}

static void on_range_countdown(void * user_ctx, const UiNotificationRangeCountdown * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_range_countdown(&ctx->views.osd, msg->countDown);
}

static void on_pantilt_h_running(void * user_ctx, const UiNotificationPanTiltHorizontalRunningStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    if(msg->state == 1U) {
        ctx->state.ptz_left_idx = 1U;
        ctx->state.ptz_right_idx = 0U;
    } else if(msg->state == 2U) {
        ctx->state.ptz_left_idx = 0U;
        ctx->state.ptz_right_idx = 1U;
    } else {
        ctx->state.ptz_left_idx = 1U;
        ctx->state.ptz_right_idx = 1U;
    }
    if(ctx->state.current_menu_state == RG_MENU_PANTILT) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_PANTILT);
    }
}

static void on_pantilt_v_running(void * user_ctx, const UiNotificationPanTiltVerticalRunningStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    if(msg->state == 1U) {
        ctx->state.ptz_up_idx = 0U;
        ctx->state.ptz_down_idx = 1U;
    } else if(msg->state == 2U) {
        ctx->state.ptz_up_idx = 1U;
        ctx->state.ptz_down_idx = 0U;
    } else {
        ctx->state.ptz_up_idx = 1U;
        ctx->state.ptz_down_idx = 1U;
    }
    if(ctx->state.current_menu_state == RG_MENU_PANTILT) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_PANTILT);
    }
}

static void on_pantilt_operate(void * user_ctx, const UiNotificationPanTiltOperateInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_frame_bar_set_gimbal_status(&ctx->views.frame_bar, msg->direction, msg->state);
}

/* ---- 4. 响应回调 ---- */
static void on_rsp_get_app_version(void * user_ctx, const ui_ipc_version_info_t * info)
{
    if(info == NULL || info->result != 0U) return;
    rg_menu_on_version_info((rg_app_ctx_t *)user_ctx, info->version);
}

static void on_rsp_get_wifi_info(void * user_ctx, const ui_ipc_wifi_info_t * info)
{
    if(info == NULL || info->result != 0U) return;
    rg_menu_on_wifi_info((rg_app_ctx_t *)user_ctx, info);
}

static void on_rsp_restore_factory(void * user_ctx, const UiResponseRestoreFactory * res)
{
    if(res == NULL) return;
    rg_menu_on_restore_factory_rsp((rg_app_ctx_t *)user_ctx, res->result);
}

static void on_rsp_format_disk(void * user_ctx, const UiResponseFormatDisk * res)
{
    if(res == NULL) return;
    rg_menu_on_format_disk_rsp((rg_app_ctx_t *)user_ctx, res->result);
}

static void on_rsp_infrared_pseudo_color(void * user_ctx, const UiResponseAdjustInfraredPseudoColor * res)
{
    if(res == NULL) return;
    rg_menu_on_pseudocolor_rsp((rg_app_ctx_t *)user_ctx, res->result);
}

static void on_rsp_get_media_list(void * user_ctx, const ui_ipc_media_list_t * list)
{
    rg_playback_on_rsp_file_list((rg_app_ctx_t *)user_ctx, list);
}

static void on_rsp_delete_media(void * user_ctx, const UiResponseDeleteMediaFile * res)
{
    rg_playback_on_rsp_delete((rg_app_ctx_t *)user_ctx, res);
}

static void on_rsp_play_media(void * user_ctx, const UiResponsePlayMediaFile * res)
{
    rg_playback_on_rsp_play((rg_app_ctx_t *)user_ctx, res);
}

static void on_rsp_stop_media_play(void * user_ctx, const UiResponseStopMediaFilePlay * res)
{
    rg_playback_on_rsp_stop((rg_app_ctx_t *)user_ctx, res);
}

void rg_ipc_bridge_init(rg_app_ctx_t * ctx)
{
    ui_ipc_handlers_t h;
    memset(&h, 0, sizeof(h));

    h.notify.on_device_init_config        = on_device_init_config;
    h.notify.on_resource_path             = on_resource_path;
    h.notify.on_key_event                 = on_key_event;
    h.notify.on_main_menu_operate         = on_main_menu_operate;
    h.notify.on_dialog_box_display        = on_dialog_box_display;
    h.notify.on_main_display_status       = on_main_display_status;
    h.notify.on_video_zoom                = on_video_zoom;
    h.notify.on_observe_mode              = on_observe_mode;
    h.notify.on_capture_status            = on_capture_status;
    h.notify.on_record_status             = on_record_status;
    h.notify.on_device_ability            = on_device_ability;
    h.notify.on_self_test                 = on_self_test;
    h.notify.on_peripheral_realtime       = on_peripheral_realtime;
    h.notify.on_battery_info              = on_battery_info;
    h.notify.on_bad_pixel_threshold       = on_bad_pixel_threshold;
    h.notify.on_bad_pixel_count           = on_bad_pixel_count;
    h.notify.on_compass_data              = on_compass_data;
    h.notify.on_magnetic_declination      = on_magnetic_declination;
    h.notify.on_compass_calibration_score = on_compass_calibration_score;
    h.notify.on_gnss_data                 = on_gnss_data;
    h.notify.on_range_finder_status       = on_range_finder_status;
    h.notify.on_range_data                = on_range_data;
    h.notify.on_range_countdown           = on_range_countdown;
    h.notify.on_pantilt_h_running         = on_pantilt_h_running;
    h.notify.on_pantilt_v_running         = on_pantilt_v_running;
    h.notify.on_pantilt_operate           = on_pantilt_operate;

    h.response.on_get_app_version       = on_rsp_get_app_version;
    h.response.on_get_wifi_info         = on_rsp_get_wifi_info;
    h.response.on_restore_factory       = on_rsp_restore_factory;
    h.response.on_format_disk           = on_rsp_format_disk;
    h.response.on_infrared_pseudo_color = on_rsp_infrared_pseudo_color;
    h.response.on_get_media_list        = on_rsp_get_media_list;
    h.response.on_delete_media          = on_rsp_delete_media;
    h.response.on_play_media            = on_rsp_play_media;
    h.response.on_stop_media_play       = on_rsp_stop_media_play;

    ui_ipc_register_handlers(&h, ctx);
}

void rg_ipc_bridge_deinit(rg_app_ctx_t * ctx)
{
    if(ctx != NULL && ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    ui_ipc_register_handlers(NULL, NULL);
}

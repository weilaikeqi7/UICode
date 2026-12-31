/*
 * bs_ipc_bridge.c —— BS7535 方案A 完整 9341 IPC 通知与响应适配实现。
 */
#include "ui/products/bs7535/ipc/bs_ipc_bridge.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/ext_dialog.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/ipc/dispatch/handlers.h"
#include "ui/kit/i18n.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/playback_ctrl.h"
#include "ui/products/bs7535/features/reticle_ctrl.h"

#include <stdio.h>
#include <string.h>

static void dismiss_self_test_screen(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    ctx->state.self_test_active = false;
    lv_obj_set_hidden(ctx->views.self_test.confirm_btn.root, true);
    bs_screen_apply(ctx);
}

static void self_test_auto_pass_cb(lv_timer_t * t)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_timer_get_user_data(t);
    if(ctx == NULL) return;
    ctx->self_test_timer = NULL;
    dismiss_self_test_screen(ctx);
    if(ui_popup_stack_depth(&ctx->views.popup_stack) == 0U) {
        (void)ui_ipc_send_exit_dialog_box();
    }
    bs_sync_ui(ctx);

}

static void on_device_init_config(void * user_ctx, const UiNotificationDeviceInitConfig * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    (void)ui_i18n_select_by_lang_id((int)msg->language);
    ui_i18n_notify_listeners();
    ctx->state.hot_track_on = (msg->hotTrackSwitch != 0U);
    ctx->state.recognition_on = (msg->targetRecognitionSwitch != 0U);
    bs_menu_nav_refresh(ctx);
}

static void on_resource_path(void * user_ctx, const ui_ipc_resource_paths_t * paths)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || paths == NULL) return;
    ctx->state.resources = *paths;
    if(paths->translate[0] != '\0') {
        if(ui_i18n_sync_ipc_dir(paths->translate) == 0) {
            ui_i18n_notify_listeners();
        }
    }
}

static void on_key_event(void * user_ctx, const UiNotificationKeyEventInfo * msg)
{
    (void)user_ctx;
    if(msg == NULL) return;
    if(msg->inMenu != 1U) {
        /* 不在菜单时按键归主控处理，UI 静默忽略，不打日志以免刷屏 */
        return;
    }
    ui_keypad_inject_ipc_code(msg->keyCode);
}

static void on_main_menu_operate(void * user_ctx, const UiNotificationMainMenuOperate * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    if(msg->action == UI_MENU_ACTION_OPEN) {
        if(ctx->state.page == BS_PAGE_LIVE) {
            bs_menu_nav_open_page(ctx, BS_PAGE_L1);
        }
    } else if(msg->action == UI_MENU_ACTION_EXIT) {
        if(msg->option == UI_MENU_EXIT_ONE_LEVEL) {
            ui_keypad_simulate_slot(BS_KEY_SLOT_ESC);
        } else {
            bs_menu_nav_force_close_all(ctx);
            (void)ui_ipc_send_exit_menu();
        }
    }
}

static void on_dialog_box_display(void * user_ctx, const UiNotificationDialogBoxDisplay * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ui_popup_stack_t * stack = &ctx->views.popup_stack;

    if(msg->dialogType == UI_DIALOG_TYPE_CLOSE) {
        /* 主控只关闭它打开的外部层（外部模态 / 自检），菜单内本地确认框保持不动。
         * option 0 关一层（外部模态优先于自检），option 1 关全部外部层。 */
        bool ext_modal = bs_modal_is_external(ctx->state.active_modal);
        bool self_test = ui_popup_stack_contains(stack, &ctx->views.self_test.popup) ||
                         ctx->state.self_test_active ||
                         lv_screen_active() == ctx->views.self_test.screen;
        ui_ext_dialog_close_plan_t plan = ui_ext_dialog_plan_close(ext_modal, self_test, msg->option);
        if(plan.close_ext) {
            ctx->state.active_modal = BS_MODAL_NONE;
            bs_dialogs_close_modal(&ctx->views.dialogs, stack);
        }
        if(plan.close_self_test) {
            (void)ui_popup_stack_remove(stack, &ctx->views.self_test.popup);
            dismiss_self_test_screen(ctx);
        }
        if(plan.bad_option) UI_LOG_WARN("[BS][DLG] unknown close option:%u", (unsigned)msg->option);
        if(plan.send_exit) (void)ui_ipc_send_exit_dialog_box();
        bs_sync_ui(ctx);
    } else if(msg->dialogType == UI_DIALOG_TYPE_SHUTTING_DOWN) {
        bs_open_modal(ctx, BS_MODAL_SHUTTING_DOWN, "dlgShuttingDown", NULL, NULL, true);
    } else if(msg->dialogType == UI_DIALOG_TYPE_POWER_OFF) {
        bs_open_modal(ctx, BS_MODAL_POWER_OFF, "dlgPowerOff", "confirm", "cancel", true);
    } else if(msg->dialogType == UI_DIALOG_TYPE_LRF_NOT_OPEN) {
        bs_open_modal(ctx, BS_MODAL_LRF_NOT_OPEN, "dlgLrfNotOpen", "confirm", NULL, false);
    }
}

static void on_reticle_overall(void * user_ctx, const UiNotificationReticleOverallInfo * msg)
{
    bs_reticle_on_notify_overall((bs_app_ctx_t *)user_ctx, msg);
}

static void on_reticle_info_update(void * user_ctx, const ui_ipc_reticle_update_t * update)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || update == NULL) return;

    for(uint8_t i = 0; i < update->count && i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        const ui_ipc_reticle_entry_t * e = &update->entries[i];
        if(e->item_index >= UI_MAX_DIVIDING_PLATES_NUM) continue;

        lv_obj_t * box = ctx->views.hud.reticle_overlay_boxes[e->item_index];
        lv_obj_t * img = ctx->views.hud.reticle_overlay_images[e->item_index];
        if(box == NULL || img == NULL) continue;

        /* 协议约定 state < 0（如 -1）表示该槽位保持不变，禁止当成“显示”。 */
        if(e->state < 0) continue;

        ctx->state.reticle_overlay_state[e->item_index] = (e->state != 0) ? 1U : 0U;
        if(e->state == 0) {
            lv_obj_set_hidden(box, true);
            continue;
        }

        lv_obj_set_size(box, e->cutting_width, e->cutting_height);
        lv_obj_set_pos(box, e->display_x + e->cutting_x, e->display_y + e->cutting_y);
        lv_obj_set_pos(img, -e->cutting_x, -e->cutting_y);

        /* 带递增序号的文件名使路径每次变化，避免 LVGL 按路径命中旧图缓存不重新解码
         * （本版 LVGL 无 lv_image_cache_drop 公开 API）。 */
        static uint8_t s_bmp_seq[UI_MAX_DIVIDING_PLATES_NUM];
        uint8_t bmp_seq = ++s_bmp_seq[e->item_index];
        char bmp_path[64];
        snprintf(bmp_path, sizeof(bmp_path), "/run/reticleUi%u_%u.bmp",
                 (unsigned)e->item_index, (unsigned)bmp_seq);
        if(e->name[0] != '\0') {
            (void)rename(e->name, bmp_path);
        }
        FILE * fp = fopen(bmp_path, "rb");
        if(fp == NULL) {
            ctx->state.reticle_overlay_state[e->item_index] = 0U;
            lv_obj_set_hidden(box, true);
            continue;
        }
        fclose(fp);
        char lv_src[80];
        snprintf(lv_src, sizeof(lv_src), "A:%s", bmp_path);
        lv_image_set_src(img, lv_src);
        lv_obj_update_layout(box);
        /* 删除上一序号的旧图文件，避免 /run 堆积（已解码内容在内存中） */
        char old_bmp_path[64];
        snprintf(old_bmp_path, sizeof(old_bmp_path), "/run/reticleUi%u_%u.bmp",
                 (unsigned)e->item_index, (unsigned)(uint8_t)(bmp_seq - 1U));
        (void)remove(old_bmp_path);
    }
    bs_sync_ui(ctx);
}

static void on_osd_show_switch(void * user_ctx, const UiNotificationOsdShowSwitch * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    /* 协议规定 ROE_S8 < 0 表示保持不变，严禁把 -1 当成关 */
    if(msg->all >= 0) {
        ctx->state.osd_all_on = (msg->all == 1);
        /* 自检进行中仅记录期望 OSD 状态，等自检完成后再切到主屏/纯观屏 */
        bs_screen_apply(ctx); /* 自检进行中保持自检屏，完成后自动按 OSD 状态切换 */
    }
    if(msg->datetime >= 0) {
        ctx->state.osd_datetime_on = (msg->datetime == 1);
    }
    bs_sync_ui(ctx);
}

static void on_video_zoom(void * user_ctx, const UiNotificationVideoZoomInfo * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.zoom_value = msg->zoomValue;
    ctx->state.zoom_precision = msg->precision;
    bs_menu_nav_refresh(ctx);
}

static void on_video_freezing(void * user_ctx, const UiNotificationVideoOutputFreezing * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.freeze_on = (msg->state != 0U);
    bs_menu_nav_refresh(ctx);
}

static void on_observe_mode(void * user_ctx, const UiNotificationObserveMode * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    if(msg->mainScreenMode <= 2U) ctx->state.main_mode = msg->mainScreenMode;
    if(msg->pipMode <= 2U) ctx->state.pip_mode = msg->pipMode;
    bs_menu_nav_refresh(ctx);
}

static void on_infrared_pseudo_color(void * user_ctx, const UiNotificationInfraredPseudoColorMode * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL || msg->mode >= BS_PSEUDO_COLOR_MAX) return;
    ctx->state.pseudo_color = msg->mode;
    bs_menu_nav_refresh(ctx);
}

static void on_capture_status(void * user_ctx, const UiNotificationCaptureStatus * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.capture_active = (msg->action == 1U);
    bs_sync_ui(ctx);
}

static void on_record_status(void * user_ctx, const UiNotificationRecordStatus * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.record_sec = msg->countUpTime;
    ctx->state.recording_visible = (msg->countUpTime >= 0);
    bs_sync_ui_deferred(ctx);
}

static void on_media_play_operate(void * user_ctx, const UiNotificationMediaFilePlayOperate * msg)
{
    (void)user_ctx;
    if(msg == NULL) return;
    bs_playback_on_notify_play_operate(msg->action);
}

static void on_device_ability(void * user_ctx, const UiNotificationDeviceAbility * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    bs_ability_t * a = &ctx->state.ability;
    a->received = true;
    a->camera = msg->cameraVideoInputCount;
    a->low_light = msg->lowLightVideoInputCount;
    a->infrared = msg->infraredVideoInputCount;
    a->remote_in = msg->remoteVideoInputCount;
    a->mcf = msg->mcfVideoInputCount;
    a->main_display = msg->mainDisplayCount;
    a->extend_display = msg->extendedDisplayCount;
    a->remote_display = msg->remoteDisplayCount;
    a->audio_in = msg->audioInputCount;
    a->audio_out = msg->audioOutputCount;
    a->usb = msg->usbCount;
    a->wifi = msg->wifiCount;
    a->ble = msg->bleCount;
    a->sle = msg->sleCount;
    a->compass = msg->compassCount;
    a->gnss = msg->gnssCount;
    a->range_finder = msg->rangeFinderCount;
    a->pan_tilt = msg->panTiltCount;
    bs_menu_nav_refresh(ctx);
}

static void on_device_status(void * user_ctx, const UiNotificationDeviceStatus * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    /* 协议约定 ROE_S8 < 0 为不变 */
    if(msg->wifi >= 0) ctx->state.wifi_on = (msg->wifi == 1);
    if(msg->bluetooth >= 0) ctx->state.bt_on = (msg->bluetooth == 1);
    if(msg->sle >= 0) ctx->state.sle_on = (msg->sle == 1);
    bs_menu_nav_refresh(ctx);
}

static void detach_self_test_popup(bs_app_ctx_t * ctx)
{
    ui_popup_stack_t * stack = &ctx->views.popup_stack;
    if(ui_popup_stack_top(stack) == &ctx->views.self_test.popup) {
        (void)ui_popup_stack_pop(stack);
    } else if(ui_popup_stack_contains(stack, &ctx->views.self_test.popup)) {
        (void)ui_popup_stack_remove(stack, &ctx->views.self_test.popup);
    }
}

static void on_self_test(void * user_ctx, const UiNotificationPeripheralSelfTestInfo * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        ctx->state.self_test_items[i] = (msg->selfItem[i] < 3U) ? msg->selfItem[i] : 0U;
    }
    bs_self_test_view_apply_states(&ctx->views.self_test, ctx->state.self_test_items);

    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }

    if(msg->selfCheckState != 1U) {
        detach_self_test_popup(ctx);
        ctx->state.self_test_active = true;
        lv_obj_set_hidden(ctx->views.self_test.confirm_btn.root, true);
        if(lv_screen_active() != ctx->views.self_test.screen) {
            lv_screen_load(ctx->views.self_test.screen);
        }
        bs_sync_ui(ctx);
        return;
    }

    bool all_pass = true;
    for(uint32_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
        if(ctx->state.self_test_items[i] != 1U) {
            all_pass = false;
            break;
        }
    }
    if(all_pass) {
        detach_self_test_popup(ctx);
        ctx->state.self_test_active = true;
        lv_obj_set_hidden(ctx->views.self_test.confirm_btn.root, true);
        if(lv_screen_active() != ctx->views.self_test.screen) {
            lv_screen_load(ctx->views.self_test.screen);
        }
        ctx->self_test_timer = lv_timer_create(self_test_auto_pass_cb, 1000U, ctx); lv_timer_set_repeat_count(ctx->self_test_timer, 1);
    } else {
        ctx->state.self_test_active = true;
        lv_obj_set_hidden(ctx->views.self_test.confirm_btn.root, false);
        if(lv_screen_active() != ctx->views.self_test.screen) {
            lv_screen_load(ctx->views.self_test.screen);
        }
        if(!ui_popup_stack_contains(&ctx->views.popup_stack, &ctx->views.self_test.popup)) {
            (void)ui_popup_stack_push(&ctx->views.popup_stack, &ctx->views.self_test.popup);
        }
    }
    bs_sync_ui(ctx);
}

static void on_peripheral_realtime(void * user_ctx, const UiNotificationPeripheralRealTimeInfo * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.sd_percent = (msg->sdPercent > 100U) ? 100U : msg->sdPercent;
    ctx->state.ext_power = (msg->externalPower != 0U);
    ctx->state.battery_percent = (msg->batteryPercent > 100U) ? 100U : msg->batteryPercent;
    ctx->state.sd_avail_gb = msg->sdAvailableGB;
    bs_sync_ui_deferred(ctx);
}

static void on_bad_pixel_threshold(void * user_ctx, const UiNotificationInfraredBadPixelThreshold * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.bad_pixel_min = msg->minValue;
    ctx->state.bad_pixel_threshold = msg->defaultValue;
    ctx->state.bad_pixel_max = msg->maxValue;
    bs_sync_ui_deferred(ctx);
}

static void on_bad_pixel_count(void * user_ctx, const UiNotificationInfraredBadPixelCount * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.bad_pixel_count = msg->badPixelCount;
    bs_sync_ui_deferred(ctx);
}

static void on_hot_pixel_correction(void * user_ctx, const UiNotificationInfraredHotPixelRepairCorrection * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.hot_pixel_correction = msg->value;
    bs_sync_ui_deferred(ctx);
}

static void on_compass_data(void * user_ctx, const UiNotificationCompassData * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.yaw_deg = msg->yaw;
    ctx->state.pitch_deg = msg->pitch;
    ctx->state.roll_deg = msg->roll;
    bs_attitude_update(&ctx->views.attitude, msg->roll, msg->pitch);
    bs_hud_bar_sync(&ctx->views.hud, &ctx->state);
}

static void on_magnetic_declination(void * user_ctx, const UiNotificationInitialMagneticDeclination * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    bs_declination_from_deg(&ctx->state.declination, msg->magneticDeclination, true);
    bs_menu_nav_refresh(ctx);
}

static void on_compass_calibration_score(void * user_ctx, const UiNotificationCompassCalibrationScore * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.compass_calib_score = msg->score;
    ctx->state.compass_calib_total = msg->totalPoints;
    ctx->state.compass_calib_pts = msg->calibratedPoints;
    if(ctx->state.page == BS_PAGE_COMPASS_CAL && ctx->state.compass_calib_step == 1U &&
       !ctx->state.compass_calib_auto_prompted && msg->totalPoints > 0U && msg->calibratedPoints >= msg->totalPoints) {
        ctx->state.compass_calib_auto_prompted = true;
        bs_compass_open_save_modal(ctx);
        return;
    }
    bs_sync_ui_deferred(ctx);
}

static void on_range_finder_status(void * user_ctx, const UiNotificationRangeFinderStatus * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.lrf_power_on = (msg->state != 0U);
    if(!ctx->state.lrf_power_on) {
        ctx->state.lrf_ranging_on = false;
        ctx->state.lrf_target_count = 0U;
        ctx->state.lrf_countdown_s = 0U;
    }
    bs_menu_nav_refresh(ctx);
}

static void on_range_data(void * user_ctx, const UiNotificationRangeData * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.lrf_target_count = msg->targetCount;
    ctx->state.lrf_first_dist = msg->firstDistance;
    ctx->state.lrf_last_dist = msg->lastDistance;
    bs_sync_ui_deferred(ctx);
}

static void on_range_countdown(void * user_ctx, const UiNotificationRangeCountdown * msg)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.lrf_countdown_s = msg->countDown;
    bs_sync_ui_deferred(ctx);
}

/* ---- 响应回调 ---- */
static void on_rsp_get_app_version(void * u, const ui_ipc_version_info_t * info)
{
    if(info != NULL && info->result == 0U) bs_settings_show_app_version((bs_app_ctx_t *)u, info->version);
}

static void on_rsp_get_wifi_info(void * u, const ui_ipc_wifi_info_t * info)
{
    if(info != NULL && info->result == 0U) bs_settings_show_wifi_info((bs_app_ctx_t *)u, info);
}

static void on_rsp_get_user_common(void * u, const UiResponseGetUserCommonConfig * r)
{
    if(r != NULL && r->result == 0U) bs_settings_apply_user_common((bs_app_ctx_t *)u, r);
}

static void on_rsp_get_user_media(void * u, const UiResponseGetUserMediaConfig * r)
{
    if(r != NULL && r->result == 0U) bs_settings_apply_user_media((bs_app_ctx_t *)u, r);
}

static void on_rsp_get_camera_para(void * u, const UiResponseGetVideoInputCameraParameters * r)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)u;
    if(ctx == NULL || r == NULL || r->result != 0U) return;
    if(r->maxExposureTimeUs > 0U && r->maxExposureTimeUs >= r->minExposureTimeUs) {
        bs_state_t * st = &ctx->state;
        st->min_exposure_us = r->minExposureTimeUs;
        st->max_exposure_us = r->maxExposureTimeUs;
        st->exposure_limits_valid = true;
        if(st->exposure_us < st->min_exposure_us) st->exposure_us = st->min_exposure_us;
        if(st->exposure_us > st->max_exposure_us) st->exposure_us = st->max_exposure_us;
        bs_menu_nav_refresh(ctx);
    }
}

static void on_rsp_get_camera_exposure_info(void * u, const UiResponseGetCameraExposureInfo * r)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)u;
    if(ctx == NULL || r == NULL || r->result != 0U) return;
    bs_state_t * st = &ctx->state;

    /* 7.2.10 最小/最大曝光时间 0 为无效，表示保持当前已记录限值不变 */
    uint32_t new_min = (r->minExposureTimeUs != 0U) ? r->minExposureTimeUs : st->min_exposure_us;
    uint32_t new_max = (r->maxExposureTimeUs != 0U) ? r->maxExposureTimeUs : st->max_exposure_us;
    if((r->minExposureTimeUs != 0U || r->maxExposureTimeUs != 0U) &&
       new_max > 0U && new_max >= new_min) {
        st->min_exposure_us = new_min;
        st->max_exposure_us = new_max;
        st->exposure_limits_valid = true;
    }

    st->ae_auto = (r->exposureType != 0U);
    if(st->ae_auto) {
        st->exp_time_auto = true;
        st->isp_dgain_auto = true;
        st->sensor_dgain_auto = true;
        st->sensor_again_auto = true;
    } else {
        st->exp_time_auto = (r->exposureTimeType != 0U);
        st->isp_dgain_auto = (r->ispDigitalGainType != 0U);
        st->sensor_dgain_auto = (r->sensorDigitalGainType != 0U);
        st->sensor_again_auto = (r->sensorAnalogGainType != 0U);
    }

    uint32_t exp_us = r->exposureTimeUs;
    if(st->exposure_limits_valid && st->max_exposure_us >= st->min_exposure_us) {
        if(exp_us < st->min_exposure_us) exp_us = st->min_exposure_us;
        if(exp_us > st->max_exposure_us) exp_us = st->max_exposure_us;
    }
    st->exposure_us = exp_us;
    if(r->ispDigitalGain <= 100U) st->isp_dgain = r->ispDigitalGain;
    if(r->sensorDigitalGain <= 100U) st->sensor_dgain = r->sensorDigitalGain;
    if(r->sensorAnalogGain <= 100U) st->sensor_again = r->sensorAnalogGain;
    bs_menu_nav_refresh(ctx);
}

static void on_rsp_get_ir_para(void * u, const UiResponseGetVideoInputInfraredParameters * r)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)u;
    if(ctx == NULL || r == NULL || r->result != 0U) return;
    if(r->pseudoColorCount > 0U && r->pseudoColorCount <= BS_PSEUDO_COLOR_MAX) {
        ctx->state.pseudo_color_count = r->pseudoColorCount;
    }
}

static void on_rsp_get_ir_mod_para(void * u, const UiResponseGetPeripheralInfraredModuleParameters * r)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)u;
    if(ctx == NULL || r == NULL || r->result != 0U) return;
    ctx->state.ir_cap.manual_nuc = (r->supportsManualNuc != 0U);
    ctx->state.ir_cap.auto_nuc = (r->supportsAutoNuc != 0U);
    ctx->state.ir_cap.two_point_nuc = (r->supportsTwoPointNuc != 0U);
    ctx->state.ir_cap.manual_bp = (r->supportsManualBadPixelRemoval != 0U);
    ctx->state.ir_cap.auto_bp = (r->supportsAutoBadPixelRemoval != 0U);
    ctx->state.ir_cap.hot_pixel = (r->supportsHotPixelRepair != 0U);
    bs_menu_nav_refresh(ctx);
}

static void on_rsp_get_compass_para(void * u, const UiResponseGetPeripheralCompassParameters * r)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)u;
    if(ctx == NULL || r == NULL || r->result != 0U) return;
    ctx->state.compass_cap.manual_cal = (r->supportsManualCalibration != 0U);
    ctx->state.compass_cap.cal_eval = (r->supportsCalibrationEvaluation != 0U);
    ctx->state.compass_cap.sample_count = (r->supportsSampleCountDuringCalibration != 0U);
    bs_menu_nav_refresh(ctx);
}

static void on_rsp_ir_sd_nuc(void * u, const UiResponseInfraredSdNuc * r)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)u;
    if(ctx == NULL || r == NULL) return;
    ctx->state.nuc_status = (r->result == 0U) ? 1U : 2U;
    bs_dialogs_show_toast(
        &ctx->views.dialogs, ui_i18n_text(r->result == 0U ? "toastNucOk" : "toastFailed"), r->result != 0U);
    bs_sync_ui(ctx);
}

static void on_rsp_ret_common(void * u, const UiResponseSetReticleCommonConfig * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_common_config(r);
}
static void on_rsp_ret_style(void * u, const UiResponseWeaponSetReticleStyle * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_set_style(r);
}
static void on_rsp_ret_color(void * u, const UiResponseWeaponSetReticleColor * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_set_color(r);
}
static void on_rsp_ret_luma(void * u, const UiResponseWeaponSetReticleBrightness * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_set_brightness(r);
}
static void on_rsp_ret_save(void * u, const UiResponseWeaponSaveConfig * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_save_config(r);
}
static void on_rsp_ret_mark(void * u, const UiResponseWeaponMarkConfigOperate * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_mark_config_operate(r);
}
static void on_rsp_ret_def_dist(void * u, const UiResponseWeaponSetDefaultShootDistance * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_set_default_distance(r);
}
static void on_rsp_ret_op_dist(void * u, const UiResponseWeaponOperateShootDistance * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_operate_distance(r);
}
static void on_rsp_ret_pos(void * u, const UiResponseWeaponSetShootPosition * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_set_shoot_position(r);
}
static void on_rsp_ret_zero(void * u, const UiResponseWeaponSetShootZero * r)
{
    (void)u;
    (void)bs_reticle_on_rsp_set_shoot_zero(r);
}

static void on_rsp_pb_list(void * u, const ui_ipc_media_list_t * list)
{
    (void)u;
    (void)bs_playback_on_rsp_file_list(list);
}
static void on_rsp_pb_del(void * u, const UiResponseDeleteMediaFile * r)
{
    (void)u;
    (void)bs_playback_on_rsp_delete(r);
}
static void on_rsp_pb_play(void * u, const UiResponsePlayMediaFile * r)
{
    (void)u;
    (void)bs_playback_on_rsp_play(r);
}
static void on_rsp_pb_stop(void * u, const UiResponseStopMediaFilePlay * r)
{
    (void)u;
    (void)bs_playback_on_rsp_stop(r);
}
static void on_rsp_pb_adjacent(void * u, const UiResponsePlayAdjacentMediaFile * r)
{
    (void)u;
    (void)bs_playback_on_rsp_adjacent(r);
}

void bs_ipc_bridge_init(bs_app_ctx_t * ctx)
{
    ui_ipc_handlers_t h;
    memset(&h, 0, sizeof(h));

    h.notify.on_device_init_config = on_device_init_config;
    h.notify.on_resource_path = on_resource_path;
    h.notify.on_key_event = on_key_event;
    h.notify.on_main_menu_operate = on_main_menu_operate;
    h.notify.on_dialog_box_display = on_dialog_box_display;
    h.notify.on_reticle_overall = on_reticle_overall;
    h.notify.on_reticle_info_update = on_reticle_info_update;
    h.notify.on_osd_show_switch = on_osd_show_switch;
    h.notify.on_video_zoom = on_video_zoom;
    h.notify.on_video_freezing = on_video_freezing;
    h.notify.on_observe_mode = on_observe_mode;
    h.notify.on_infrared_pseudo_color = on_infrared_pseudo_color;
    h.notify.on_capture_status = on_capture_status;
    h.notify.on_record_status = on_record_status;
    h.notify.on_media_play_operate = on_media_play_operate;
    h.notify.on_device_ability = on_device_ability;
    h.notify.on_device_status = on_device_status;
    h.notify.on_self_test = on_self_test;
    h.notify.on_peripheral_realtime = on_peripheral_realtime;
    h.notify.on_bad_pixel_threshold = on_bad_pixel_threshold;
    h.notify.on_bad_pixel_count = on_bad_pixel_count;
    h.notify.on_hot_pixel_correction = on_hot_pixel_correction;
    h.notify.on_compass_data = on_compass_data;
    h.notify.on_magnetic_declination = on_magnetic_declination;
    h.notify.on_compass_calibration_score = on_compass_calibration_score;
    h.notify.on_range_finder_status = on_range_finder_status;
    h.notify.on_range_data = on_range_data;
    h.notify.on_range_countdown = on_range_countdown;

    h.response.on_get_app_version = on_rsp_get_app_version;
    h.response.on_get_wifi_info = on_rsp_get_wifi_info;
    h.response.on_get_user_common_config = on_rsp_get_user_common;
    h.response.on_get_user_media_config = on_rsp_get_user_media;
    h.response.on_get_camera_para = on_rsp_get_camera_para;
    h.response.on_get_camera_exposure_info = on_rsp_get_camera_exposure_info;
    h.response.on_get_infrared_para = on_rsp_get_ir_para;
    h.response.on_get_infrared_module_para = on_rsp_get_ir_mod_para;
    h.response.on_get_compass_para = on_rsp_get_compass_para;
    h.response.on_infrared_sd_nuc = on_rsp_ir_sd_nuc;

    h.response.on_set_reticle_common_config = on_rsp_ret_common;
    h.response.on_weapon_set_reticle_style = on_rsp_ret_style;
    h.response.on_weapon_set_reticle_color = on_rsp_ret_color;
    h.response.on_weapon_set_reticle_brightness = on_rsp_ret_luma;
    h.response.on_weapon_save_config = on_rsp_ret_save;
    h.response.on_weapon_mark_config_operate = on_rsp_ret_mark;
    h.response.on_weapon_set_default_shoot_distance = on_rsp_ret_def_dist;
    h.response.on_weapon_operate_shoot_distance = on_rsp_ret_op_dist;
    h.response.on_weapon_set_shoot_position = on_rsp_ret_pos;
    h.response.on_weapon_set_shoot_zero = on_rsp_ret_zero;

    h.response.on_get_media_list = on_rsp_pb_list;
    h.response.on_delete_media = on_rsp_pb_del;
    h.response.on_play_media = on_rsp_pb_play;
    h.response.on_play_adjacent_media = on_rsp_pb_adjacent;
    h.response.on_stop_media_play = on_rsp_pb_stop;

    ui_ipc_register_handlers(&h, ctx);
}

void bs_ipc_bridge_deinit(bs_app_ctx_t * ctx)
{
    if(ctx != NULL && ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    ui_ipc_register_handlers(NULL, NULL);
}

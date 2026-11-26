/*
 * image_isp_ctrl.c —— L1 路由、A07 观察模式、A15 15色伪彩、A08/A25 可见光 ISP、A13 LRF、A14 显示设置。
 */
#include "ui/ipc/client/client.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/menu_schema.h"

#include <limits.h>

static void send_common_unit(const bs_state_t * st)
{
    UiRequestSetUserCommonConfig req;
    req.saveFlag = 1U;
    req.showDateTime = -1;
    req.standbyTimeout = -1;
    req.shutdownTimeout = -1;
    req.distanceUnit = (ROE_S8)st->distance_unit;
    req.batteryLevel = -1;
    (void)ui_ipc_send_set_user_common_config(&req);
}

static void send_common_dt_osd(const bs_state_t * st)
{
    UiRequestSetUserCommonConfig req;
    req.saveFlag = 1U;
    req.showDateTime = st->osd_datetime_on ? 1 : 0;
    req.standbyTimeout = -1;
    req.shutdownTimeout = -1;
    req.distanceUnit = -1;
    req.batteryLevel = -1;
    (void)ui_ipc_send_set_user_common_config(&req);
}

static void send_exposure(const bs_state_t * st)
{
    UiRequestAdjustCameraExposure req;
    req.exposureType = st->ae_auto ? 1U : 0U;
    req.exposureTimeUs = st->exposure_us;
    req.manualIspDigitalGain = (ROE_U8)(st->isp_dgain <= 100U ? st->isp_dgain : UCHAR_MAX);
    req.manualSensorDigitalGain = (ROE_U8)(st->sensor_dgain <= 100U ? st->sensor_dgain : UCHAR_MAX);
    req.manualSensorAnalogGain = (ROE_U8)(st->sensor_again <= 100U ? st->sensor_again : UCHAR_MAX);
    (void)ui_ipc_send_camera_exposure(&req);
}

static void exec_l1(bs_app_ctx_t * ctx, uint16_t cmd_id)
{
    static const bs_menu_page_t k_l1_map[10] = {
        BS_PAGE_OBSERVE,
        BS_PAGE_PSEUDO,
        BS_PAGE_VIS_ISP,
        BS_PAGE_IR_ISP,
        BS_PAGE_RETICLE_L2,
        BS_PAGE_LRF,
        BS_PAGE_COMPASS,
        BS_PAGE_PLAYBACK,
        BS_PAGE_DISPLAY,
        BS_PAGE_SYSTEM,
    };
    if(cmd_id < 10U) {
        bs_menu_nav_open_page(ctx, k_l1_map[cmd_id]);
    }
}

static void exec_observe(bs_state_t * st, uint16_t cmd_id, bool is_step, int delta)
{
    if(cmd_id == 0U && is_step) {
        st->main_mode = (uint8_t)bs_state_step_int((int)st->main_mode, delta, 0, 2, true);
        UiRequestSwitchMainObserveMode req = { st->main_mode };
        (void)ui_ipc_send_observe_mode(&req);
    } else if(cmd_id == 1U && !is_step) {
        st->pip_on = !st->pip_on;
        UiRequestAdjustPipSwitch req = { st->pip_on ? 1U : 0U };
        (void)ui_ipc_send_pip_switch(&req);
    } else if(cmd_id == 2U && is_step) {
        st->pip_mode = (uint8_t)((st->pip_mode == 0U) ? 1U : 0U);
        UiRequestSwitchPipObserveMode req = { st->pip_mode };
        (void)ui_ipc_send_pip_observe_mode(&req);
    } else if(cmd_id == 3U && !is_step) {
        st->recognition_on = !st->recognition_on;
        UiRequestAdjustRecognitionSwitch req = { st->recognition_on ? 1U : 0U };
        (void)ui_ipc_send_recognition_switch(&req);
    } else if(cmd_id == 4U && is_step) {
        UiRequestAdjustVideoZoom req = { (delta > 0) ? 1U : 0U };
        (void)ui_ipc_send_video_zoom(&req);
    }
}

static void exec_pseudo(bs_state_t * st, uint16_t cmd_id, bool is_step, int delta)
{
    uint8_t cnt = st->pseudo_color_count;
    if(cnt == 0U || cnt > BS_PSEUDO_COLOR_MAX) cnt = BS_PSEUDO_COLOR_MAX;
    if(is_step) {
        st->pseudo_color = (uint8_t)bs_state_step_int((int)st->pseudo_color, delta, 0, (int)cnt - 1, true);
    } else if(cmd_id < cnt) {
        st->pseudo_color = (uint8_t)cmd_id;
    }
    UiRequestAdjustInfraredPseudoColor req = { st->pseudo_color };
    (void)ui_ipc_send_infrared_pseudo_color(&req);
}

static void exec_vis_isp(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U && is_step) {
        st->vis_day_night = (uint8_t)((st->vis_day_night == 0U) ? 1U : 0U);
        UiRequestAdjustDayNight req = { st->vis_day_night };
        (void)ui_ipc_send_day_night(&req);
    } else if(cmd_id == 1U && is_step) {
        st->vis_brightness = (uint8_t)bs_state_step_int((int)st->vis_brightness, delta * 5, 0, 100, false);
        UiRequestAdjustCameraBrightness req = { st->vis_brightness };
        (void)ui_ipc_send_camera_brightness(&req);
    } else if(cmd_id == 2U && is_step) {
        st->vis_contrast = (uint8_t)bs_state_step_int((int)st->vis_contrast, delta * 5, 0, 100, false);
        UiRequestAdjustCameraContrast req = { st->vis_contrast };
        (void)ui_ipc_send_camera_contrast(&req);
    } else if(cmd_id == 3U && is_step) {
        st->vis_saturation = (uint8_t)bs_state_step_int((int)st->vis_saturation, delta * 5, 0, 100, false);
        UiRequestAdjustCameraSaturation req = { st->vis_saturation };
        (void)ui_ipc_send_camera_saturation(&req);
    } else if(cmd_id == 4U && is_step) {
        st->vis_hue = (uint8_t)bs_state_step_int((int)st->vis_hue, delta * 5, 0, 100, false);
        UiRequestAdjustCameraHue req = { st->vis_hue };
        (void)ui_ipc_send_camera_hue(&req);
    } else if(cmd_id == 5U && !is_step) {
        st->fog_on = !st->fog_on;
        UiRequestAdjustFogSwitch req = { st->fog_on ? 1U : 0U };
        (void)ui_ipc_send_fog_switch(&req);
    } else if(cmd_id == 6U && is_step) {
        st->fog_intensity = (uint8_t)bs_state_step_int((int)st->fog_intensity, delta * 5, 0, 100, false);
        UiRequestAdjustFogIntensity req = { st->fog_intensity };
        (void)ui_ipc_send_fog_intensity(&req);
    } else if(cmd_id == 7U && !is_step) {
        bs_menu_nav_open_page(ctx, BS_PAGE_VIS_EXP);
        (void)ui_ipc_send_get_video_input_camera_parameters();
    }
}

static void exec_vis_exp(bs_state_t * st, uint16_t cmd_id, bool is_step, int delta)
{
    if(cmd_id == 0U && !is_step) {
        st->ae_auto = !st->ae_auto;
        send_exposure(st);
    } else if(cmd_id == 1U && is_step) {
        int32_t min_u = (int32_t)st->min_exposure_us;
        int32_t max_u = (int32_t)(st->max_exposure_us > (uint32_t)min_u ? st->max_exposure_us : 33000U);
        int32_t step = (max_u - min_u) / 20;
        if(step < 100) step = 100;
        st->ae_auto = false;
        st->exposure_us = (uint32_t)bs_state_step_int((int)st->exposure_us, delta * step, min_u, max_u, false);
        send_exposure(st);
    } else if(cmd_id == 2U && is_step) {
        st->ae_auto = false;
        st->isp_dgain = (uint8_t)bs_state_step_int((int)st->isp_dgain, delta * 5, 0, 100, false);
        send_exposure(st);
    } else if(cmd_id == 3U && is_step) {
        st->ae_auto = false;
        st->sensor_dgain = (uint8_t)bs_state_step_int((int)st->sensor_dgain, delta * 5, 0, 100, false);
        send_exposure(st);
    } else if(cmd_id == 4U && is_step) {
        st->ae_auto = false;
        st->sensor_again = (uint8_t)bs_state_step_int((int)st->sensor_again, delta * 5, 0, 100, false);
        send_exposure(st);
    }
}

static void exec_lrf(bs_state_t * st, uint16_t cmd_id, bool is_step, int delta)
{
    static const int8_t k_durs[5] = { 0, 10, 30, 60, -1 };
    if(cmd_id == 0U && !is_step) {
        st->lrf_power_on = !st->lrf_power_on;
        UiRequestRangeFinderOperate req = { st->lrf_power_on ? 1 : 0, -1 };
        (void)ui_ipc_send_range_finder_operate(&req);
    } else if(cmd_id == 1U && !is_step) {
        st->lrf_ranging_on = !st->lrf_ranging_on;
        UiRequestRangeFinderOperate req = { -1, st->lrf_ranging_on ? 1 : 0 };
        (void)ui_ipc_send_range_finder_operate(&req);
    } else if(cmd_id == 2U && is_step) {
        st->lrf_freq = (uint8_t)((st->lrf_freq == 0U) ? 1U : 0U);
        UiRequestAdjustRangeFrequency req = { st->lrf_freq };
        (void)ui_ipc_send_range_frequency(&req);
    } else if(cmd_id == 3U && is_step) {
        int cur = 0;
        for(int i = 0; i < 5; i++) {
            if(k_durs[i] == st->lrf_duration) { cur = i; break; }
        }
        cur = bs_state_step_int(cur, delta, 0, 4, true);
        st->lrf_duration = k_durs[cur];
        UiRequestAdjustRangeDuration req = { st->lrf_duration };
        (void)ui_ipc_send_adjust_range_duration(&req);
    } else if(cmd_id == 4U && is_step) {
        st->distance_unit = (uint8_t)((st->distance_unit == 0U) ? 1U : 0U);
        send_common_unit(st);
    }
}

static void exec_display(bs_state_t * st, uint16_t cmd_id, bool is_step, int delta)
{
    if(cmd_id == 0U && !is_step) {
        st->pip_on = !st->pip_on;
        UiRequestAdjustPipSwitch req = { st->pip_on ? 1U : 0U };
        (void)ui_ipc_send_pip_switch(&req);
    } else if(cmd_id == 1U && !is_step) {
        st->extend_on = !st->extend_on;
        UiRequestAdjustExtendDisplaySwitch req = { st->extend_on ? 1U : 0U };
        (void)ui_ipc_send_extend_display_switch(&req);
    } else if(cmd_id == 2U && is_step) {
        st->main_brightness = (uint8_t)bs_state_step_int((int)st->main_brightness, delta * 5, 0, 100, false);
        UiRequestAdjustMainDisplayBrightness req = { st->main_brightness };
        (void)ui_ipc_send_main_display_brightness(&req);
    } else if(cmd_id == 3U && is_step) {
        st->main_contrast = (uint8_t)bs_state_step_int((int)st->main_contrast, delta * 5, 0, 100, false);
        UiRequestAdjustMainDisplayContrast req = { st->main_contrast };
        (void)ui_ipc_send_main_display_contrast(&req);
    } else if(cmd_id == 4U && is_step) {
        st->pip_mode = (uint8_t)((st->pip_mode == 0U) ? 1U : 0U);
        UiRequestSwitchPipObserveMode req = { st->pip_mode };
        (void)ui_ipc_send_pip_observe_mode(&req);
    } else if(cmd_id == 5U && !is_step) {
        st->freeze_on = !st->freeze_on;
        UiRequestFreezeVideoInput req = { st->freeze_on ? 1U : 0U };
        (void)ui_ipc_send_freeze_video_input(&req);
    } else if(cmd_id == 6U && !is_step) {
        st->osd_datetime_on = !st->osd_datetime_on;
        send_common_dt_osd(st);
    } else if(cmd_id == 7U && is_step) {
        UiRequestAdjustVideoZoom req = { (delta > 0) ? 1U : 0U };
        (void)ui_ipc_send_video_zoom(&req);
    }
}

void bs_isp_lrf_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id, bool is_step, int delta)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;
    switch(page) {
        case BS_PAGE_L1:      exec_l1(ctx, cmd_id); break;
        case BS_PAGE_OBSERVE: exec_observe(st, cmd_id, is_step, delta); break;
        case BS_PAGE_PSEUDO:  exec_pseudo(st, cmd_id, is_step, delta); break;
        case BS_PAGE_VIS_ISP: exec_vis_isp(ctx, cmd_id, is_step, delta); break;
        case BS_PAGE_VIS_EXP: exec_vis_exp(st, cmd_id, is_step, delta); break;
        case BS_PAGE_LRF:     exec_lrf(st, cmd_id, is_step, delta); break;
        case BS_PAGE_DISPLAY: exec_display(st, cmd_id, is_step, delta); break;
        default: break;
    }
}

void bs_image_isp_ctrl_bind(bs_app_ctx_t * ctx)
{
    (void)ctx;
}

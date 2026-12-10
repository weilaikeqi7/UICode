/*
 * image_isp_ctrl.c —— L1 路由、A07 观察模式、A15 15色伪彩、A08/A25 可见光 ISP、A13 LRF、A14 显示设置。
 */
#include "ui/ipc/client/client.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/menu_schema.h"

#include <limits.h>

static void send_common_dt_osd(const bs_state_t * st)
{
    UiRequestSetUserCommonConfig req;
    req.saveFlag = 0U;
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
    if(st->ae_auto) {
        req.exposureType = 1U;
        req.exposureTimeUs = UINT32_MAX; /* 协议 -1：自动 */
        req.manualIspDigitalGain = UCHAR_MAX;
        req.manualSensorDigitalGain = UCHAR_MAX;
        req.manualSensorAnalogGain = UCHAR_MAX;
    } else {
        req.exposureType = 0U;
        req.exposureTimeUs = st->exp_time_auto ? UINT32_MAX : st->exposure_us; /* 9341 协议：微秒 */
        req.manualIspDigitalGain = st->isp_dgain_auto ? UCHAR_MAX : st->isp_dgain;
        req.manualSensorDigitalGain = st->sensor_dgain_auto ? UCHAR_MAX : st->sensor_dgain;
        req.manualSensorAnalogGain = st->sensor_again_auto ? UCHAR_MAX : st->sensor_again;
    }
    (void)ui_ipc_send_camera_exposure(&req);
}

static void exec_l1(bs_app_ctx_t * ctx, uint16_t cmd_id)
{
    /* 与功能清单/Figma A02 一致的 L1 顺序；能力裁剪只改变行位置，不改变 cmd_id。
     * cmd 10 = 05 拍照与录像（插在 04 罗盘与分划板之间，排在 idx 4）。 */
    static const bs_menu_page_t k_l1_map[11] = {
        BS_PAGE_OBSERVE,
        BS_PAGE_VIS_ISP,
        BS_PAGE_IR_ISP,
        BS_PAGE_COMPASS,
        BS_PAGE_RETICLE_L2,
        BS_PAGE_SYSTEM,
        BS_PAGE_PSEUDO,
        BS_PAGE_PLAYBACK,
        BS_PAGE_LRF,
        BS_PAGE_DISPLAY,
        BS_PAGE_CAPTURE,
    };
    if(cmd_id < 11U) {
        bs_menu_nav_open_page(ctx, k_l1_map[cmd_id]);
    }
}

static void exec_observe(bs_state_t * st, uint16_t cmd_id, bool is_step, int delta)
{
    if(cmd_id == 0U && is_step) {
        st->vis_day_night = (uint8_t)((st->vis_day_night == 0U) ? 1U : 0U);
        UiRequestAdjustDayNight req = { st->vis_day_night };
        (void)ui_ipc_send_day_night(&req);
    } else if(cmd_id == 1U && is_step) {
        st->main_mode = (uint8_t)bs_state_step_int((int)st->main_mode, delta, 0, 2, true);
        UiRequestSwitchMainObserveMode req = { st->main_mode };
        (void)ui_ipc_send_observe_mode(&req);
    } else if(cmd_id == 2U && !is_step) {
        st->recognition_on = !st->recognition_on;
        UiRequestAdjustRecognitionSwitch req = { st->recognition_on ? 1U : 0U };
        (void)ui_ipc_send_recognition_switch(&req);
    }
}

static void exec_pseudo(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta,
                        bool is_lock_enter, bool is_cancel)
{
    (void)cmd_id;
    bs_state_t * st = &ctx->state;
    uint8_t cnt = st->pseudo_color_count;
    if(cnt == 0U || cnt > BS_PSEUDO_COLOR_MAX) cnt = BS_PSEUDO_COLOR_MAX;

    if(is_lock_enter) {
        ctx->snap_u = st->pseudo_color;
        return;
    }
    if(is_cancel) {
        if(ctx->snap_u < BS_PSEUDO_COLOR_MAX) st->pseudo_color = (uint8_t)ctx->snap_u;
        UiRequestAdjustInfraredPseudoColor req = { st->pseudo_color };
        (void)ui_ipc_send_infrared_pseudo_color(&req);
        return;
    }
    if(is_step) {
        st->pseudo_color = (uint8_t)bs_state_step_int((int)st->pseudo_color, delta, 0, (int)cnt - 1, true);
        UiRequestAdjustInfraredPseudoColor req = { st->pseudo_color };
        (void)ui_ipc_send_infrared_pseudo_color(&req);
    }
}

static void exec_vis_isp(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    bs_state_t * st = &ctx->state;
    if(cmd_id == 0U && is_step) {
        st->vis_brightness = (uint8_t)bs_state_step_int((int)st->vis_brightness, delta, 0, 10, false);
        UiRequestAdjustCameraBrightness req = { (uint8_t)(st->vis_brightness * 10U) };
        (void)ui_ipc_send_camera_brightness(&req);
    } else if(cmd_id == 1U && is_step) {
        st->vis_contrast = (uint8_t)bs_state_step_int((int)st->vis_contrast, delta, 0, 10, false);
        UiRequestAdjustCameraContrast req = { (uint8_t)(st->vis_contrast * 10U) };
        (void)ui_ipc_send_camera_contrast(&req);
    } else if(cmd_id == 2U && !is_step) {
        st->fog_on = !st->fog_on;
        UiRequestAdjustFogSwitch req = { st->fog_on ? 1U : 0U };
        (void)ui_ipc_send_fog_switch(&req);
    } else if(cmd_id == 3U && is_step) {
        st->fog_intensity = (uint8_t)bs_state_step_int((int)st->fog_intensity, delta, 0, 10, false);
        UiRequestAdjustFogIntensity req = { (uint8_t)(st->fog_intensity * 10U) };
        (void)ui_ipc_send_fog_intensity(&req);
    } else if(cmd_id == 4U && is_step) {
        st->vis_saturation = (uint8_t)bs_state_step_int((int)st->vis_saturation, delta, 0, 10, false);
        UiRequestAdjustCameraSaturation req = { (uint8_t)(st->vis_saturation * 10U) };
        (void)ui_ipc_send_camera_saturation(&req);
    } else if(cmd_id == 5U && is_step) {
        st->vis_hue = (uint8_t)bs_state_step_int((int)st->vis_hue, delta, 0, 10, false);
        UiRequestAdjustCameraHue req = { (uint8_t)(st->vis_hue * 10U) };
        (void)ui_ipc_send_camera_hue(&req);
    } else if(cmd_id == 6U && !is_step) {
        bs_menu_nav_open_page(ctx, BS_PAGE_VIS_EXP);
        (void)ui_ipc_send_get_camera_exposure_info();
    } else if(cmd_id == 7U && is_step) {
        st->vis_enhance_auto = !st->vis_enhance_auto;
        UiRequestAdjustCameraImageEnhance req = {
            st->vis_enhance_auto ? 1U : 0U,
            (uint8_t)(st->vis_enhance_strength * 10U),
        };
        (void)ui_ipc_send_camera_image_enhance(&req);
    } else if(cmd_id == 8U && is_step) {
        st->vis_enhance_auto = false;
        st->vis_enhance_strength = (uint8_t)bs_state_step_int((int)st->vis_enhance_strength, delta, 0, 10, false);
        UiRequestAdjustCameraImageEnhance req = {
            0U,
            (uint8_t)(st->vis_enhance_strength * 10U),
        };
        (void)ui_ipc_send_camera_image_enhance(&req);
    }
}

static void exec_vis_exp(bs_state_t * st, uint16_t cmd_id, bool is_step, int delta)
{
    if(cmd_id == 0U && !is_step) {
        st->ae_auto = !st->ae_auto;
        /* 切换总模式时 4 项初始均置自动（切手动后由用户按需关闭单项自动展开调节） */
        st->exp_time_auto = true;
        st->isp_dgain_auto = true;
        st->sensor_dgain_auto = true;
        st->sensor_again_auto = true;
        send_exposure(st);
    } else if(cmd_id == 10U && !is_step) {
        if(!st->ae_auto) {
            st->exp_time_auto = !st->exp_time_auto;
            if(!st->exp_time_auto && st->exposure_limits_valid && st->max_exposure_us >= st->min_exposure_us) {
                if(st->exposure_us < st->min_exposure_us) st->exposure_us = st->min_exposure_us;
                if(st->exposure_us > st->max_exposure_us) st->exposure_us = st->max_exposure_us;
            }
            send_exposure(st);
        }
    } else if(cmd_id == 11U && !is_step) {
        if(!st->ae_auto) {
            st->isp_dgain_auto = !st->isp_dgain_auto;
            send_exposure(st);
        }
    } else if(cmd_id == 12U && !is_step) {
        if(!st->ae_auto) {
            st->sensor_dgain_auto = !st->sensor_dgain_auto;
            send_exposure(st);
        }
    } else if(cmd_id == 13U && !is_step) {
        if(!st->ae_auto) {
            st->sensor_again_auto = !st->sensor_again_auto;
            send_exposure(st);
        }
    } else if(cmd_id == 1U && is_step) {
        uint32_t min_u = st->min_exposure_us;
        uint32_t max_u = (st->max_exposure_us > 0U && st->max_exposure_us >= min_u)
                             ? st->max_exposure_us
                             : 33000U;
        st->ae_auto = false;
        st->exp_time_auto = false;
        st->exposure_us = bs_state_step_exposure_us(st->exposure_us, delta, min_u, max_u);
        send_exposure(st);
    } else if(cmd_id == 2U && is_step) {
        st->ae_auto = false;
        st->isp_dgain_auto = false;
        st->isp_dgain = (uint8_t)bs_state_step_int((int)st->isp_dgain, delta, 0, 100, false);
        send_exposure(st);
    } else if(cmd_id == 3U && is_step) {
        st->ae_auto = false;
        st->sensor_dgain_auto = false;
        st->sensor_dgain = (uint8_t)bs_state_step_int((int)st->sensor_dgain, delta, 0, 100, false);
        send_exposure(st);
    } else if(cmd_id == 4U && is_step) {
        st->ae_auto = false;
        st->sensor_again_auto = false;
        st->sensor_again = (uint8_t)bs_state_step_int((int)st->sensor_again, delta, 0, 100, false);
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
    } else if(cmd_id == 1U && is_step) {
        st->lrf_freq = (uint8_t)((st->lrf_freq == 0U) ? 1U : 0U);
        UiRequestAdjustRangeFrequency req = { st->lrf_freq };
        (void)ui_ipc_send_range_frequency(&req);
    } else if(cmd_id == 2U && is_step) {
        int cur = 0;
        for(int i = 0; i < 5; i++) {
            if(k_durs[i] == st->lrf_duration) { cur = i; break; }
        }
        cur = bs_state_step_int(cur, delta, 0, 4, true);
        st->lrf_duration = k_durs[cur];
        UiRequestAdjustRangeDuration req = { st->lrf_duration };
        (void)ui_ipc_send_adjust_range_duration(&req);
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
        st->main_brightness = (uint8_t)bs_state_step_int((int)st->main_brightness, delta, 0, 10, false);
        UiRequestAdjustMainDisplayBrightness req = { (uint8_t)(st->main_brightness * 10U) };
        (void)ui_ipc_send_main_display_brightness(&req);
    } else if(cmd_id == 3U && is_step) {
        st->main_contrast = (uint8_t)bs_state_step_int((int)st->main_contrast, delta, 0, 10, false);
        UiRequestAdjustMainDisplayContrast req = { (uint8_t)(st->main_contrast * 10U) };
        (void)ui_ipc_send_main_display_contrast(&req);
    } else if(cmd_id == 4U && is_step) {
        st->pip_mode = (uint8_t)bs_state_step_int((int)st->pip_mode, delta, 0, 2, true);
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
    } else if(cmd_id == 8U && !is_step) {
        st->tilt_on = !st->tilt_on;
    }
}

void bs_isp_lrf_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                     bool is_step, int delta, bool is_lock_enter, bool is_cancel)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;
    switch(page) {
        case BS_PAGE_L1:      exec_l1(ctx, cmd_id); break;
        case BS_PAGE_OBSERVE: exec_observe(st, cmd_id, is_step, delta); break;
        case BS_PAGE_PSEUDO:  exec_pseudo(ctx, cmd_id, is_step, delta, is_lock_enter, is_cancel); break;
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

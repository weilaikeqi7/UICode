/*
 * bs_state.c —— BS7535 纯业务状态初始化与数据工具函数。
 */
#include "ui/products/bs7535/state/bs_state.h"

#include <math.h>
#include <string.h>

void bs_declination_from_deg(bs_declination_state_t * dec, float deg, bool update_committed)
{
    if(dec == NULL) return;
    if(deg > 180.0f) deg = 180.0f;
    if(deg < -180.0f) deg = -180.0f;

    int32_t cdeg = (int32_t)lroundf(deg * 100.0f);
    if(cdeg > 18000) cdeg = 18000;
    if(cdeg < -18000) cdeg = -18000;

    float norm = (cdeg == 0) ? 0.0f : ((float)cdeg / 100.0f);
    if(update_committed) dec->committed_deg = norm;
    dec->editing_deg = norm;

    int32_t abs_c = (cdeg < 0) ? -cdeg : cdeg;
    dec->sign = (cdeg < 0) ? '-' : '+';
    dec->hundreds = (int)((abs_c / 10000) % 10);
    dec->tens = (int)((abs_c / 1000) % 10);
    dec->ones = (int)((abs_c / 100) % 10);
    dec->tenths = (int)((abs_c / 10) % 10);
    dec->hundredths = (int)(abs_c % 10);
}

float bs_declination_to_deg(const bs_declination_state_t * dec)
{
    if(dec == NULL) return 0.0f;
    float mag = (float)(dec->hundreds * 100 + dec->tens * 10 + dec->ones) +
                (float)(dec->tenths * 10 + dec->hundredths) / 100.0f;
    if(mag > 180.0f) mag = 180.0f;
    if(mag == 0.0f) return 0.0f;
    return (dec->sign == '-') ? -mag : mag;
}

void bs_state_init(bs_state_t * st, const ui_app_args_t * args)
{
    if(st == NULL) return;
    memset(st, 0, sizeof(*st));
    if(args != NULL) st->args = *args;

    /* BS7535 硬件能力默认：双光 + LRF + 罗盘 + Wi-Fi/BT/SLE，无 GNSS/云台/低照度 */
    st->ability.camera = 1U;
    st->ability.infrared = 1U;
    st->ability.mcf = 1U;
    st->ability.main_display = 1U;
    st->ability.extend_display = 1U;
    st->ability.audio_in = 1U;
    st->ability.wifi = 1U;
    st->ability.ble = 1U;
    st->ability.sle = 1U;
    st->ability.compass = 1U;
    st->ability.range_finder = 1U;

    /* HM-TM36：支持手动单点 NUC 与手动去坏点；不支持两点 NUC、自动坏点、热像素修复。 */
    st->ir_cap.manual_nuc = true;
    st->ir_cap.auto_nuc = false;
    st->ir_cap.two_point_nuc = false;
    st->ir_cap.manual_bp = true;
    st->ir_cap.auto_bp = false;
    st->ir_cap.hot_pixel = false;

    st->compass_cap.manual_cal = true;
    st->compass_cap.cal_eval = true;
    st->compass_cap.sample_count = true;

    /* 默认观察与显示 */
    st->main_mode = 2U; /* 默认双光融合 */
    st->pip_mode = 1U;  /* 画中画默认红外 */
    st->main_brightness = 8U;
    st->main_contrast = 5U;
    st->zoom_value = 1.0f;
    st->zoom_precision = 1U;

    /* 可见光 ISP */
    st->vis_brightness = 5U;
    st->vis_contrast = 5U;
    st->vis_saturation = 5U;
    st->vis_hue = 5U;
    st->fog_intensity = 4U;
    st->vis_enhance_auto = true;
    st->vis_enhance_strength = 5U;
    st->ae_auto = true;
    st->exp_time_auto = true;
    st->isp_dgain_auto = true;
    st->sensor_dgain_auto = true;
    st->sensor_again_auto = true;
    st->exposure_us = 10000U;
    st->min_exposure_us = 100U;
    st->max_exposure_us = 33000U;
    st->isp_dgain = 20U;
    st->sensor_dgain = 20U;
    st->sensor_again = 20U;

    /* 红外 ISP */
    st->pseudo_color = 0U;
    st->pseudo_color_count = BS_PSEUDO_COLOR_MAX;
    st->ir_brightness = 5U;
    st->ir_contrast = 5U;
    st->ir_enhance = 5U;
    st->nuc_mode = 1U; /* 背景校正 */
    st->bad_pixel_min = 0U;
    st->bad_pixel_threshold = 0U;
    st->bad_pixel_max = 100U;

    /* 测距与罗盘 */
    st->lrf_duration = 10; /* IPC 分钟 */
    st->compass_on = true;
    st->tilt_on = true;
    st->compass_calib_total = 24U;
    bs_declination_from_deg(&st->declination, 0.0f, true);

    /* 系统与外设默认 */
    st->osd_all_on = true;
    st->osd_datetime_on = true;
    st->status_bar_on = true;
    st->standby_sec = 300;
    st->shutdown_sec = 0;
    st->battery_display_mode = 1U;
    st->record_sec = -1;
#if defined(_WIN32) || defined(_WIN64)
    /* 仅模拟器填演示值；真机在首帧外设通知前显示 0（未知），避免误导用户 */
    st->battery_percent = 86U;
    st->sd_percent = 62U;
    st->sd_avail_gb = 30.1f;
#else
    st->battery_percent = 0U;
    st->sd_percent = 0U;
    st->sd_avail_gb = 0.0f;
#endif

    /* 默认日期时间 */
    st->now.year = 2026;
    st->now.month = 11;
    st->now.day = 16;
    st->now.hour = 18;
    st->now.minute = 20;
    st->now.second = 0;
    st->edit_dt = st->now;

    /* 分划板默认模型 */
    st->reticle.gun_count = 6U;
    st->reticle.style_count = 6U;
    st->reticle.color_count = 5U;
    st->reticle.visible = true;
    st->reticle.manual_luma = 6U;
    st->reticle.pending_mark_op = 0xFFU;
    st->reticle.pending_dist_op = 0xFFU;
    st->reticle.pending_zero_op = 0xFFU;
    for(uint8_t g = 0; g < BS_RETICLE_GUN_COUNT; g++) {
        bs_reticle_gun_t * gun = &st->reticle.guns[g];
        gun->style = 1U;
        gun->color = 4U; /* 默认绿 */
        gun->default_idx = 0U;
        gun->count = 1U;
        gun->items[0].tag_idx = 0U;
        gun->items[0].dist = 300U;
    }

    /* 方案 5A：回放唯一真源 4x2 纯缩略图网格，每页 8 条 */
    ui_media_state_init(&st->playback, BS_PB_PAGE_SIZE_VAL);

    st->self_test_active = (st->args.self_pass_index == 1);
    st->page = BS_PAGE_LIVE;
}

bs_reticle_gun_t * bs_reticle_cur_gun(bs_reticle_state_t * r)
{
    if(r == NULL) return NULL;
    uint8_t idx = (r->cur_gun < BS_RETICLE_GUN_COUNT) ? r->cur_gun : 0U;
    return &r->guns[idx];
}

const bs_reticle_gun_t * bs_reticle_cur_gun_const(const bs_reticle_state_t * r)
{
    if(r == NULL) return NULL;
    uint8_t idx = (r->cur_gun < BS_RETICLE_GUN_COUNT) ? r->cur_gun : 0U;
    return &r->guns[idx];
}

bs_reticle_dist_t * bs_reticle_find_dist(bs_reticle_gun_t * gun, uint8_t tag_idx)
{
    if(gun == NULL) return NULL;
    for(uint8_t i = 0; i < gun->count && i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
        if(gun->items[i].tag_idx == tag_idx) return &gun->items[i];
    }
    return NULL;
}

int bs_state_step_int(int cur, int delta, int min_v, int max_v, bool wrap)
{
    if(max_v < min_v) return cur;
    int next = cur + delta;
    if(wrap) {
        int span = max_v - min_v + 1;
        while(next < min_v) next += span;
        while(next > max_v) next -= span;
        return next;
    }
    if(next < min_v) return min_v;
    if(next > max_v) return max_v;
    return next;
}

uint32_t bs_state_step_exposure_us(uint32_t cur_us, int delta, uint32_t min_us, uint32_t max_us)
{
    if(max_us < min_us) {
        uint32_t tmp = min_us;
        min_us = max_us;
        max_us = tmp;
    }
    if(cur_us < min_us) cur_us = min_us;
    if(cur_us > max_us) cur_us = max_us;
    if(delta == 0) return cur_us;

    int steps = (delta > 0) ? delta : -delta;
    bool inc = (delta > 0);
    for(int i = 0; i < steps; i++) {
        uint32_t cur_ms = cur_us / 1000U;
        int64_t next_ms;
        if(inc) {
            uint32_t step_ms = (cur_ms < 10U) ? 1U : ((cur_ms < 100U) ? 5U : 50U);
            next_ms = (int64_t)cur_ms + (int64_t)step_ms;
            if(cur_ms < 100U && next_ms > 100) next_ms = 100;
        } else {
            uint32_t step_ms = (cur_ms <= 10U) ? 1U : ((cur_ms <= 100U) ? 5U : 50U);
            next_ms = (int64_t)cur_ms - (int64_t)step_ms;
            if(cur_ms > 100U && next_ms < 100) next_ms = 100;
            else if(cur_ms > 10U && next_ms < 10) next_ms = 10;
            if(next_ms < 0) next_ms = 0;
        }
        uint64_t next_us = (uint64_t)next_ms * 1000ULL;
        if(next_us < (uint64_t)min_us) next_us = (uint64_t)min_us;
        if(next_us > (uint64_t)max_us) next_us = (uint64_t)max_us;
        cur_us = (uint32_t)next_us;
    }
    return cur_us;
}

const char * bs_pseudo_color_key(uint8_t mode)
{
    static const char * const k_keys[BS_PSEUDO_COLOR_MAX] = {
        "pseudo0", "pseudo1", "pseudo2", "pseudo3", "pseudo4",
        "pseudo5", "pseudo6", "pseudo7", "pseudo8", "pseudo9",
        "pseudo10", "pseudo11", "pseudo12", "pseudo13", "pseudo14",
    };
    return (mode < BS_PSEUDO_COLOR_MAX) ? k_keys[mode] : k_keys[0];
}

const char * bs_nuc_mode_key(uint8_t mode)
{
    if(mode == 3U) return "nucVignette";
    if(mode == 1U) return "nucBackground";
    return "nucShutter";
}

uint8_t bs_nuc_mode_step(uint8_t mode, int delta)
{
    static const uint8_t k_modes[3] = { 0U, 1U, 3U };
    uint8_t idx = 0U;
    for(uint8_t i = 0U; i < 3U; i++) {
        if(k_modes[i] == mode) idx = i;
    }
    return k_modes[(uint8_t)bs_state_step_int((int)idx, delta, 0, 2, true)];
}

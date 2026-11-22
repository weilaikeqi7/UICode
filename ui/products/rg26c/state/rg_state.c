/*
 * RG26C 产品层——全局状态初始化与纯数据换算工具。
 * 本文件不触碰 LVGL 对象：只做默认值填充、顶层功能域裁剪、
 * 路径拼接与角度/坐标格式化，供 views/ 与 features/ 共用。
 */
#include "ui/products/rg26c/state/rg_state.h"
#include "ui/base/log.h"
#include "ui/products/rg26c/views/layout_metrics.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 初始化全部业务默认值（与老工程出厂态一致）。
 * args 为空时回退到 1024x768 全屏 + 中文 + 缩略图回放视图。 */
void rg_state_init(rg_state_t * st, const ui_app_args_t * args)
{
    if(st == NULL) return;
    memset(st, 0, sizeof(*st));

    if(args != NULL) {
        st->args = *args;
    } else {
        st->args.language_index = 0;
        st->args.canvas_w = RG_DEFAULT_W;
        st->args.canvas_h = RG_DEFAULT_H;
        st->args.playback_view = UI_PLAYBACK_VIEW_THUMBNAIL;
    }

    st->canvas_w = (st->args.canvas_w > 0) ? st->args.canvas_w : RG_DEFAULT_W;
    st->canvas_h = (st->args.canvas_h > 0) ? st->args.canvas_h : RG_DEFAULT_H;
    st->framed_mode = (st->canvas_w == RG_FRAMED_CANVAS_W && st->canvas_h == RG_FRAMED_CANVAS_H);
    /* 带边条形态底部 48px 被硬件状态横条占用，内容区相应缩短 */
    st->content_h = st->framed_mode ? (st->canvas_h - RG_FRAME_BOTTOM_H) : st->canvas_h;

    ui_clock_now(&st->now);
    st->edit_dt = st->now;

    /* 默认外设全开（可由 MSG_4_NOTIFY_DEVICE_ABILITY 或 --no-gnss / --no-compass 裁剪） */
    /* 硬件上 GNSS 与罗盘同模组，故 --no-compass 同时关闭 GNSS */
    st->has_mcf     = true;
    st->has_gnss    = !st->args.sim_no_gnss && !st->args.sim_no_compass;
    st->has_compass = !st->args.sim_no_compass;
    st->has_pantilt = true;

    /* 1. 图像模式默认状态 */
    st->day_night_idx     = 0U; /* 白天 */
    st->fusion_mode_idx   = 0U; /* 可见光 */
    st->fusion_mode_count = 3U;
    st->detect_sw_idx     = 1U; /* 关 */

    /* 2. 可见光参数默认状态 */
    st->vis_brightness   = 4;
    st->vis_contrast     = 4;
    st->vis_fog_sw_idx   = 1U; /* 关 */
    st->vis_fog_strength = 4;

    /* 3. 红外参数与坏点默认状态 */
    st->ir_brightness = 4;
    st->ir_contrast   = 4;
    st->bp_count      = 0U;
    st->bp_threshold  = 100U;
    st->bp_min        = 0U;
    st->bp_max        = 1000U;

    /* 4. 卫星定位默认状态 */
    st->gnss_power_idx = 0U; /* 开 */
    st->gnss_sys_idx   = 0U; /* BD */

    /* 5. 电子罗盘默认状态 */
    st->compass_power_idx = 0U; /* 开 */
    st->declination_total = 0;

    /* 7. 设置默认状态 */
    st->lang_idx    = (st->args.language_index >= 0 && st->args.language_index <= 3)
                          ? (uint8_t)st->args.language_index
                          : 0U;
    st->wifi_sw_idx = 1U; /* 关 */

    /* 9. 伪彩默认状态 */
    st->pseudo_idx     = 0U;
    st->pseudo_pre_idx = 0U;

    /* 11. 测距机默认状态 */
    st->range_power_idx = 1U; /* 关 */
    st->range_freq_idx  = 0U; /* 单次 */
    st->range_dur_idx   = 0U; /* 单次 */

    /* 12. 显示默认状态 */
    st->pip_power_idx   = 1U; /* 关 */
    st->exp_power_idx   = 1U; /* 关 */
    st->zoom_value      = 1.0f;
    st->zoom_precision  = 0U;
    st->disp_brightness = 4;
    st->disp_contrast   = 4;

    /* 13. 云台默认状态 */
    st->ptz_up_idx    = 1U; /* 开始 */
    st->ptz_down_idx  = 1U;
    st->ptz_left_idx  = 1U;
    st->ptz_right_idx = 1U;
    st->ptz_h_speed   = 8;
    st->ptz_v_speed   = 8;

    st->battery_percent = 100U;
    st->sd_percent      = 100U;

    uint16_t rows = (st->args.playback_view == UI_PLAYBACK_VIEW_THUMBNAIL)
                        ? RG_PB_THUMB_MAX_ROWS
                        : RG_PB_TABLE_MAX_ROWS;
    ui_media_state_init(&st->playback, rows);
    st->pb_req_type = 1U;

    rg_state_rebuild_top_domains(st);
}

/* 按固定顺序重建顶层功能域表：GNSS/罗盘/云台按能力位裁剪，RETURN 恒为末槽。
 * 外设能力通知到达时调用；槽位数变化后需同步 rg_menu_view_rebuild_top_icons。 */
void rg_state_rebuild_top_domains(rg_state_t * st)
{
    if(st == NULL) return;
    uint8_t n = 0U;
    st->top_domains[n++] = RG_MENU_IMAGE_MODE;
    st->top_domains[n++] = RG_MENU_VISIBLE_PAR;
    st->top_domains[n++] = RG_MENU_INFRARED_PAR;
    if(st->has_gnss) {
        st->top_domains[n++] = RG_MENU_GNSS;
    }
    if(st->has_compass) {
        st->top_domains[n++] = RG_MENU_COMPASS;
    }
    st->top_domains[n++] = RG_MENU_SETTINGS;
    st->top_domains[n++] = RG_MENU_PSEUDOCOLOR;
    st->top_domains[n++] = RG_MENU_PLAYBACK;
    st->top_domains[n++] = RG_MENU_RANGEFINDER;
    st->top_domains[n++] = RG_MENU_DISPLAY;
    if(st->has_pantilt) {
        st->top_domains[n++] = RG_MENU_PANTILT;
    }
    st->top_domains[n++] = RG_MENU_RETURN;
    st->top_icon_count = n;
    if(st->top_current_slot >= n) {
        st->top_current_slot = 0U;
    }
}

/* 拼接缩略图目录：album + 子目录（去掉前导 '/'，避免双斜杠）。
 * 子目录为空时退化为 album 本身；album 为空时直接采用子目录原值。 */
void rg_state_set_thumbnail_dir(rg_state_t * st, const char * album, const char * sub_thumb)
{
    if(st == NULL) return;
    if(album != NULL) {
        snprintf(st->album_path, sizeof(st->album_path), "%s", album);
    }
    const char * sub = sub_thumb ? sub_thumb : "";
    while(*sub == '/') sub++;

    if(st->album_path[0] != '\0' && sub[0] != '\0') {
        size_t alen = strlen(st->album_path);
        bool has_slash = (alen > 0U && st->album_path[alen - 1U] == '/');
        snprintf(st->thumb_path, sizeof(st->thumb_path),
                 has_slash ? "%s%s" : "%s/%s", st->album_path, sub);
    } else if(sub_thumb != NULL && sub_thumb[0] != '\0') {
        snprintf(st->thumb_path, sizeof(st->thumb_path), "%s", sub_thumb);
    } else {
        snprintf(st->thumb_path, sizeof(st->thumb_path), "%s", st->album_path);
    }
    UI_LOG_USER("[PLAYLIST] thumbnail dir: %s (album:%s sub:%s)",
                st->thumb_path,
                st->album_path,
                sub_thumb ? sub_thumb : "");
}

/* total 单位 0.01°：拆为整数段与 ". %02d" 小数段（中间空格为版式刻意留白）。
 * (-1,0) 区间整除得 0，需特判输出 "-0" 以保留负号语义。 */
void rg_state_format_declination(int32_t total,
                                 char * int_buf, size_t int_cap,
                                 char * frac_buf, size_t frac_cap)
{
    int32_t int_part = total / 100;
    int32_t frac_part = abs(total % 100);
    if(int_buf != NULL && int_cap > 0U) {
        if(total < 0 && int_part == 0) {
            snprintf(int_buf, int_cap, "-0");
        } else {
            snprintf(int_buf, int_cap, "%d", (int)int_part);
        }
    }
    if(frac_buf != NULL && frac_cap > 0U) {
        snprintf(frac_buf, frac_cap, ". %02d", (int)frac_part);
    }
}

/* 十进制度 → "度°分'秒.xx\" 方向" 文本。秒四舍五入到 0.01"，
 * 舍入可能进位到 60"，需逐级向分、度进位，否则会显示 60.00"。 */
void rg_state_coord_to_dms(float coord, bool is_lon, char * out, size_t cap)
{
    if(out == NULL || cap == 0U) return;
    char dir = is_lon ? ((coord >= 0.0f) ? 'E' : 'W')
                      : ((coord >= 0.0f) ? 'N' : 'S');
    double abs_v = fabs((double)coord);
    int deg = (int)abs_v;
    double rem_min = (abs_v - (double)deg) * 60.0;
    int min = (int)rem_min;
    double sec = round((rem_min - (double)min) * 60.0 * 100.0) / 100.0;
    if(sec >= 60.0) {
        sec -= 60.0;
        min += 1;
    }
    if(min >= 60) {
        min -= 60;
        deg += 1;
    }
    snprintf(out, cap, "%d°%02d'%05.2f\" %c", deg, min, sec, dir);
}

const char * rg_battery_icon_for_percent(uint8_t external_power, uint8_t percent)
{
    /* 修复历史整十边界回落 Bug：按 [0..9], [10..19], ..., [90..100] 连续分档 */
    if(external_power == 1U) return "bty-0.png";
    if(percent < 10U) return "bty-10.png";
    if(percent < 20U) return "bty-9.png";
    if(percent < 30U) return "bty-8.png";
    if(percent < 40U) return "bty-7.png";
    if(percent < 50U) return "bty-6.png";
    if(percent < 60U) return "bty-5.png";
    if(percent < 70U) return "bty-4.png";
    if(percent < 80U) return "bty-3.png";
    if(percent < 90U) return "bty-2.png";
    return "bty-1.png";
}

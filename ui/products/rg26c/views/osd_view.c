/*
 * osd_view.c —— 主观察屏 HUD 叠加层（被动视图）
 *
 * 职责：在透明主屏上创建全部常驻 HUD 控件（时间/模式、罗盘方位、状态栏、
 * 录制/拍照/测距图标、Roll/Pitch 姿态刻度尺、测距结果卡、自身定位坐标栏），
 * 之后只通过 rg_osd_set_* 系列 setter 做局部刷新，从不重建控件树。
 * 数据来源：绝大多数 setter 由 ipc/rg_ipc_bridge.c 直接调用，少量开关由
 * menu_ctrl.c 乐观刷新，时间由 product_descriptor.c 时钟回调驱动；
 * 本文件不发起任何 IPC 请求，也不处理按键。
 *
 * 关键视觉机制：
 *  - 主屏背景全透明：真机上视频由底层硬件直出，LVGL 只画叠加信息；
 *  - record_box 挂 lv_layer_top()，切到回放屏/自检屏时录制计时仍可见（菜单在主屏同屏叠加）；
 *  - Roll 尺 = 直径 1125px 的大圆弧放进 120x392 裁剪窗，只露左缘弧段，
 *    靠旋转尺身把当前横滚刻度转到窗口中部（详见 rg_osd_set_compass_angles）；
 *  - Pitch 尺 = 1690px 高竖尺放进 120x392 窗，靠上下平移滚动刻度。
 */
#include "ui/products/rg26c/views/osd_view.h"
#include "ui/base/image_path.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/resources/font_table.h"
#include "ui/products/rg26c/views/components.h"
#include "ui/products/rg26c/views/layout_metrics.h"
#include "ui/products/rg26c/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>

/* 16 方位罗盘表：每方位占 22.5°，索引 0=N，顺时针递增 */
static const char * const k_dir16[16] = {
    "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
    "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"
};

/*
 * Roll 圆弧主刻度标签（361 刻度、每 10 一个主刻度 → 37 个标签）。
 * 前导空格把文字推离刻度线；标签值 = 刻度值 - 170，即刻度值 170 对应 "0"。
 * 末尾重复 "-170" 是 0°/360° 接缝：第 37 个主刻度(值 360)与第 1 个(值 0)
 * 在圆上重合，标签也必须一致，否则接缝处文字跳变。
 */
static const char * k_roll_scale_labels[] = {
    "   -170", "   -160", "   -150", "   -140", "   -130", "   -120", "   -110", "   -100", "   -90",
    "   -80",  "   -70",  "   -60",  "   -50",  "   -40",  "   -30",  "   -20",  "   -10",  "   0",
    "   10",   "   20",   "   30",   "   40",   "   50",   "   60",   "   70",   "   80",   "   90",
    "   100",  "   110",  "   120",  "   130",  "   140",  "   150",  "   160",  "   170",  "   180",
    "   -170", NULL
};

/* Pitch 竖尺主刻度标签：-90..90 每 10° 一个；尾随空格把文字推离刻度线 */
static const char * k_pitch_scale_labels[] = {
    "-90  ", "-80  ", "-70  ", "-60  ", "-50  ", "-40  ", "-30  ", "-20  ", "-10  ",
    "0  ",   "10  ",  "20  ",  "30  ",  "40  ",  "50  ",  "60  ",  "70  ",  "80  ",  "90  ", NULL
};

static void style_hud_box(lv_obj_t * box, uint32_t border_hex)
{
    lv_obj_set_style_radius(box, 4, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(RG_COLOR_BG1), 0);
    lv_obj_set_style_bg_opa(box, RG_OPA_BG1, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_border_color(box, lv_color_hex(border_hex), 0);
    lv_obj_set_style_border_opa(box, 255, 0);
}

static void create_state_sep(lv_obj_t * parent)
{
    lv_obj_t * sep = rg_panel_create(parent);
    lv_obj_set_size(sep, 1, RG_STATE_SEP_H);
    lv_obj_set_style_bg_color(sep, lv_color_hex(RG_COLOR_BORDER1), 0);
    lv_obj_set_style_bg_opa(sep, 255, 0);
}

/* 创建一张测距结果卡：标题 + 距离大字 + 海拔/经度/纬度三行坐标。
 * 坐标行内容留空，收到测距通知后由 populate_plate 按 hasLocation 填充/隐藏。 */
static void init_range_plate(rg_range_plate_t * p, lv_obj_t * parent, int32_t y, const char * title_zh)
{
    memset(p, 0, sizeof(*p));
    p->root = rg_panel_create(parent);
    lv_obj_set_size(p->root, RG_PLATE_W, LV_SIZE_CONTENT);
    lv_obj_align(p->root, LV_ALIGN_TOP_LEFT, RG_PLATE_X, y);
    lv_obj_set_flex_flow(p->root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_hidden(p->root, true);

    p->title_label = lv_label_create(p->root);
    lv_obj_set_width(p->title_label, lv_pct(100));
    lv_label_set_long_mode(p->title_label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_font(p->title_label, rg_fonts()->misans_semibold_16, 0);
    lv_obj_set_style_text_color(p->title_label, lv_color_hex(RG_COLOR_TEXT2), 0);
    lv_label_set_text(p->title_label, ui_i18n_text(title_zh));

    p->dist_label = lv_label_create(p->root);
    lv_obj_set_style_text_font(p->dist_label, rg_fonts()->misans_semibold_16, 0);
    lv_obj_set_style_text_color(p->dist_label, lv_color_hex(RG_COLOR_TEXT2), 0);
    lv_label_set_text(p->dist_label, "0.0m");

    p->alt_row = rg_panel_create(p->root);
    lv_obj_set_flex_flow(p->alt_row, LV_FLEX_FLOW_ROW);
    p->alt_title_label = lv_label_create(p->alt_row);
    lv_obj_set_style_text_font(p->alt_title_label, rg_fonts()->misans_medium_12, 0);
    lv_obj_set_style_text_color(p->alt_title_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(p->alt_title_label, ui_i18n_text("altitude"));
    p->alt_val_label = lv_label_create(p->alt_row);
    lv_obj_set_style_text_font(p->alt_val_label, rg_fonts()->misans_medium_12, 0);
    lv_obj_set_style_text_color(p->alt_val_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(p->alt_val_label, ":0.0m  ");

    p->lon_row = rg_panel_create(p->root);
    lv_obj_set_flex_flow(p->lon_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(p->lon_row, 8, 0);
    p->lon_label = lv_label_create(p->lon_row);
    lv_obj_set_style_text_font(p->lon_label, rg_fonts()->misans_medium_12, 0);
    lv_obj_set_style_text_color(p->lon_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_text_letter_space(p->lon_label, 2, 0);
    lv_label_set_text(p->lon_label, "");
    p->gauss_y_label = lv_label_create(p->lon_row);
    lv_obj_set_style_text_font(p->gauss_y_label, rg_fonts()->misans_medium_12, 0);
    lv_obj_set_style_text_color(p->gauss_y_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_text_letter_space(p->gauss_y_label, 2, 0);
    lv_label_set_text(p->gauss_y_label, "");

    p->lat_row = rg_panel_create(p->root);
    lv_obj_set_flex_flow(p->lat_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(p->lat_row, 8, 0);
    p->lat_label = lv_label_create(p->lat_row);
    lv_obj_set_style_text_font(p->lat_label, rg_fonts()->misans_medium_12, 0);
    lv_obj_set_style_text_color(p->lat_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_text_letter_space(p->lat_label, 2, 0);
    lv_label_set_text(p->lat_label, "");
    p->gauss_x_label = lv_label_create(p->lat_row);
    lv_obj_set_style_text_font(p->gauss_x_label, rg_fonts()->misans_medium_12, 0);
    lv_obj_set_style_text_color(p->gauss_x_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_text_letter_space(p->gauss_x_label, 2, 0);
    lv_label_set_text(p->gauss_x_label, "");
}

/* 一次性创建主屏全部 HUD 控件；st 只用于取画布尺寸与 framed 形态，
 * 各信息栏初始为占位值/隐藏态，等 IPC 通知到达后由 setter 点亮。 */
void rg_osd_view_init(rg_osd_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    memset(v, 0, sizeof(*v));

    v->main_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->main_screen, false);
    /* 背景全透明：真机视频由底层硬件直出，LVGL 仅叠加 HUD 信息 */
    lv_obj_set_style_bg_color(v->main_screen, lv_color_hex(RG_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(v->main_screen, 0, 0);

    v->main_page = rg_page_root_create(v->main_screen, st->canvas_w, st->content_h);

    /* ---- 1. 左上时间框 + 观察模式图标 ---- */
    v->time_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->time_box, RG_TIME_W, RG_TIME_H);
    lv_obj_align(v->time_box, LV_ALIGN_TOP_LEFT, RG_TIME_X, RG_TIME_Y);
    style_hud_box(v->time_box, RG_COLOR_BORDER1);

    v->time_label = lv_label_create(v->time_box);
    lv_obj_set_width(v->time_label, RG_TIME_W - 12);
    lv_obj_set_style_text_align(v->time_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(v->time_label);
    lv_obj_set_style_text_font(v->time_label, rg_fonts()->inter_regular_20, 0);
    lv_obj_set_style_text_color(v->time_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    rg_osd_set_datetime(v, &st->now);

    v->mode_icon = lv_image_create(v->main_page);
    lv_image_set_src(v->mode_icon, IMAGES_PATH "mode1.png");
    lv_obj_align_to(v->mode_icon, v->time_box, LV_ALIGN_OUT_RIGHT_MID, RG_MODE_ICON_GAP, 0);

    /* ---- 2. 顶部中央罗盘方向与方位角 ---- */
    v->dir_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->dir_box, LV_SIZE_CONTENT, RG_DIR_H);
    lv_obj_align(v->dir_box, LV_ALIGN_TOP_MID, 0, RG_DIR_Y);
    lv_obj_set_flex_flow(v->dir_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->dir_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    style_hud_box(v->dir_box, RG_COLOR_BORDER1);

    static const char * const k_init_dirs[3] = { "NNW", "N", "NNE" };
    for(int i = 0; i < 3; i++) {
        lv_obj_t * dot = lv_label_create(v->dir_box);
        lv_label_set_text(dot, " · ");
        lv_obj_set_style_text_font(dot, rg_fonts()->inter_medium_24, 0);
        lv_obj_set_style_text_color(dot, lv_color_hex(RG_COLOR_TEXT1), 0);

        v->dir_labels[i] = lv_label_create(v->dir_box);
        lv_label_set_text(v->dir_labels[i], k_init_dirs[i]);
        lv_obj_set_style_text_font(v->dir_labels[i], rg_fonts()->inter_medium_24, 0);
        lv_obj_set_style_text_color(v->dir_labels[i],
                                    lv_color_hex(i == 1 ? RG_COLOR_TEXT2 : RG_COLOR_TEXT1), 0);
    }
    lv_obj_t * dot_end = lv_label_create(v->dir_box);
    lv_label_set_text(dot_end, " · ");
    lv_obj_set_style_text_font(dot_end, rg_fonts()->inter_medium_24, 0);
    lv_obj_set_style_text_color(dot_end, lv_color_hex(RG_COLOR_TEXT1), 0);

    v->azimuth_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->azimuth_box, RG_AZIMUTH_W, RG_AZIMUTH_H);
    lv_obj_align_to(v->azimuth_box, v->dir_box, LV_ALIGN_OUT_BOTTOM_MID, 0, RG_AZIMUTH_GAP_Y);
    style_hud_box(v->azimuth_box, RG_COLOR_BORDER1);

    v->azimuth_label = lv_label_create(v->azimuth_box);
    lv_obj_center(v->azimuth_label);
    lv_obj_set_style_text_font(v->azimuth_label, rg_fonts()->inter_medium_18, 0);
    lv_obj_set_style_text_color(v->azimuth_label, lv_color_hex(RG_COLOR_TEXT2), 0);
    lv_label_set_text(v->azimuth_label, "Y 0°");

    /* ---- 3. 右上综合状态栏与双外接电池 ---- */
    v->state_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->state_box, LV_SIZE_CONTENT, RG_STATE_H);
    lv_obj_align(v->state_box, LV_ALIGN_TOP_RIGHT, RG_STATE_X, RG_STATE_Y);
    lv_obj_set_flex_flow(v->state_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->state_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    style_hud_box(v->state_box, RG_COLOR_BORDER1);

    v->wifi_icon = lv_image_create(v->state_box);
    lv_image_set_src(v->wifi_icon, IMAGES_PATH "wifi-1.png");
    create_state_sep(v->state_box);

    v->zoom_label = lv_label_create(v->state_box);
    lv_obj_set_style_text_font(v->zoom_label, rg_fonts()->inter_regular_20, 0);
    lv_obj_set_style_text_color(v->zoom_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_hor(v->zoom_label, 8, 0);
    lv_label_set_text(v->zoom_label, "X1");
    create_state_sep(v->state_box);

    v->gps_icon = lv_image_create(v->state_box);
    lv_image_set_src(v->gps_icon, IMAGES_PATH "gps.png");
    v->gps_sat_label = lv_label_create(v->state_box);
    lv_obj_set_style_text_font(v->gps_sat_label, rg_fonts()->inter_regular_14, 0);
    lv_obj_set_style_text_color(v->gps_sat_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_right(v->gps_sat_label, 12, 0);
    lv_obj_set_style_pad_top(v->gps_sat_label, 4, 0);
    lv_label_set_text(v->gps_sat_label, "0");
    create_state_sep(v->state_box);

    v->sd_icon = lv_image_create(v->state_box);
    lv_image_set_src(v->sd_icon, IMAGES_PATH "sd-1.png");
    v->sd_pct_label = lv_label_create(v->state_box);
    lv_obj_set_style_text_font(v->sd_pct_label, rg_fonts()->inter_regular_14, 0);
    lv_obj_set_style_text_color(v->sd_pct_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_right(v->sd_pct_label, 12, 0);
    lv_obj_set_style_pad_top(v->sd_pct_label, 4, 0);
    lv_label_set_text(v->sd_pct_label, "100");

    v->battery_icon = lv_image_create(v->state_box);
    lv_image_set_src(v->battery_icon, IMAGES_PATH "bty-1.png");

    /* 外接电池 1 & 2 */
    v->ext_bat1_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->ext_bat1_box, RG_EXT_BAT_W, RG_EXT_BAT_H);
    lv_obj_align(v->ext_bat1_box, LV_ALIGN_TOP_RIGHT, RG_STATE_X, RG_EXT_BAT1_Y);
    lv_obj_set_flex_flow(v->ext_bat1_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->ext_bat1_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    style_hud_box(v->ext_bat1_box, RG_COLOR_BORDER1);
    lv_obj_set_hidden(v->ext_bat1_box, true);
    lv_obj_t * b1_tag = lv_image_create(v->ext_bat1_box);
    lv_image_set_src(b1_tag, IMAGES_PATH "bty1.png");
    v->ext_bat1_icon = lv_image_create(v->ext_bat1_box);
    lv_image_set_src(v->ext_bat1_icon, IMAGES_PATH "bty-1.png");

    v->ext_bat2_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->ext_bat2_box, RG_EXT_BAT_W, RG_EXT_BAT_H);
    lv_obj_align(v->ext_bat2_box, LV_ALIGN_TOP_RIGHT, RG_STATE_X, RG_EXT_BAT2_Y);
    lv_obj_set_flex_flow(v->ext_bat2_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->ext_bat2_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    style_hud_box(v->ext_bat2_box, RG_COLOR_BORDER1);
    lv_obj_set_hidden(v->ext_bat2_box, true);
    lv_obj_t * b2_tag = lv_image_create(v->ext_bat2_box);
    lv_image_set_src(b2_tag, IMAGES_PATH "bty2.png");
    v->ext_bat2_icon = lv_image_create(v->ext_bat2_box);
    lv_image_set_src(v->ext_bat2_icon, IMAGES_PATH "bty-1.png");

    /* ---- 4. 录制、拍照、测距图标与倒计时 ---- */
    /* 录制计时盒挂全局顶层 layer_top：切到回放屏/自检屏时依然可见（菜单在主屏同屏叠加）；
     * framed 形态 x=170（左边条 160 + 10），保证落在视频内容区内 */
    v->record_box = rg_panel_create(lv_layer_top());
    lv_obj_set_size(v->record_box, RG_RECORD_W, RG_RECORD_H);
    lv_obj_align(v->record_box, LV_ALIGN_TOP_LEFT,
                 st->framed_mode ? RG_RECORD_X_FRAMED : RG_RECORD_X_FULL, RG_RECORD_Y);
    lv_obj_set_flex_flow(v->record_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->record_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->record_box, 5, 0);
    lv_obj_set_hidden(v->record_box, true);

    v->record_icon = lv_image_create(v->record_box);
    lv_image_set_src(v->record_icon, IMAGES_PATH "record-2.png");
    v->record_label = lv_label_create(v->record_box);
    lv_obj_set_style_text_font(v->record_label, rg_fonts()->inter_regular_16, 0);
    lv_obj_set_style_text_color(v->record_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(v->record_label, "00:00:00");

    v->snap_icon = lv_image_create(v->main_page);
    lv_image_set_src(v->snap_icon, IMAGES_PATH "record-2_1.png");
    lv_obj_align(v->snap_icon, LV_ALIGN_TOP_LEFT, RG_SNAP_X, RG_SNAP_Y);
    lv_obj_set_hidden(v->snap_icon, true);

    v->range_icon = lv_image_create(v->main_page);
    lv_image_set_src(v->range_icon, IMAGES_PATH "Rangefinderitem1.png");
    lv_obj_align(v->range_icon, LV_ALIGN_TOP_LEFT, RG_RANGE_ICON_X, RG_RANGE_ICON_Y);
    lv_obj_set_hidden(v->range_icon, true);

    v->range_countdown_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->range_countdown_box, RG_RECORD_W, RG_RECORD_H);
    lv_obj_align(v->range_countdown_box, LV_ALIGN_TOP_LEFT, RG_RANGE_ICON_X, RG_RANGE_ICON_Y);
    lv_obj_set_flex_flow(v->range_countdown_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->range_countdown_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->range_countdown_box, 5, 0);
    lv_obj_set_hidden(v->range_countdown_box, true);
    lv_obj_t * rc_img = lv_image_create(v->range_countdown_box);
    lv_image_set_src(rc_img, IMAGES_PATH "Rangefinderitem1.png");
    v->range_countdown_label = lv_label_create(v->range_countdown_box);
    lv_obj_set_style_text_font(v->range_countdown_label, rg_fonts()->inter_regular_16, 0);
    lv_obj_set_style_text_color(v->range_countdown_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(v->range_countdown_label, "00:00:00");

    /* ---- 5. 左横滚 Roll 与右俯仰 Pitch 刻度尺 ---- */
    /* Roll：直径 1125px 的整圆刻度尺放进 120x392 裁剪窗，LEFT_MID+x=30
     * 只露出圆弧最左缘一小段（角度 180° 附近），视觉上近似竖直刻度带 */
    v->roll_clip_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->roll_clip_box, RG_ROLL_BOX_W, RG_ROLL_BOX_H);
    lv_obj_align(v->roll_clip_box, LV_ALIGN_TOP_LEFT, RG_ROLL_BOX_X, RG_ROLL_BOX_Y);

    v->roll_scale = lv_scale_create(v->roll_clip_box);
    lv_obj_set_size(v->roll_scale, RG_ROLL_ARC_D, RG_ROLL_ARC_D);
    lv_obj_align(v->roll_scale, LV_ALIGN_LEFT_MID, RG_ROLL_ARC_X, 0);
    lv_scale_set_mode(v->roll_scale, LV_SCALE_MODE_ROUND_INNER);
    lv_scale_set_range(v->roll_scale, 0, 360);
    lv_scale_set_total_tick_count(v->roll_scale, 361);
    lv_scale_set_major_tick_every(v->roll_scale, 10);
    lv_scale_set_angle_range(v->roll_scale, 360);
    /* 初始 rotation=10：刻度值 v 画在角度 v+10，窗口露出的 180° 处
     * 恰为值 170（标签 "0"），即 roll=0 时 "0" 刻度对准窗口中部 */
    lv_scale_set_rotation(v->roll_scale, 10);
    lv_scale_set_text_src(v->roll_scale, k_roll_scale_labels);

    lv_style_init(&v->roll_ind_style);
    lv_style_set_text_font(&v->roll_ind_style, rg_fonts()->misans_medium_12);
    lv_style_set_text_color(&v->roll_ind_style, lv_color_hex(RG_COLOR_TEXT2));
    lv_style_set_line_color(&v->roll_ind_style, lv_color_hex(RG_COLOR_TEXT2));
    lv_style_set_line_opa(&v->roll_ind_style, LV_OPA_60);
    lv_style_set_length(&v->roll_ind_style, 15);
    lv_style_set_line_width(&v->roll_ind_style, 2);
    lv_obj_add_style(v->roll_scale, &v->roll_ind_style, LV_PART_INDICATOR);

    lv_style_init(&v->roll_minor_style);
    lv_style_set_line_color(&v->roll_minor_style, lv_color_hex(RG_COLOR_TEXT2));
    lv_style_set_line_opa(&v->roll_minor_style, LV_OPA_60);
    lv_style_set_length(&v->roll_minor_style, 7);
    lv_style_set_line_width(&v->roll_minor_style, 2);
    lv_obj_add_style(v->roll_scale, &v->roll_minor_style, LV_PART_ITEMS);

    lv_style_init(&v->roll_main_style);
    lv_style_set_arc_width(&v->roll_main_style, 0); /* 隐藏圆弧本体，只留刻度线 */
    lv_obj_add_style(v->roll_scale, &v->roll_main_style, LV_PART_MAIN);

    lv_style_init(&v->roll_sec_style);
    lv_style_set_line_color(&v->roll_sec_style, lv_color_hex(RG_COLOR_SCALE_ORANGE));
    lv_style_set_line_opa(&v->roll_sec_style, LV_OPA_100);
    lv_style_set_line_width(&v->roll_sec_style, 2);
    v->roll_section = lv_scale_add_section(v->roll_scale);
    /* 橙色单刻度 section 作固定指针：初始指向值 170（标签 "0"）。
     * 刷新时 section=roll+170 与 rotation=10-roll 联动，其角度恒为
     * (roll+170)+(10-roll)=180°，即始终钉在窗口中部不动，尺身相对它旋转 */
    lv_scale_set_section_range(v->roll_scale, v->roll_section, 170, 170);
    lv_scale_set_section_style_indicator(v->roll_scale, v->roll_section, &v->roll_sec_style);
    lv_scale_set_section_style_items(v->roll_scale, v->roll_section, &v->roll_sec_style);

    v->roll_label = lv_label_create(v->main_page);
    lv_obj_set_size(v->roll_label, RG_ROLL_LABEL_W, RG_ROLL_LABEL_H);
    lv_obj_align_to(v->roll_label, v->roll_clip_box, LV_ALIGN_OUT_BOTTOM_LEFT, 0, RG_ROLL_LABEL_GAP_Y);
    style_hud_box(v->roll_label, RG_COLOR_BORDER2);
    lv_obj_set_style_pad_hor(v->roll_label, 6, 0);
    lv_obj_set_style_pad_ver(v->roll_label, 5, 0);
    lv_obj_set_style_text_align(v->roll_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(v->roll_label, rg_fonts()->inter_medium_18, 0);
    lv_obj_set_style_text_color(v->roll_label, lv_color_hex(RG_COLOR_TEXT2), 0);
    lv_label_set_text(v->roll_label, "R 0°");

    /* 右侧 Pitch */
    /* 1690px 高竖尺居中放进 120x392 裁剪窗。
     * VERTICAL_LEFT 模式下刻度值 -90 在尺底、+90 在尺顶（LVGL 自下而上画），
     * 181 个刻度 = 每 1° 一格；初始居中使 0° 刻度落在窗口中部 */
    v->pitch_clip_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->pitch_clip_box, RG_PITCH_BOX_W, RG_PITCH_BOX_H);
    lv_obj_align(v->pitch_clip_box, LV_ALIGN_TOP_RIGHT, RG_PITCH_BOX_X, RG_PITCH_BOX_Y);

    v->pitch_scale = lv_scale_create(v->pitch_clip_box);
    lv_obj_set_size(v->pitch_scale, RG_PITCH_SCALE_W, RG_PITCH_SCALE_H);
    lv_obj_align(v->pitch_scale, LV_ALIGN_CENTER, 0, 0);
    lv_scale_set_mode(v->pitch_scale, LV_SCALE_MODE_VERTICAL_LEFT);
    lv_scale_set_range(v->pitch_scale, -90, 90);
    lv_scale_set_total_tick_count(v->pitch_scale, 181);
    lv_scale_set_major_tick_every(v->pitch_scale, 10);
    lv_scale_set_text_src(v->pitch_scale, k_pitch_scale_labels);

    lv_style_init(&v->pitch_ind_style);
    lv_style_set_text_font(&v->pitch_ind_style, rg_fonts()->misans_medium_12);
    lv_style_set_text_color(&v->pitch_ind_style, lv_color_hex(RG_COLOR_TEXT2));
    lv_style_set_line_color(&v->pitch_ind_style, lv_color_hex(RG_COLOR_TEXT2));
    lv_style_set_line_opa(&v->pitch_ind_style, LV_OPA_60);
    lv_style_set_length(&v->pitch_ind_style, 15);
    lv_style_set_line_width(&v->pitch_ind_style, 2);
    lv_obj_add_style(v->pitch_scale, &v->pitch_ind_style, LV_PART_INDICATOR);

    lv_style_init(&v->pitch_minor_style);
    lv_style_set_line_color(&v->pitch_minor_style, lv_color_hex(RG_COLOR_TEXT2));
    lv_style_set_line_opa(&v->pitch_minor_style, LV_OPA_60);
    lv_style_set_length(&v->pitch_minor_style, 7);
    lv_style_set_line_width(&v->pitch_minor_style, 2);
    lv_obj_add_style(v->pitch_scale, &v->pitch_minor_style, LV_PART_ITEMS);

    lv_style_init(&v->pitch_main_style);
    lv_style_set_line_width(&v->pitch_main_style, 0); /* 隐藏尺身主竖线，只留刻度 */
    lv_obj_add_style(v->pitch_scale, &v->pitch_main_style, LV_PART_MAIN);

    lv_style_init(&v->pitch_sec_style);
    lv_style_set_line_color(&v->pitch_sec_style, lv_color_hex(RG_COLOR_SCALE_ORANGE));
    lv_style_set_line_opa(&v->pitch_sec_style, LV_OPA_100);
    lv_style_set_line_width(&v->pitch_sec_style, 2);
    v->pitch_section = lv_scale_add_section(v->pitch_scale);
    lv_scale_set_section_range(v->pitch_scale, v->pitch_section, 0, 0);
    lv_scale_set_section_style_indicator(v->pitch_scale, v->pitch_section, &v->pitch_sec_style);
    lv_scale_set_section_style_items(v->pitch_scale, v->pitch_section, &v->pitch_sec_style);

    v->pitch_label = lv_label_create(v->main_page);
    lv_obj_set_size(v->pitch_label, RG_PITCH_LABEL_W, RG_PITCH_LABEL_H);
    lv_obj_align_to(v->pitch_label, v->pitch_clip_box, LV_ALIGN_OUT_BOTTOM_RIGHT, 0, RG_PITCH_LABEL_GAP_Y);
    style_hud_box(v->pitch_label, RG_COLOR_BORDER2);
    lv_obj_set_style_pad_hor(v->pitch_label, 6, 0);
    lv_obj_set_style_pad_ver(v->pitch_label, 5, 0);
    lv_obj_set_style_text_align(v->pitch_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(v->pitch_label, rg_fonts()->inter_medium_18, 0);
    lv_obj_set_style_text_color(v->pitch_label, lv_color_hex(RG_COLOR_TEXT2), 0);
    lv_label_set_text(v->pitch_label, "P 0°");

    v->scales_inited = true; /* 标记 8 个 lv_style_t 已初始化，deinit 时才需 reset */

    /* ---- 6. 双目标测距结果卡 ---- */
    init_range_plate(&v->plate1, v->main_page, RG_PLATE1_Y, "firstObjectDistance");
    init_range_plate(&v->plate2, v->main_page, RG_PLATE2_Y, "lastObjectDistance");

    /* ---- 7. 底部自身 GNSS 定位坐标栏 ---- */
    v->local_coord_box = rg_panel_create(v->main_page);
    lv_obj_set_size(v->local_coord_box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_min_width(v->local_coord_box, RG_LOCAL_COORD_W, 0);
    lv_obj_align(v->local_coord_box, LV_ALIGN_BOTTOM_MID, 0, RG_LOCAL_COORD_Y);
    lv_obj_set_flex_flow(v->local_coord_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->local_coord_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_hor(v->local_coord_box, 14, 0);
    lv_obj_set_style_pad_ver(v->local_coord_box, 8, 0);
    lv_obj_set_style_pad_row(v->local_coord_box, 4, 0);
    style_hud_box(v->local_coord_box, RG_COLOR_BORDER1);
    lv_obj_set_hidden(v->local_coord_box, true);

    lv_obj_t * row1 = rg_panel_create(v->local_coord_box);
    lv_obj_set_flex_flow(row1, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row1, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row1, 16, 0);

    v->lc_lon_label = lv_label_create(row1);
    lv_obj_set_style_min_width(v->lc_lon_label, 145, 0);
    lv_obj_set_style_base_dir(v->lc_lon_label, LV_BASE_DIR_LTR, 0);
    lv_obj_set_style_text_font(v->lc_lon_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->lc_lon_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_text_letter_space(v->lc_lon_label, 2, 0);
    lv_label_set_text(v->lc_lon_label, "");

    v->lc_gauss_y_label = lv_label_create(row1);
    lv_obj_set_style_min_width(v->lc_gauss_y_label, 145, 0);
    lv_obj_set_style_base_dir(v->lc_gauss_y_label, LV_BASE_DIR_LTR, 0);
    lv_obj_set_style_text_font(v->lc_gauss_y_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->lc_gauss_y_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_text_letter_space(v->lc_gauss_y_label, 2, 0);
    lv_label_set_text(v->lc_gauss_y_label, "");

    lv_obj_t * alt_group = rg_panel_create(row1);
    lv_obj_set_flex_flow(alt_group, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(alt_group, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(alt_group, 2, 0);

    v->lc_alt_title_label = lv_label_create(alt_group);
    lv_obj_set_style_text_font(v->lc_alt_title_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->lc_alt_title_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(v->lc_alt_title_label, ui_i18n_text("altitude"));

    v->lc_alt_val_label = lv_label_create(alt_group);
    lv_obj_set_style_base_dir(v->lc_alt_val_label, LV_BASE_DIR_LTR, 0);
    lv_obj_set_style_text_font(v->lc_alt_val_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->lc_alt_val_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(v->lc_alt_val_label, ":0.0m");

    lv_obj_t * row2 = rg_panel_create(v->local_coord_box);
    lv_obj_set_flex_flow(row2, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row2, 16, 0);

    v->lc_lat_label = lv_label_create(row2);
    lv_obj_set_style_min_width(v->lc_lat_label, 145, 0);
    lv_obj_set_style_base_dir(v->lc_lat_label, LV_BASE_DIR_LTR, 0);
    lv_obj_set_style_text_font(v->lc_lat_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->lc_lat_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_text_letter_space(v->lc_lat_label, 2, 0);
    lv_label_set_text(v->lc_lat_label, "");

    v->lc_gauss_x_label = lv_label_create(row2);
    lv_obj_set_style_min_width(v->lc_gauss_x_label, 145, 0);
    lv_obj_set_style_base_dir(v->lc_gauss_x_label, LV_BASE_DIR_LTR, 0);
    lv_obj_set_style_text_font(v->lc_gauss_x_label, rg_fonts()->misans_medium_16, 0);
    lv_obj_set_style_text_color(v->lc_gauss_x_label, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_text_letter_space(v->lc_gauss_x_label, 2, 0);
    lv_label_set_text(v->lc_gauss_x_label, "");
}

/* 销毁 HUD：record_box 挂在 layer_top 上不随 main_screen 级联删除，须先单独删；
 * lv_style_reset 释放样式内部堆内存（只删对象不回收 style 会泄漏）。 */
void rg_osd_view_deinit(rg_osd_view_t * v)
{
    if(v == NULL) return;
    if(v->record_box != NULL) {
        lv_obj_delete(v->record_box);
        v->record_box = NULL;
    }
    if(v->scales_inited) {
        lv_style_reset(&v->roll_ind_style);
        lv_style_reset(&v->roll_minor_style);
        lv_style_reset(&v->roll_main_style);
        lv_style_reset(&v->roll_sec_style);
        lv_style_reset(&v->pitch_ind_style);
        lv_style_reset(&v->pitch_minor_style);
        lv_style_reset(&v->pitch_main_style);
        lv_style_reset(&v->pitch_sec_style);
        v->scales_inited = false;
    }
    if(v->main_screen != NULL) {
        lv_obj_delete(v->main_screen);
        v->main_screen = NULL;
    }
    memset(v, 0, sizeof(*v));
}

/* 语言切换后重译固定中文标题并同步阿拉伯语 RTL 文本方向；数值/坐标/方位缩写与语言无关 */
void rg_osd_view_relocalize(rg_osd_view_t * v)
{
    if(v == NULL) return;
    bool rtl = ui_i18n_is_rtl();
    lv_base_dir_t dir = rtl ? LV_BASE_DIR_RTL : LV_BASE_DIR_LTR;
    lv_text_align_t align = rtl ? LV_TEXT_ALIGN_RIGHT : LV_TEXT_ALIGN_LEFT;

    if(v->plate1.title_label != NULL) {
        lv_obj_set_style_base_dir(v->plate1.title_label, dir, 0);
        lv_obj_set_style_text_align(v->plate1.title_label, align, 0);
        lv_label_set_text(v->plate1.title_label, ui_i18n_text("firstObjectDistance"));
    }
    if(v->plate1.alt_title_label != NULL) {
        lv_obj_set_style_base_dir(v->plate1.alt_title_label, dir, 0);
        lv_label_set_text(v->plate1.alt_title_label, ui_i18n_text("altitude"));
    }
    if(v->plate2.title_label != NULL) {
        lv_obj_set_style_base_dir(v->plate2.title_label, dir, 0);
        lv_obj_set_style_text_align(v->plate2.title_label, align, 0);
        lv_label_set_text(v->plate2.title_label, ui_i18n_text("lastObjectDistance"));
    }
    if(v->plate2.alt_title_label != NULL) {
        lv_obj_set_style_base_dir(v->plate2.alt_title_label, dir, 0);
        lv_label_set_text(v->plate2.alt_title_label, ui_i18n_text("altitude"));
    }
    if(v->lc_alt_title_label != NULL) {
        lv_obj_set_style_base_dir(v->lc_alt_title_label, dir, 0);
        lv_label_set_text(v->lc_alt_title_label, ui_i18n_text("altitude"));
    }
}

void rg_osd_set_datetime(rg_osd_view_t * v, const ui_datetime_t * dt)
{
    if(v == NULL || dt == NULL || v->time_label == NULL) return;
    lv_label_set_text_fmt(v->time_label, "%04d-%02d-%02d  %02d:%02d:%02d",
                          dt->year, dt->month, dt->day,
                          dt->hour, dt->minute, dt->second);
}

void rg_osd_set_observe_mode(rg_osd_view_t * v, uint8_t mode)
{
    if(v == NULL || v->mode_icon == NULL) return;
    const char * src = (mode == 1U) ? IMAGES_PATH "mode2.png"
                     : (mode == 2U) ? IMAGES_PATH "mode3.png"
                                    : IMAGES_PATH "mode1.png";
    lv_image_set_src(v->mode_icon, src);
}

void rg_osd_set_wifi(rg_osd_view_t * v, bool on)
{
    if(v == NULL || v->wifi_icon == NULL) return;
    lv_image_set_src(v->wifi_icon, on ? IMAGES_PATH "wifi-2.png" : IMAGES_PATH "wifi-1.png");
}

void rg_osd_set_zoom(rg_osd_view_t * v, float val, uint8_t precision)
{
    if(v == NULL || v->zoom_label == NULL) return;
    lv_label_set_text_fmt(v->zoom_label, "X%.*f", (int)precision, (double)val);
}

/* GNSS 开关：关闭时图标用 recolor 整体罩灰而非换图/隐藏（保留布局宽度），
 * 卫星数用空格占位防止状态栏抖动；同时收起底部坐标栏 */
void rg_osd_set_gnss_switch(rg_osd_view_t * v, bool on)
{
    if(v == NULL) return;
    if(v->gps_icon != NULL) {
        lv_obj_set_style_image_recolor(v->gps_icon,
                                       lv_color_hex(on ? RG_COLOR_TEXT1 : RG_COLOR_GPS_OFF_GRAY), 0);
        lv_obj_set_style_image_recolor_opa(v->gps_icon, on ? LV_OPA_0 : LV_OPA_COVER, 0);
    }
    if(v->gps_sat_label != NULL) {
        lv_label_set_text(v->gps_sat_label, on ? "0" : " ");
    }
    if(!on && v->local_coord_box != NULL) {
        lv_obj_set_hidden(v->local_coord_box, true);
    }
}

/* GNSS 数据通知刷新：valid==0 直接丢弃；首个有效定位才点亮底部坐标栏
 * （gnss_first_fix 一次性门控，避免开机显示 0 坐标），此后常驻。
 * 注意 st 非 const：这里会写 gnss_first_fix 标志。 */
void rg_osd_set_gnss_data(rg_osd_view_t * v, rg_state_t * st, const UiNotificationGnssData * gnss)
{
    if(v == NULL || st == NULL || gnss == NULL || gnss->valid == 0U) return;
    if(!st->gnss_first_fix) {
        st->gnss_first_fix = true;
        if(v->local_coord_box != NULL) lv_obj_set_hidden(v->local_coord_box, false);
    }
    if(v->gps_sat_label != NULL) {
        lv_label_set_text_fmt(v->gps_sat_label, "%d", (int)gnss->satelliteCount);
    }

    char lon_str[48];
    char lat_str[48];
    rg_state_coord_to_dms(gnss->longitude, true, lon_str, sizeof(lon_str));
    rg_state_coord_to_dms(gnss->latitude, false, lat_str, sizeof(lat_str));

    lv_label_set_text(v->lc_lon_label, lon_str);
    lv_label_set_text(v->lc_lat_label, lat_str);
    lv_label_set_text_fmt(v->lc_alt_val_label, ":%.1fm", (double)gnss->altitude);
    lv_label_set_text_fmt(v->lc_gauss_y_label, "%d %.2f", (int)gnss->gaussZone, gnss->gaussY);
    lv_label_set_text_fmt(v->lc_gauss_x_label, "    %.2f", gnss->gaussX);
}

void rg_osd_set_sd_state(rg_osd_view_t * v, bool ok)
{
    if(v == NULL || v->sd_icon == NULL) return;
    lv_image_set_src(v->sd_icon, ok ? IMAGES_PATH "sd-1.png" : IMAGES_PATH "sd-2.png");
}

/* 实时状态刷新：SD 剩余 <10% 时百分比标红警示；主电池图标按电量/供电状态选图 */
void rg_osd_set_realtime(rg_osd_view_t * v, uint8_t sd_pct, uint8_t ext_pwr, uint8_t bat_pct)
{
    if(v == NULL) return;
    if(v->sd_pct_label != NULL) {
        lv_label_set_text_fmt(v->sd_pct_label, "%u", (unsigned)sd_pct);
        lv_obj_set_style_text_color(v->sd_pct_label,
                                    lv_color_hex(sd_pct < 10U ? RG_COLOR_ALERT_RED : RG_COLOR_TEXT1), 0);
    }
    if(v->battery_icon != NULL) {
        char path[64];
        snprintf(path, sizeof(path), IMAGES_PATH "%s",
                 rg_battery_icon_for_percent(ext_pwr, bat_pct));
        lv_image_set_src(v->battery_icon, path);
    }
}

/* 外接电池通知：dev_type 1/2 分别对应外接电池 1/2 号盒；
 * 收到通知即显示对应盒（初始隐藏），图标按电量档位选图 */
void rg_osd_set_ext_battery(rg_osd_view_t * v, uint8_t dev_type, uint8_t bat_pct)
{
    if(v == NULL) return;
    char path[64];
    snprintf(path, sizeof(path), IMAGES_PATH "%s", rg_battery_icon_for_percent(0U, bat_pct));
    if(dev_type == 1U && v->ext_bat1_box != NULL && v->ext_bat1_icon != NULL) {
        lv_obj_set_hidden(v->ext_bat1_box, false);
        lv_image_set_src(v->ext_bat1_icon, path);
    } else if(dev_type == 2U && v->ext_bat2_box != NULL && v->ext_bat2_icon != NULL) {
        lv_obj_set_hidden(v->ext_bat2_box, false);
        lv_image_set_src(v->ext_bat2_icon, path);
    }
}

/* 罗盘/姿态整体显隐：visible 由罗盘开关决定；菜单打开时 Pitch 尺额外让位
 * （右侧菜单会遮挡右缘竖尺），Roll 尺在左缘不受影响故保留 */
void rg_osd_set_compass_visible(rg_osd_view_t * v, bool visible, bool menu_open)
{
    if(v == NULL) return;
    if(v->dir_box != NULL) lv_obj_set_hidden(v->dir_box, !visible);
    if(v->azimuth_box != NULL) lv_obj_set_hidden(v->azimuth_box, !visible);
    if(v->roll_clip_box != NULL) lv_obj_set_hidden(v->roll_clip_box, !visible);
    if(v->roll_label != NULL) lv_obj_set_hidden(v->roll_label, !visible);
    if(v->pitch_clip_box != NULL) lv_obj_set_hidden(v->pitch_clip_box, !(visible && !menu_open));
    if(v->pitch_label != NULL) lv_obj_set_hidden(v->pitch_label, !(visible && !menu_open));
}

/* 姿态三通道刷新（罗盘通知驱动）：yaw→顶部方位带、roll→左圆弧尺、pitch→右竖尺 */
void rg_osd_set_compass_angles(rg_osd_view_t * v, float yaw, float pitch, float roll)
{
    if(v == NULL) return;

    /* Yaw -> 16 方位 + Y %.2f° */
    float norm_yaw = yaw;
    while(norm_yaw < 0.0f) norm_yaw += 360.0f;
    while(norm_yaw >= 360.0f) norm_yaw -= 360.0f;
    /* +11.25° 为半扇区，实现四舍五入取最近方位；&15 等价 %16 处理 360° 回绕 */
    int center_idx = (int)((norm_yaw + 11.25f) / 22.5f) & 15;
    int prev_idx = (center_idx + 15) & 15;
    int next_idx = (center_idx + 1) & 15;
    if(v->dir_labels[0] != NULL) lv_label_set_text(v->dir_labels[0], k_dir16[prev_idx]);
    if(v->dir_labels[1] != NULL) lv_label_set_text(v->dir_labels[1], k_dir16[center_idx]);
    if(v->dir_labels[2] != NULL) lv_label_set_text(v->dir_labels[2], k_dir16[next_idx]);
    if(v->azimuth_label != NULL) lv_label_set_text_fmt(v->azimuth_label, "Y %.2f°", (double)yaw);

    /* Roll -> R %.2f° */
    if(v->roll_label != NULL) lv_label_set_text_fmt(v->roll_label, "R %.2f°", (double)roll);
    if(v->roll_scale != NULL) {
        /* 两分支等价于 10-(int)roll：旋转尺身使当前 roll 刻度转到窗口
         * 露出的 180° 弧段（标签值=刻度值-170，故 roll 标签恰在窗口中部） */
        int dst_rot = (roll >= 10.0f) ? -((int)roll - 10) : (10 - (int)roll);
        lv_scale_set_rotation(v->roll_scale, dst_rot);
        /* 橙色指针刻度值 = roll+170，叠加 rotation 后角度恒 180°（钉在窗口
         * 中部）；负值 +360 回绕到 [0,360) 以落在尺的量程内 */
        float sec = roll + 170.0f;
        if(sec < 0.0f) sec += 360.0f;
        if(v->roll_section != NULL) {
            lv_scale_set_section_range(v->roll_scale, v->roll_section, (int32_t)sec, (int32_t)sec);
        }
    }

    /* Pitch -> P %.2f° */
    if(v->pitch_label != NULL) lv_label_set_text_fmt(v->pitch_label, "P %.2f°", (double)pitch);
    if(v->pitch_scale != NULL) {
        /* 平移滚尺：竖尺 -90 在底、+90 在顶，每度约 9px（1690px/180° 的
         * 像素标定）。pitch>0 时整尺下移 pitch*9，使当前俯仰刻度保持在
         * 392px 窗口中部；橙色 section 同步指向该刻度 */
        int32_t dy = (int32_t)pitch * 9;
        lv_obj_set_y(v->pitch_scale, dy);
        int32_t p_sec = (int32_t)pitch;
        if(p_sec < -90) p_sec = -90;
        if(p_sec > 90) p_sec = 90;
        if(v->pitch_section != NULL) {
            lv_scale_set_section_range(v->pitch_scale, v->pitch_section, p_sec, p_sec);
        }
    }
}

void rg_osd_set_rangefinder_on(rg_osd_view_t * v, bool on)
{
    if(v == NULL) return;
    if(v->range_icon != NULL) lv_obj_set_hidden(v->range_icon, !on);
    if(!on) {
        if(v->plate1.root != NULL) lv_obj_set_hidden(v->plate1.root, true);
        if(v->plate2.root != NULL) lv_obj_set_hidden(v->plate2.root, true);
    }
}

/* 填充一张结果卡并显示；has_loc=false（目标无定位解算）时只亮距离行，
 * 海拔/经纬度/高斯坐标三行整体隐藏 */
static void populate_plate(rg_range_plate_t * p,
                           bool has_loc,
                           float dist,
                           float lon, float lat, float alt,
                           uint8_t zone, double gx, double gy)
{
    lv_obj_set_hidden(p->root, false);
    lv_label_set_text_fmt(p->dist_label, "%.1fm", (double)dist);
    lv_obj_set_hidden(p->alt_row, !has_loc);
    lv_obj_set_hidden(p->lon_row, !has_loc);
    lv_obj_set_hidden(p->lat_row, !has_loc);
    if(has_loc) {
        char lon_str[48];
        char lat_str[48];
        rg_state_coord_to_dms(lon, true, lon_str, sizeof(lon_str));
        rg_state_coord_to_dms(lat, false, lat_str, sizeof(lat_str));
        lv_label_set_text_fmt(p->alt_val_label, ":%.1fm  ", (double)alt);
        lv_label_set_text(p->lon_label, lon_str);
        lv_label_set_text_fmt(p->gauss_y_label, "%u %.2f", (unsigned)zone, gy);
        lv_label_set_text(p->lat_label, lat_str);
        lv_label_set_text_fmt(p->gauss_x_label, "   %.2f", gx);
    }
}

/* 测距结果通知：targetCount 1=只显示首目标卡，2=首末两卡都显示；
 * 其它值（含 0）视为测距失败——首卡显示 "FFFFm" 哨兵占位并隐藏坐标行 */
void rg_osd_set_range_data(rg_osd_view_t * v, const UiNotificationRangeData * data)
{
    if(v == NULL || data == NULL) return;
    bool has_loc = (data->hasLocation != 0U);
    if(data->targetCount == 1U) {
        populate_plate(&v->plate1, has_loc,
                       data->firstDistance, data->firstLongitude, data->firstLatitude,
                       data->firstAltitude, data->firstGaussZone, data->firstGaussX, data->firstGaussY);
        lv_obj_set_hidden(v->plate2.root, true);
    } else if(data->targetCount == 2U) {
        populate_plate(&v->plate1, has_loc,
                       data->firstDistance, data->firstLongitude, data->firstLatitude,
                       data->firstAltitude, data->firstGaussZone, data->firstGaussX, data->firstGaussY);
        populate_plate(&v->plate2, has_loc,
                       data->lastDistance, data->lastLongitude, data->lastLatitude,
                       data->lastAltitude, data->lastGaussZone, data->lastGaussX, data->lastGaussY);
    } else {
        lv_obj_set_hidden(v->plate1.root, false);
        lv_obj_set_hidden(v->plate2.root, true);
        lv_label_set_text(v->plate1.dist_label, "FFFFm");
        lv_obj_set_hidden(v->plate1.alt_row, true);
        lv_obj_set_hidden(v->plate1.lon_row, true);
        lv_obj_set_hidden(v->plate1.lat_row, true);
    }
}

/* 连续测距倒计时：seconds==0 表示倒计时结束/未开启，隐藏整个盒 */
void rg_osd_set_range_countdown(rg_osd_view_t * v, uint16_t seconds)
{
    if(v == NULL || v->range_countdown_box == NULL) return;
    if(seconds == 0U) {
        lv_obj_set_hidden(v->range_countdown_box, true);
        return;
    }
    int hrs = (int)(seconds / 3600U);
    int mins = (int)((seconds % 3600U) / 60U);
    int secs = (int)(seconds % 60U);
    lv_label_set_text_fmt(v->range_countdown_label, "%02d:%02d:%02d", hrs, mins, secs);
    lv_obj_set_hidden(v->range_countdown_box, false);
}

void rg_osd_set_capture(rg_osd_view_t * v, uint8_t action)
{
    if(v == NULL || v->snap_icon == NULL) return;
    lv_obj_set_hidden(v->snap_icon, action == 0U);
}

/* 录制计时刷新：record_box 在 layer_top 上跨屏可见，每次按"当前活动屏"
 * 重定位——主屏用 HUD 坐标（framed 让开左边条），其它屏退到左上角 (10,10)；
 * seconds<0 约定为"未在录制"，隐藏计时盒 */
void rg_osd_set_record(rg_osd_view_t * v, const rg_state_t * st, int32_t seconds)
{
    if(v == NULL || st == NULL || v->record_box == NULL) return;
    bool on_main = (lv_screen_active() == v->main_screen);
    int32_t rx = on_main ? (st->framed_mode ? RG_RECORD_X_FRAMED : RG_RECORD_X_FULL) : 10;
    int32_t ry = on_main ? RG_RECORD_Y : 10;
    lv_obj_set_pos(v->record_box, rx, ry);

    if(seconds < 0) {
        lv_obj_set_hidden(v->record_box, true);
        return;
    }
    int hrs = (int)(seconds / 3600);
    int mins = (int)((seconds % 3600) / 60);
    int secs = (int)(seconds % 60);
    lv_label_set_text_fmt(v->record_label, "%02d:%02d:%02d", hrs, mins, secs);
    lv_obj_set_hidden(v->record_box, false);
}

/*
 * status_bar_view.c —— ZK1756 状态栏与全局 OSD 叠加的 LVGL 构建/刷新实现。
 *
 * 呈现内容：底部状态栏（flex 横排各项 + 右侧日期时间电池）、右上测距读数框、
 *           OSD-Off 极简屏（仅测距框）、top 层分划板/录像/抓拍叠加。
 * 交互关系：ipc/zk_ipc_bridge.c 按通知类型调用 set_*；时钟回调刷日期时间；
 *           本文件只读 state 做摘要，不发起任何 IPC。
 * 生命周期：init 建树（top 层对象跨屏常驻）；deinit 显式删除 top 层对象
 *           与 OSD-Off 屏 —— 它们不随 main_screen 销毁，漏删即泄漏。
 */
#include "ui/products/zk1756/views/status_bar_view.h"
#include "ui/base/image_path.h"
#include "ui/products/zk1756/resources/font_table.h"
#include "ui/products/zk1756/views/components.h"
#include "ui/products/zk1756/views/layout_metrics.h"
#include "ui/products/zk1756/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>

#define ZK_YARDS_PER_METER 1.09361f /* 米 → 码换算系数（测距单位切换用） */

/* 状态栏统一文字样式：内容自适应尺寸 + 白色不透明 */
static void style_status_label(lv_obj_t * lbl, const lv_font_t * font)
{
    lv_obj_set_size(lbl, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_align(lbl, LV_ALIGN_CENTER);
    lv_obj_set_style_text_color(lbl, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_opa(lbl, 255, 0);
    lv_obj_set_style_text_font(lbl, font, 0);
}

void zk_status_bar_view_init(zk_status_bar_view_t * v, lv_obj_t * main_screen)
{
    if(v == NULL || main_screen == NULL) return;
    memset(v, 0, sizeof(*v));

    /* 1. lv_layer_top() 上的 3 个分划板叠加层（底层 index 0..2） */
    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        v->reticle_overlay_boxes[i] = zk_panel_create(lv_layer_top());
        lv_obj_set_align(v->reticle_overlay_boxes[i], LV_ALIGN_TOP_LEFT);
        lv_obj_set_hidden(v->reticle_overlay_boxes[i], true);
        /* 压到 top 层最底部：保证录像指示/抓拍等后建叠加始终盖在分划板之上 */
        lv_obj_move_to_index(v->reticle_overlay_boxes[i], (int32_t)i);

        v->reticle_overlay_images[i] = lv_image_create(v->reticle_overlay_boxes[i]);
        lv_obj_set_align(v->reticle_overlay_images[i], LV_ALIGN_TOP_LEFT);
    }

    /* 2. 主屏底部状态栏 */
    v->bar = zk_panel_create(main_screen);
    lv_obj_set_size(v->bar, lv_pct(100), ZK_STATUS_BAR_H);
    lv_obj_align(v->bar, LV_ALIGN_BOTTOM_MID, 0, 0);

    v->items = zk_panel_create(v->bar);
    lv_obj_set_size(v->items, LV_SIZE_CONTENT, lv_pct(100));
    lv_obj_set_flex_flow(v->items, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->items, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_left(v->items, ZK_STATUS_PAD_L, 0);
    lv_obj_set_style_pad_column(v->items, ZK_STATUS_PAD_COL, 0);

    /* SD 项 */
    v->sd_item = zk_panel_create(v->items);
    lv_obj_set_size(v->sd_item, LV_SIZE_CONTENT, lv_pct(100));
    lv_obj_set_flex_flow(v->sd_item, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->sd_item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    /* 恢复 LVGL 默认主题 PAD_SMALL 列间距，与老 ui_panel_create 保持一致 */
    lv_obj_remove_local_style_prop(v->sd_item, LV_STYLE_PAD_COLUMN, LV_PART_MAIN | LV_STATE_DEFAULT);

    v->sd_icon = lv_image_create(v->sd_item);
    lv_image_set_src(v->sd_icon, IMAGES_PATH "SD.png");
    lv_obj_set_align(v->sd_icon, LV_ALIGN_CENTER);

    v->sd_label = lv_label_create(v->sd_item);
    style_status_label(v->sd_label, zk_fonts()->semibold_24);
    lv_label_set_text(v->sd_label, "0.0G");

    /* 伪彩与图像模式并排成组，原尺寸显示，组内间距小于状态项间距 */
    v->polarity_item = zk_panel_create(v->items);
    lv_obj_set_size(v->polarity_item, LV_SIZE_CONTENT, lv_pct(100));
    lv_obj_set_flex_flow(v->polarity_item, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->polarity_item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->polarity_item, ZK_STATUS_MODE_GAP, 0);
    v->polarity_icon = lv_image_create(v->polarity_item);
    lv_image_set_src(v->polarity_icon, IMAGES_PATH "HOT-W.png");
    lv_obj_set_align(v->polarity_icon, LV_ALIGN_CENTER);

    v->image_scene_icon = lv_image_create(v->polarity_item);
    lv_image_set_src(v->image_scene_icon, IMAGES_PATH "SCENE-SOFT.png");
    lv_obj_set_align(v->image_scene_icon, LV_ALIGN_CENTER);

    /* 枪型 + 默认距离项 */
    v->gun_item = zk_panel_create(v->items);
    lv_obj_set_size(v->gun_item, LV_SIZE_CONTENT, lv_pct(100));
    lv_obj_set_flex_flow(v->gun_item, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->gun_item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    /* 恢复 LVGL 默认主题 PAD_SMALL 列间距，与老 ui_panel_create 保持一致 */
    lv_obj_remove_local_style_prop(v->gun_item, LV_STYLE_PAD_COLUMN, LV_PART_MAIN | LV_STATE_DEFAULT);

    v->gun_label = lv_label_create(v->gun_item);
    style_status_label(v->gun_label, zk_fonts()->semibold_24);
    lv_label_set_text(v->gun_label, "G1");

    v->distance_label = lv_label_create(v->gun_item);
    style_status_label(v->distance_label, zk_fonts()->semibold_24);
    lv_label_set_text(v->distance_label, "");
    lv_obj_set_style_radius(v->distance_label, 4, 0);
    lv_obj_set_style_border_color(v->distance_label, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_border_opa(v->distance_label, 255, 0);
    lv_obj_set_style_border_width(v->distance_label, 1, 0);

    /* 变倍项 */
    v->zoom_item = zk_panel_create(v->items);
    lv_obj_set_size(v->zoom_item, ZK_STATUS_ZOOM_W, lv_pct(100));

    v->zoom_icon = lv_image_create(v->zoom_item);
    lv_image_set_src(v->zoom_icon, IMAGES_PATH "Enlarge.png");
    lv_obj_set_size(v->zoom_icon, ZK_STATUS_ZOOM_BOX, ZK_STATUS_ZOOM_BOX);
    lv_obj_align(v->zoom_icon, LV_ALIGN_LEFT_MID, 0, 0);

    v->zoom_panel = zk_panel_create(v->zoom_item);
    lv_obj_set_size(v->zoom_panel, ZK_STATUS_ZOOM_BOX, ZK_STATUS_ZOOM_BOX);
    lv_obj_align(v->zoom_panel, LV_ALIGN_LEFT_MID, ZK_STATUS_ZOOM_BOX_X, 0);
    lv_obj_set_style_radius(v->zoom_panel, 4, 0);
    lv_obj_set_style_border_color(v->zoom_panel, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_border_opa(v->zoom_panel, 255, 0);
    lv_obj_set_style_border_width(v->zoom_panel, 1, 0);

    v->zoom_label = lv_label_create(v->zoom_panel);
    style_status_label(v->zoom_label, zk_fonts()->semibold_18);
    lv_label_set_text(v->zoom_label, "1X");

    /* WiFi 项 */
    v->wifi_item = zk_panel_create(v->items);
    lv_obj_set_size(v->wifi_item, LV_SIZE_CONTENT, lv_pct(100));
    v->wifi_icon = lv_image_create(v->wifi_item);
    lv_image_set_src(v->wifi_icon, IMAGES_PATH "WiFi.png");
    /* 初始按"关闭"灰显：recolor 30% 压暗，开/关切换只改 opa 不换图 */
    lv_obj_set_style_image_recolor_opa(v->wifi_icon, LV_OPA_30, LV_PART_MAIN);
    lv_obj_set_align(v->wifi_icon, LV_ALIGN_CENTER);

    /* 右侧日期/时间/电池盒 */
    v->battery_box = zk_panel_create(v->bar);
    lv_obj_set_size(v->battery_box, LV_SIZE_CONTENT, lv_pct(100));
    lv_obj_align(v->battery_box, LV_ALIGN_RIGHT_MID, ZK_STATUS_BAT_PAD_R, 0);
    lv_obj_set_flex_flow(v->battery_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->battery_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    /* 恢复 LVGL 默认主题 PAD_SMALL 列间距，与老 ui_panel_create 保持一致 */
    lv_obj_remove_local_style_prop(v->battery_box, LV_STYLE_PAD_COLUMN, LV_PART_MAIN | LV_STATE_DEFAULT);

    v->date_item = zk_panel_create(v->battery_box);
    v->date_label = lv_label_create(v->date_item);
    style_status_label(v->date_label, zk_fonts()->semibold_24);
    lv_label_set_text(v->date_label, "25/06/25");

    v->time_item = zk_panel_create(v->battery_box);
    v->time_label = lv_label_create(v->time_item);
    style_status_label(v->time_label, zk_fonts()->semibold_24);
    lv_label_set_text(v->time_label, "16:00");

    v->battery_icon = lv_image_create(v->battery_box);
    lv_image_set_src(v->battery_icon, IMAGES_PATH "Battery1.png");
    lv_obj_set_align(v->battery_icon, LV_ALIGN_CENTER);

    /* 3. 主屏右上角测距读数框 */
    v->range_readout = zk_panel_create(main_screen);
    lv_obj_set_size(v->range_readout, ZK_RANGE_BOX_W, ZK_RANGE_BOX_H);
    lv_obj_align(v->range_readout, LV_ALIGN_TOP_RIGHT, ZK_RANGE_BOX_X, ZK_RANGE_BOX_Y);
    /* 默认隐藏；收到测距仪开启状态通知（state==1）时由 bridge 置显，测距结果通知只更新数值 */
    lv_obj_set_hidden(v->range_readout, true);

    v->range_label = lv_label_create(v->range_readout);
    lv_obj_set_size(v->range_label, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_align(v->range_label, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(v->range_label, "----M");
    lv_obj_set_style_text_color(v->range_label, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(v->range_label, zk_fonts()->regular_24, 0);

    /* 4. OSD-Off 极简屏（原 ui_Temp） */
    /* 独立 screen（父为 NULL），全透明以透出底层视频，仅保留测距读数 */
    v->osd_off_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->osd_off_screen, false);
    lv_obj_set_style_bg_color(v->osd_off_screen, lv_color_hex(ZK_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(v->osd_off_screen, 0, 0);

    v->osd_off_range_box = zk_panel_create(v->osd_off_screen);
    lv_obj_set_size(v->osd_off_range_box, ZK_RANGE_BOX_W, ZK_RANGE_BOX_H);
    lv_obj_align(v->osd_off_range_box, LV_ALIGN_TOP_RIGHT, ZK_RANGE_BOX_X, ZK_RANGE_BOX_Y);
    lv_obj_set_hidden(v->osd_off_range_box, true);

    v->osd_off_range_label = lv_label_create(v->osd_off_range_box);
    lv_obj_set_size(v->osd_off_range_label, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_align(v->osd_off_range_label, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(v->osd_off_range_label, "----M");
    lv_obj_set_style_text_color(v->osd_off_range_label, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(v->osd_off_range_label, zk_fonts()->regular_24, 0);

    /* 5. lv_layer_top() 录像指示与抓拍提示 */
    v->record_indicator = zk_panel_create(lv_layer_top());
    lv_obj_align(v->record_indicator, LV_ALIGN_TOP_RIGHT, ZK_RECORD_X, ZK_RECORD_Y);
    lv_obj_set_flex_flow(v->record_indicator, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->record_indicator, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(v->record_indicator, 10, 0);
    lv_obj_set_hidden(v->record_indicator, true);

    v->record_icon = lv_image_create(v->record_indicator);
    lv_image_set_src(v->record_icon, IMAGES_PATH "record.png");

    v->record_time_box = zk_panel_create(v->record_indicator);
    v->record_time_label = lv_label_create(v->record_time_box);
    style_status_label(v->record_time_label, zk_fonts()->regular_24);
    lv_label_set_text(v->record_time_label, "00:00:00");

    v->snapshot_image = lv_image_create(lv_layer_top());
    lv_image_set_src(v->snapshot_image, IMAGES_PATH "snap.png");
    lv_obj_align(v->snapshot_image, LV_ALIGN_TOP_LEFT, ZK_SNAP_X, ZK_SNAP_Y);
    lv_obj_set_hidden(v->snapshot_image, true);
}

void zk_status_bar_view_deinit(zk_status_bar_view_t * v)
{
    if(v == NULL) return;

    /* top 层对象与独立 screen 不随 main_screen 销毁，必须逐个显式删除；
     * 删 box 即连带删除其子 image，两个句柄一并置空 */
    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(v->reticle_overlay_boxes[i] != NULL) {
            lv_obj_delete(v->reticle_overlay_boxes[i]);
            v->reticle_overlay_boxes[i] = NULL;
            v->reticle_overlay_images[i] = NULL;
        }
    }
    if(v->record_indicator != NULL) {
        lv_obj_delete(v->record_indicator);
        v->record_indicator = NULL;
    }
    if(v->snapshot_image != NULL) {
        lv_obj_delete(v->snapshot_image);
        v->snapshot_image = NULL;
    }
    if(v->osd_off_screen != NULL) {
        lv_obj_delete(v->osd_off_screen);
        v->osd_off_screen = NULL;
    }
    memset(v, 0, sizeof(*v));
}

/* 伪彩图标：9 个下标一一对应协议 9 种伪彩模式（末尾彩虹），越界保持原图 */
void zk_status_bar_set_polarity(zk_status_bar_view_t * v, uint8_t color_mode)
{
    static const char * const k_icons[] = {
        IMAGES_PATH "HOT-W.png", IMAGES_PATH "HOT-B.png",
        IMAGES_PATH "HOT-I.png", IMAGES_PATH "HOT-Y.png",
        IMAGES_PATH "HOT-G.png", IMAGES_PATH "HOT-R.png",
        IMAGES_PATH "HOT-H.png", IMAGES_PATH "HOT-O.png",
        IMAGES_PATH "HOT-RB.png",
    };
    if(v == NULL || v->polarity_icon == NULL) return;
    if(color_mode < sizeof(k_icons) / sizeof(k_icons[0])) {
        lv_image_set_src(v->polarity_icon, k_icons[color_mode]);
    }
}

void zk_status_bar_set_image_scene(zk_status_bar_view_t * v, uint8_t mode)
{
    static const char * const k_icons[ZK_IMAGE_SCENE_MAX] = {
        IMAGES_PATH "SCENE-SOFT.png", IMAGES_PATH "SCENE-SHARP.png",
        IMAGES_PATH "SCENE-H.png", IMAGES_PATH "SCENE-R.png",
    };
    if(v == NULL || v->image_scene_icon == NULL) return;
    if(mode < sizeof(k_icons) / sizeof(k_icons[0])) {
        lv_image_set_src(v->image_scene_icon, k_icons[mode]);
    }
}

void zk_status_bar_set_zoom(zk_status_bar_view_t * v, float value, uint8_t decimal_places)
{
    if(v == NULL || v->zoom_label == NULL) return;
    lv_label_set_text_fmt(v->zoom_label, "%.*fX", (int)decimal_places, (double)value);
}

/* WiFi 开/关不换图：开=不染色（原色），关=recolor 30% 灰显 */
void zk_status_bar_set_wifi(zk_status_bar_view_t * v, bool enabled)
{
    if(v == NULL || v->wifi_icon == NULL) return;
    lv_obj_set_style_image_recolor_opa(v->wifi_icon,
                                       enabled ? LV_OPA_0 : LV_OPA_30,
                                       LV_PART_MAIN);
}

/* 电池：仅按 percent 四档换图；status/level_mode 协议字段暂不参与显示 */
void zk_status_bar_set_battery(zk_status_bar_view_t * v, uint8_t status, uint8_t level_mode, uint8_t percent)
{
    (void)status;
    (void)level_mode;
    if(v == NULL || v->battery_icon == NULL) return;
    if(percent >= 75U) {
        lv_image_set_src(v->battery_icon, IMAGES_PATH "Battery4.png");
    } else if(percent >= 50U) {
        lv_image_set_src(v->battery_icon, IMAGES_PATH "Battery3.png");
    } else if(percent >= 25U) {
        lv_image_set_src(v->battery_icon, IMAGES_PATH "Battery2.png");
    } else {
        lv_image_set_src(v->battery_icon, IMAGES_PATH "Battery1.png");
    }
}

/* SD 剩余容量：形参 remain_mb 单位为 MB（当前协议直推 sdAvailableGB 由 bridge 直接格式化，本接口暂未调用）；card_state 暂不参与 */
void zk_status_bar_set_sd(zk_status_bar_view_t * v, uint8_t card_state, uint32_t remain_mb)
{
    (void)card_state;
    if(v == NULL || v->sd_label == NULL) return;
    lv_label_set_text_fmt(v->sd_label, "%.1fG", (double)remain_mb / 1024.0);
}

/* 日期时间：1 秒时钟回调驱动；visible=false 时整项隐藏（OSD 日期开关） */
void zk_status_bar_set_datetime(zk_status_bar_view_t * v, const ui_datetime_t * dt, bool visible)
{
    if(v == NULL || dt == NULL) return;
    if(v->date_label != NULL) {
        lv_label_set_text_fmt(v->date_label, "%02d/%02d/%02d",
                              dt->year % 100, dt->month, dt->day);
    }
    if(v->time_label != NULL) {
        lv_label_set_text_fmt(v->time_label, "%02d:%02d", dt->hour, dt->minute);
    }
    if(v->date_item != NULL) lv_obj_set_hidden(v->date_item, !visible);
    if(v->time_item != NULL) lv_obj_set_hidden(v->time_item, !visible);
}

/* 测距读数：主屏与 OSD-Off 屏两份标签同步写，切屏后读数保持一致；
 * 无目标（target_count==0）显示 ----，unit 非 0 时米 → 码换算 */
void zk_status_bar_set_range(zk_status_bar_view_t * v, uint8_t target_count, float distance_m, uint8_t unit)
{
    if(v == NULL || v->range_label == NULL || v->osd_off_range_label == NULL) return;
    const char * suffix = (unit == 0U) ? "M" : "Y";
    if(target_count != 0U) {
        float val = (unit == 0U) ? distance_m : (distance_m * ZK_YARDS_PER_METER);
        lv_label_set_text_fmt(v->range_label, "%.1f%s", (double)val, suffix);
        lv_label_set_text_fmt(v->osd_off_range_label, "%.1f%s", (double)val, suffix);
    } else {
        lv_label_set_text_fmt(v->range_label, "----%s", suffix);
        lv_label_set_text_fmt(v->osd_off_range_label, "----%s", suffix);
    }
}

/* 枪型 + 主距离摘要：G 编号对外从 1 起（内部下标 +1）；
 * default_idx 越界时兜底取第 0 条，防止脏状态导致越界读 */
void zk_status_bar_update_reticle_summary(zk_status_bar_view_t * v, const zk_state_t * st)
{
    if(v == NULL || st == NULL) return;
    if(v->gun_label != NULL) {
        lv_label_set_text_fmt(v->gun_label, "G%u", (unsigned)(st->reticle.cur_gun + 1U));
    }
    const zk_reticle_gun_t * gun = zk_reticle_cur_gun_const(&st->reticle);
    if(v->distance_label != NULL && gun != NULL && gun->count > 0U) {
        uint8_t def_idx = (gun->default_idx < gun->count) ? gun->default_idx : 0U;
        lv_label_set_text_fmt(v->distance_label, "%u", (unsigned)gun->items[def_idx].dist);
    }
}

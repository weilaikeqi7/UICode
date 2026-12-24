/*
 * status_bar_view.h —— ZK1756 状态栏与全局 OSD 叠加视图。
 *
 * 呈现内容：主屏底部状态栏（SD/伪彩/图像模式/枪型距离/变倍/WiFi/日期时间/电池）、
 *           右上角测距读数框、OSD-Off 极简屏，以及 lv_layer_top() 上的
 *           分划板叠加层 / 录像指示 / 抓拍提示。
 * 交互关系：ipc/zk_ipc_bridge.c 收到变倍/伪彩/电池/SD/测距/录像/分划板等
 *           通知后调用对应 set_* 或直写叠加层句柄刷新；
 *           日期时间由 product_descriptor 的 1 秒时钟回调驱动。
 * 生命周期：zk_views_init 创建；top 层对象与 OSD-Off 屏不随 main_screen
 *           销毁，必须在 zk_status_bar_view_deinit 显式释放。
 */
#ifndef ZK1756_STATUS_BAR_VIEW_H
#define ZK1756_STATUS_BAR_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/zk1756/state/zk_state.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    /* 底部状态栏（挂在 main_screen） */
    lv_obj_t * bar;
    lv_obj_t * items;
    lv_obj_t * sd_item;
    lv_obj_t * sd_icon;
    lv_obj_t * sd_label;
    lv_obj_t * polarity_item;
    lv_obj_t * polarity_icon;
    lv_obj_t * image_scene_icon;
    lv_obj_t * gun_item;
    lv_obj_t * gun_label;
    lv_obj_t * distance_label;
    lv_obj_t * zoom_item;
    lv_obj_t * zoom_icon;
    lv_obj_t * zoom_panel;
    lv_obj_t * zoom_label;
    lv_obj_t * wifi_item;
    lv_obj_t * wifi_icon;

    lv_obj_t * battery_box;
    lv_obj_t * date_item;
    lv_obj_t * date_label;
    lv_obj_t * time_item;
    lv_obj_t * time_label;
    lv_obj_t * battery_icon;

    /* 主屏右上角测距读数框 */
    lv_obj_t * range_readout;
    lv_obj_t * range_label;

    /* OSD-Off 极简屏（原 ui_Temp）及测距读数框 */
    lv_obj_t * osd_off_screen;
    lv_obj_t * osd_off_range_box;
    lv_obj_t * osd_off_range_label;

    /* lv_layer_top() 全局常驻图层（销毁时显式释放，修复历史泄漏） */
    lv_obj_t * reticle_overlay_boxes[UI_MAX_DIVIDING_PLATES_NUM];
    lv_obj_t * reticle_overlay_images[UI_MAX_DIVIDING_PLATES_NUM];
    lv_obj_t * record_indicator;
    lv_obj_t * record_icon;
    lv_obj_t * record_time_box;
    lv_obj_t * record_time_label;
    lv_obj_t * snapshot_image;
} zk_status_bar_view_t;

/* 一次性建齐状态栏、测距框、OSD-Off 屏与 top 层叠加（初始多为隐藏态） */
void zk_status_bar_view_init(zk_status_bar_view_t * v, lv_obj_t * main_screen);
/* 显式释放 top 层叠加与 OSD-Off 屏：它们不随 main_screen 销毁 */
void zk_status_bar_view_deinit(zk_status_bar_view_t * v);

/* 以下 set_* 均为"通知 → 视图"单向刷新接口：只改显示，不回写 state、不发 IPC */
/* color_mode: 0..8（9 种伪彩模式，越界保持原图） */
void zk_status_bar_set_polarity(zk_status_bar_view_t * v, uint8_t color_mode);
/* mode: 0=柔和，1=锐利，2=H，3=R，越界保持原图 */
void zk_status_bar_set_image_scene(zk_status_bar_view_t * v, uint8_t mode);
/* value: 变倍数值；decimal_places: 小数位数 */
void zk_status_bar_set_zoom(zk_status_bar_view_t * v, float value, uint8_t decimal_places);
void zk_status_bar_set_wifi(zk_status_bar_view_t * v, bool enabled);
/* percent: 电量 0..100 按四档换图(<25 / 25..49 / 50..74 / >=75)；status/level_mode 暂未消费 */
void zk_status_bar_set_battery(zk_status_bar_view_t * v, uint8_t status, uint8_t level_mode, uint8_t percent);
/* remain_mb: SD 剩余容量（单位 MB，按 GB 一位小数显示）；card_state 暂未消费，当前接口未调用 */
void zk_status_bar_set_sd(zk_status_bar_view_t * v, uint8_t card_state, uint32_t remain_mb);
void zk_status_bar_set_datetime(zk_status_bar_view_t * v, const ui_datetime_t * dt, bool visible);
/* target_count: 有效目标数（0 显示 ----）；distance_m: 距离（单位米）；unit: 0=M, 非 0=Y */
void zk_status_bar_set_range(zk_status_bar_view_t * v, uint8_t target_count, float distance_m, uint8_t unit);
/* 枪型编号 + 主距离摘要：分划板状态变化（切换枪型/改距离）后由控制器调用 */
void zk_status_bar_update_reticle_summary(zk_status_bar_view_t * v, const zk_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_STATUS_BAR_VIEW_H */

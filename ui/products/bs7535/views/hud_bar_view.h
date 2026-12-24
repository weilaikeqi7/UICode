/*
 * hud_bar_view.h —— BS7535 方案A 顶部 HUD / 底部双模式状态栏 / 纯净屏 / Top层分划叠加。
 */
#ifndef BS7535_HUD_BAR_VIEW_H
#define BS7535_HUD_BAR_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/components.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 05 拍照与录像页底栏操作项（图标 + 名称 + 可选开关） */
typedef struct {
    lv_obj_t *  root;
    lv_obj_t *  icon;
    lv_obj_t *  label;
    bs_switch_t sw;   /* 仅录像项使用 */
} bs_cap_bar_item_t;

#define BS_BP_BAR_ITEM_COUNT 8U

/* 手动去坏点页专用精简界面的红外校准菜单（8 项全铺底栏；其余 OSD 隐藏，退出后按规则恢复） */
typedef struct {
    lv_obj_t *  root;
    lv_obj_t *  title_label;
    lv_obj_t *  value_box;
    lv_obj_t *  left_arrow;
    lv_obj_t *  value_label;
    lv_obj_t *  right_arrow;
    bs_switch_t sw;   /* 仅第 0 项（去坏点功能）使用 */
} bs_bp_bar_item_t;

typedef struct {
    /* TopBar (1280x64 @ y=0) */
    lv_obj_t * top_bar;
    bs_pill_t  mode_pill;
    lv_obj_t * range_label;
    bs_pill_t  countdown_pill;

    lv_obj_t * azimuth_box;
    lv_obj_t * azi_left_label;
    bs_pill_t  azi_center_pill;
    lv_obj_t * azi_right_label;

    lv_obj_t * top_right_box;
    lv_obj_t * rec_dot;
    lv_obj_t * rec_timer_label;
    lv_obj_t * camera_icon;

    /* BottomBar (1280x64 @ y=960) —— 实况模式(A01)与菜单模式(A02-A25)互斥切换 */
    lv_obj_t * bot_bar;

    /* 实况区 (A01，严禁显示 4 键提示) */
    lv_obj_t * live_bot_box;
    lv_obj_t * sd_icon;
    lv_obj_t * sd_label;
    lv_obj_t * ret_icon;
    lv_obj_t * ret_summary_label;
    lv_obj_t * wireless_icon;
    lv_obj_t * mode_sub_label;
    bs_pill_t  freeze_pill;
    lv_obj_t * bot_right_box;
    lv_obj_t * bot_datetime_label;
    lv_obj_t * bat_icon;
    lv_obj_t * bat_pct_label;

    /* 菜单底部条 (A02-A25) */
    lv_obj_t * menu_bot_box;
    lv_obj_t * menu_summary_label;

    /* 05 拍照与录像页底部条：仅 page==BS_PAGE_CAPTURE 时显示，两项可聚焦 */
    lv_obj_t *        cap_bot_box;
    bs_cap_bar_item_t cap_item_capture;
    bs_cap_bar_item_t cap_item_record;

    /* 手动去坏点页底部条：仅 page==BS_PAGE_IR_BADPIXEL 时显示，隐藏既有底栏摘要与日期电量 */
    lv_obj_t *        bp_bot_box;
    bs_bp_bar_item_t  bp_items[BS_BP_BAR_ITEM_COUNT];

    /* OSD-Off 极简透明屏（仅保留测距与倒计时，不含主 HUD/菜单） */
    lv_obj_t * osd_off_screen;
    lv_obj_t * osd_off_range_label;
    bs_pill_t  osd_off_countdown_pill;

    /* lv_layer_top() 3 槽 BMP 分划板物理叠加层 */
    lv_obj_t * reticle_overlay_boxes[UI_MAX_DIVIDING_PLATES_NUM];
    lv_obj_t * reticle_overlay_images[UI_MAX_DIVIDING_PLATES_NUM];
} bs_hud_bar_view_t;

void bs_hud_bar_view_init(bs_hud_bar_view_t * v, lv_obj_t * main_screen, const bs_state_t * st);
void bs_hud_bar_view_deinit(bs_hud_bar_view_t * v);
void bs_hud_bar_view_relocalize(bs_hud_bar_view_t * v, const bs_state_t * st);

/* 按最新 state 全量同步 TopBar/BottomBar/OSD-Off/分划叠加层显隐与文案 */
void bs_hud_bar_sync(bs_hud_bar_view_t * v, const bs_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_HUD_BAR_VIEW_H */

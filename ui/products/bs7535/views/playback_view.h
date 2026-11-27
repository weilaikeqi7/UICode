/*
 * playback_view.h —— BS7535 方案 5A 回放视图（4x2 纯 5:4 缩略图网格 + 筛选浮层 + A05 全屏播放器）。
 * 彻底移除旧版 10 行文字列表模式。
 */
#ifndef BS7535_PLAYBACK_VIEW_H
#define BS7535_PLAYBACK_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/views/layout_metrics.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *       card;
    lv_obj_t *       thumb_box; /* 严格 5:4 (280x224) */
    lv_obj_t *       thumb_img;
    lv_obj_t *       fallback_icon;
    bs_pill_t        type_badge;
    bs_pill_t        dur_pill;
    lv_obj_t *       name_label;
    lv_obj_t *       meta_label;
    ui_thumb_image_t img_slot;
} bs_pb_card_t;

typedef struct {
    lv_obj_t *   panel; /* 1232x862 @ (24, 82) */
    lv_obj_t *   info_title;
    bs_pill_t    del_mode_badge;
    lv_obj_t *   info_right;

    bs_button_t  btn_filter;
    bs_button_t  btn_refresh;
    bs_button_t  btn_del_mode;

    lv_obj_t *   grid; /* 1184x628, 4x2 */
    bs_pb_card_t cards[BS_PB_PAGE_SIZE_VAL];
    lv_obj_t *   empty_label;

    bs_button_t  btn_prev;
    lv_obj_t *   page_indicator;
    bs_button_t  btn_next;

    /* 精确筛选浮层 */
    lv_obj_t *   filter_popover;
    lv_obj_t *   filter_title;
    lv_obj_t *   filter_rows[8];
    lv_obj_t *   filter_names[8];
    lv_obj_t *   filter_vals[8];

    /* A05 全屏播放器（零暂停、零进度条、零按键提示） */
    lv_obj_t *   fullscreen_layer;
    lv_obj_t *   full_top_bar;
    lv_obj_t *   full_filename;
    lv_obj_t *   full_meta;
    lv_obj_t *   full_bot_bar;
    lv_obj_t *   full_dur;
    lv_obj_t *   full_size;
} bs_playback_view_t;

void bs_playback_view_init(bs_playback_view_t * v, lv_obj_t * main_screen, const bs_state_t * st);
void bs_playback_view_deinit(bs_playback_view_t * v);
void bs_playback_view_relocalize(bs_playback_view_t * v, const bs_state_t * st);

void bs_playback_release_all_thumbs(bs_playback_view_t * v);
void bs_playback_sync(bs_playback_view_t * v, const bs_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_PLAYBACK_VIEW_H */

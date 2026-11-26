/*
 * aux_cards_view.h —— BS7535 方案A 五张互斥辅助卡片/遮罩视图。
 *   1. NucStatusCard (A21)    2. CalibCard (A17)      3. DeviceInfoCard (A23)
 *   4. DistanceEditorCard(A11) 5. BadPixelCursorOverlay (A21 手动坏点十字准星)
 */
#ifndef BS7535_AUX_CARDS_VIEW_H
#define BS7535_AUX_CARDS_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/products/bs7535/state/bs_state.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t * nuc_card;
    lv_obj_t * nuc_title;
    lv_obj_t * nuc_bp_cnt;
    lv_obj_t * nuc_bp_thresh;
    lv_obj_t * nuc_hp_val;
    lv_obj_t * nuc_status;

    lv_obj_t * calib_card;
    lv_obj_t * calib_title;
    lv_obj_t * calib_guide;
    lv_obj_t * calib_bar;
    lv_obj_t * calib_stats;
    lv_obj_t * calib_hint;

    lv_obj_t * info_card;
    lv_obj_t * info_title;
    lv_obj_t * info_ver;
    lv_obj_t * info_ssid;
    lv_obj_t * info_pwd;
    lv_obj_t * info_url;

    lv_obj_t * dist_card;
    lv_obj_t * dist_title;
    lv_obj_t * dist_digit_boxes[4];
    lv_obj_t * dist_digit_labels[4];
    lv_obj_t * dist_hint;

    lv_obj_t * bp_cursor_layer;
    lv_obj_t * bp_cross_h;
    lv_obj_t * bp_cross_v;
    lv_obj_t * bp_cursor_hint;
} bs_aux_cards_view_t;

void bs_aux_cards_view_init(bs_aux_cards_view_t * v, lv_obj_t * main_screen);
void bs_aux_cards_view_deinit(bs_aux_cards_view_t * v);
void bs_aux_cards_show(bs_aux_cards_view_t * v, bs_aux_card_kind_t kind);
void bs_aux_cards_sync(bs_aux_cards_view_t * v, const bs_state_t * st,
                       const int dist_digits[4], uint8_t dist_active_digit);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_AUX_CARDS_VIEW_H */

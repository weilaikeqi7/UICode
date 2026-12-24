/*
 * hud_bar_view.c —— BS7535 方案A 统一 TopBar/BottomBar/OSD-Off/BMP 分划叠加视图实现。
 */
#include "ui/products/bs7535/views/hud_bar_view.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/bs_icons.h"
#include "ui/products/bs7535/views/layout_metrics.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static float wrap_360(float deg)
{
    while(deg < 0.0f) deg += 360.0f;
    while(deg >= 360.0f) deg -= 360.0f;
    return deg;
}

static const char * dir8_from_deg(float deg)
{
    static const char * const k_d[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    float a = wrap_360(deg);
    int idx = (int)((a + 22.5f) / 45.0f) & 7;
    return k_d[idx];
}

static const char * main_mode_key(uint8_t mode)
{
    if(mode == 0U) return "visible";
    if(mode == 1U) return "infrared";
    return "fusion";
}

/* ---- 05 拍照与录像页底栏操作项 ---- */

/* 每项固定宽度（图标 + 名称 + 可选开关），两项居中排布在底栏中部，避开左侧状态摘要与右侧日期/电量。
 * 左侧摘要区留足 416px 以容纳三语最长伪彩文案（含 Desert Yellow / Горяч. красн.）不截断省略号。 */
#define BS_CAP_BAR_ITEM_W      188
#define BS_CAP_BAR_ITEM_H      44
#define BS_CAP_BAR_ITEM_GAP    12
#define BS_CAP_BAR_ITEM_PAD    10
#define BS_CAP_BAR_W           (BS_CAP_BAR_ITEM_W * 2 + BS_CAP_BAR_ITEM_GAP)
#define BS_CAP_SUMMARY_W       416

static lv_obj_t * cap_bar_item_create(lv_obj_t * parent, bs_icon_id_t icon_id, const char * text,
                                      bs_cap_bar_item_t * it, int32_t x, bool with_switch)
{
    const bs_fonts_t * f = bs_fonts();
    lv_obj_t * root = bs_panel_create(parent);
    lv_obj_set_size(root, BS_CAP_BAR_ITEM_W, BS_CAP_BAR_ITEM_H);
    lv_obj_set_pos(root, x, 0);
    lv_obj_set_style_radius(root, BS_RADIUS_ROW, 0);
    lv_obj_set_style_border_width(root, BS_BORDER_THIN, 0);
    lv_obj_set_style_border_color(root, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);

    it->root = root;
    it->icon = bs_icon_create(root, icon_id, 24, 24, lv_color_hex(BS_COL_TEXT_SECONDARY));
    lv_obj_align(it->icon, LV_ALIGN_LEFT_MID, BS_CAP_BAR_ITEM_PAD, 0);

    it->label = lv_label_create(root);
    lv_obj_set_style_text_font(it->label, f->med_20, 0);
    lv_obj_set_style_text_color(it->label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(it->label, text ? text : "");
    lv_obj_align(it->label, LV_ALIGN_LEFT_MID, BS_CAP_BAR_ITEM_PAD + 24 + 8, 0);

    if(with_switch) {
        it->sw = bs_switch_create(root);
        lv_obj_align(it->sw.root, LV_ALIGN_RIGHT_MID, -BS_CAP_BAR_ITEM_PAD, 0);
    } else {
        it->sw.root = NULL;
        it->sw.knob = NULL;
    }
    return root;
}

/* 聚焦态样式：普通态透明底 + 弱描边，聚焦态主绿底 22% + 2px 主绿描边。 */
static void cap_bar_item_style(const bs_cap_bar_item_t * it)
{
    if(it == NULL || it->root == NULL) return;
    lv_obj_set_style_bg_opa(it->root, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(it->root, lv_color_hex(BS_COL_ACCENT), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(it->root, BS_OPA_ROW_FOCUS, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(it->root, BS_BORDER_FOCUS, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(it->root, lv_color_hex(BS_COL_ACCENT), LV_PART_MAIN | LV_STATE_FOCUSED);
}

/* ---- 手动去坏点页底栏 8 项紧凑操作条 ---- */
#define BS_BP_BAR_ITEM_W       150
#define BS_BP_BAR_ITEM_H       52
#define BS_BP_BAR_ITEM_GAP     8
#define BS_BP_BAR_W            (BS_BP_BAR_ITEM_W * 8 + BS_BP_BAR_ITEM_GAP * 7) /* 1256 <= 1280 */
#define BS_BP_SW_W             36
#define BS_BP_SW_H             18

static const char * const k_bp_label_keys[BS_BP_BAR_ITEM_COUNT] = {
    "bpEnable",
    "bpCenter",
    "bpThreshold",
    "bpMoveX",
    "bpMoveY",
    "bpRemove",
    "bpUndo",
    "bpClear",
};

static void bp_bar_item_create(lv_obj_t * parent, uint8_t idx, bs_bp_bar_item_t * it)
{
    const bs_fonts_t * f = bs_fonts();
    int32_t x = (int32_t)idx * (BS_BP_BAR_ITEM_W + BS_BP_BAR_ITEM_GAP);

    lv_obj_t * root = bs_panel_create(parent);
    lv_obj_set_size(root, BS_BP_BAR_ITEM_W, BS_BP_BAR_ITEM_H);
    lv_obj_set_pos(root, x, 0);
    lv_obj_set_style_radius(root, BS_RADIUS_ROW, 0);
    lv_obj_set_style_border_width(root, BS_BORDER_THIN, 0);
    lv_obj_set_style_border_color(root, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);

    it->root = root;
    it->title_label = lv_label_create(root);
    lv_obj_set_style_text_font(it->title_label, f->reg_14, 0);
    lv_obj_set_style_text_color(it->title_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_obj_set_style_text_align(it->title_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(it->title_label, ui_i18n_text(k_bp_label_keys[idx]));

    it->value_box = NULL;
    it->left_arrow = NULL;
    it->value_label = NULL;
    it->right_arrow = NULL;
    it->sw.root = NULL;
    it->sw.knob = NULL;
    it->sw.checked = false;

    if(idx == 0U) {
        lv_obj_align(it->title_label, LV_ALIGN_TOP_MID, 0, 4);
        it->sw = bs_switch_create_sized(root, BS_BP_SW_W, BS_BP_SW_H);
        lv_obj_align(it->sw.root, LV_ALIGN_BOTTOM_MID, 0, -5);
    } else if(idx == 2U || idx == 3U || idx == 4U) {
        lv_obj_align(it->title_label, LV_ALIGN_TOP_MID, 0, 4);
        it->value_box = bs_panel_create(root);
        lv_obj_set_size(it->value_box, LV_SIZE_CONTENT, 20);
        lv_obj_set_flex_flow(it->value_box, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(it->value_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(it->value_box, 6, 0);
        lv_obj_align(it->value_box, LV_ALIGN_BOTTOM_MID, 0, -4);

        it->left_arrow = bs_icon_create(it->value_box, BS_ICON_TRI_L, 8, 10, lv_color_hex(BS_COL_AMBER));
        it->value_label = lv_label_create(it->value_box);
        lv_obj_set_style_text_font(it->value_label, f->reg_14, 0);
        lv_obj_set_style_text_color(it->value_label, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
        lv_label_set_text(it->value_label, "");
        it->right_arrow = bs_icon_create(it->value_box, BS_ICON_TRI_R, 8, 10, lv_color_hex(BS_COL_AMBER));
        lv_obj_set_hidden(it->left_arrow, true);
        lv_obj_set_hidden(it->right_arrow, true);
    } else {
        lv_obj_align(it->title_label, LV_ALIGN_CENTER, 0, 0);
    }
}

static void bp_bar_sync_items(bs_hud_bar_view_t * v, const bs_state_t * st)
{
    const bs_fonts_t * f = bs_fonts();
    for(uint8_t i = 0; i < BS_BP_BAR_ITEM_COUNT; i++) {
        bs_bp_bar_item_t * it = &v->bp_items[i];
        if(it->root == NULL) continue;

        bool focused = (st->focus_row == i);
        bool is_value = (i == 2U || i == 3U || i == 4U);
        bool is_lock = st->lock_edit && focused && is_value;
        bool is_danger = (i == 7U);

        lv_label_set_text(it->title_label, ui_i18n_text(k_bp_label_keys[i]));

        if(is_lock) {
            lv_obj_set_style_bg_color(it->root, lv_color_hex(BS_COL_AMBER), 0);
            lv_obj_set_style_bg_opa(it->root, BS_OPA_ROW_LOCK, 0);
            lv_obj_set_style_border_color(it->root, lv_color_hex(BS_COL_AMBER), 0);
            lv_obj_set_style_border_width(it->root, BS_BORDER_FOCUS, 0);
        } else if(is_danger && focused) {
            lv_obj_set_style_bg_color(it->root, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_style_bg_opa(it->root, BS_OPA_ROW_DANGER, 0);
            lv_obj_set_style_border_color(it->root, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_style_border_width(it->root, BS_BORDER_FOCUS, 0);
        } else if(is_danger) {
            lv_obj_set_style_bg_color(it->root, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_style_bg_opa(it->root, BS_OPA_ROW_DANGER, 0);
            lv_obj_set_style_border_color(it->root, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_style_border_width(it->root, BS_BORDER_THIN, 0);
        } else if(focused) {
            lv_obj_set_style_bg_color(it->root, lv_color_hex(BS_COL_ACCENT), 0);
            lv_obj_set_style_bg_opa(it->root, BS_OPA_ROW_FOCUS, 0);
            lv_obj_set_style_border_color(it->root, lv_color_hex(BS_COL_ACCENT), 0);
            lv_obj_set_style_border_width(it->root, BS_BORDER_FOCUS, 0);
        } else {
            lv_obj_set_style_bg_opa(it->root, LV_OPA_TRANSP, 0);
            lv_obj_set_style_border_color(it->root, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);
            lv_obj_set_style_border_width(it->root, BS_BORDER_THIN, 0);
        }

        lv_obj_set_style_text_color(it->title_label,
                                    lv_color_hex(is_danger ? BS_COL_DANGER : BS_COL_TEXT_PRIMARY), 0);

        if(i == 0U) {
            bs_switch_set_checked(&it->sw, st->manual_bp_active);
        } else if(is_value) {
            if(i == 2U) {
                lv_label_set_text_fmt(it->value_label, "%u", (unsigned)st->bad_pixel_threshold);
            } else if(i == 3U) {
                lv_label_set_text(it->value_label, "← →");
            } else {
                lv_label_set_text(it->value_label, "↑ ↓");
            }
            lv_obj_set_hidden(it->left_arrow, !is_lock);
            lv_obj_set_hidden(it->right_arrow, !is_lock);
            lv_obj_set_style_text_font(it->value_label, is_lock ? f->med_16 : f->reg_14, 0);
            lv_obj_set_style_text_color(it->value_label,
                                        lv_color_hex(is_lock ? BS_COL_AMBER :
                                                     (focused ? BS_COL_ACCENT : BS_COL_TEXT_SECONDARY)),
                                        0);
        }
    }
}

void bs_hud_bar_view_init(bs_hud_bar_view_t * v, lv_obj_t * main_screen, const bs_state_t * st)
{
    if(v == NULL || main_screen == NULL) return;
    memset(v, 0, sizeof(*v));
    const bs_fonts_t * f = bs_fonts();

    /* ---- TopBar (1280x64 @ y=0) ---- */
    v->top_bar = bs_panel_create(main_screen);
    lv_obj_set_size(v->top_bar, BS_SCREEN_W, BS_TOP_BAR_H);
    lv_obj_set_pos(v->top_bar, 0, 0);
    lv_obj_set_style_bg_color(v->top_bar, lv_color_hex(BS_COL_HUD_BG), 0);
    lv_obj_set_style_bg_opa(v->top_bar, BS_OPA_HUD_BG, 0);
    lv_obj_set_style_border_side(v->top_bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(v->top_bar, 1, 0);
    lv_obj_set_style_border_color(v->top_bar, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);

    v->mode_pill = bs_pill_create(v->top_bar, BS_HUD_MODE_PILL_W, BS_HUD_MODE_PILL_H,
                                  BS_COL_ACCENT, BS_OPA_MODE_BADGE_BG, BS_COL_ACCENT, LV_OPA_COVER,
                                  ui_i18n_text("fusion"), f->med_20, BS_COL_ACCENT);
    lv_obj_align(v->mode_pill.root, LV_ALIGN_LEFT_MID, BS_HUD_PAD_X, 0);

    v->range_label = lv_label_create(v->top_bar);
    lv_obj_set_style_text_font(v->range_label, f->semi_32, 0);
    lv_obj_set_style_text_color(v->range_label, lv_color_hex(BS_COL_AMBER), 0);
    lv_label_set_text(v->range_label, "");
    lv_obj_align(v->range_label, LV_ALIGN_LEFT_MID, BS_HUD_PAD_X + BS_HUD_MODE_PILL_W + 18, 0);
    lv_obj_set_hidden(v->range_label, true);

    v->countdown_pill = bs_pill_create(v->top_bar, BS_HUD_COUNTDOWN_W, BS_HUD_COUNTDOWN_H,
                                       BS_COL_AMBER, BS_OPA_COUNTDOWN_BG, BS_COL_AMBER, LV_OPA_COVER,
                                       "0s", f->semi_20, BS_COL_AMBER);
    lv_obj_align(v->countdown_pill.root, LV_ALIGN_LEFT_MID, BS_HUD_PAD_X + BS_HUD_MODE_PILL_W + 240, 0);
    lv_obj_set_hidden(v->countdown_pill.root, true);

    /* Top Center Azimuth Ribbon */
    v->azimuth_box = bs_panel_create(v->top_bar);
    lv_obj_set_size(v->azimuth_box, 300, 40);
    lv_obj_align(v->azimuth_box, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_flex_flow(v->azimuth_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->azimuth_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->azimuth_box, 14, 0);

    v->azi_left_label = lv_label_create(v->azimuth_box);
    lv_obj_set_style_text_font(v->azi_left_label, f->med_20, 0);
    lv_obj_set_style_text_color(v->azi_left_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(v->azi_left_label, "NW 315");

    v->azi_center_pill = bs_pill_create(v->azimuth_box, BS_HUD_HEADING_PILL_W, BS_HUD_HEADING_PILL_H,
                                        BS_COL_ACCENT, BS_OPA_PILL_BG, BS_COL_ACCENT, LV_OPA_COVER,
                                        "N 000°", f->semi_20, BS_COL_ACCENT);

    v->azi_right_label = lv_label_create(v->azimuth_box);
    lv_obj_set_style_text_font(v->azi_right_label, f->med_20, 0);
    lv_obj_set_style_text_color(v->azi_right_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(v->azi_right_label, "NE 045");

    /* Top Right (Record + Snapshot Icon) */
    v->top_right_box = bs_panel_create(v->top_bar);
    lv_obj_set_size(v->top_right_box, 240, 40);
    lv_obj_align(v->top_right_box, LV_ALIGN_RIGHT_MID, -BS_HUD_PAD_X, 0);
    lv_obj_set_flex_flow(v->top_right_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->top_right_box, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->top_right_box, 12, 0);

    v->rec_dot = bs_icon_create(v->top_right_box, BS_ICON_REC_DOT, 18, 18, lv_color_hex(BS_COL_DANGER));
    v->rec_timer_label = lv_label_create(v->top_right_box);
    lv_obj_set_style_text_font(v->rec_timer_label, f->semi_24, 0);
    lv_obj_set_style_text_color(v->rec_timer_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(v->rec_timer_label, "00:00:00");
    lv_obj_set_hidden(v->rec_dot, true);
    lv_obj_set_hidden(v->rec_timer_label, true);

    v->camera_icon = bs_icon_create(v->top_right_box, BS_ICON_CAMERA,
                                    BS_HUD_CAM_ICON_W, BS_HUD_CAM_ICON_H,
                                    lv_color_hex(BS_COL_TEXT_PRIMARY));
    lv_obj_set_hidden(v->camera_icon, true);

    /* ---- BottomBar (1280x64 @ y=960) ---- */
    v->bot_bar = bs_panel_create(main_screen);
    lv_obj_set_size(v->bot_bar, BS_SCREEN_W, BS_BOT_BAR_H);
    lv_obj_set_pos(v->bot_bar, 0, BS_BOT_BAR_Y);
    lv_obj_set_style_bg_color(v->bot_bar, lv_color_hex(BS_COL_HUD_BG), 0);
    lv_obj_set_style_bg_opa(v->bot_bar, BS_OPA_HUD_BG, 0);
    lv_obj_set_style_border_side(v->bot_bar, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(v->bot_bar, 1, 0);
    lv_obj_set_style_border_color(v->bot_bar, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);

    /* 实况区 (A01: 无 4 键提示) */
    v->live_bot_box = bs_panel_create(v->bot_bar);
    lv_obj_set_size(v->live_bot_box, BS_SCREEN_W, BS_BOT_BAR_H);
    lv_obj_set_pos(v->live_bot_box, 0, 0);

    lv_obj_t * bot_left = bs_panel_create(v->live_bot_box);
    lv_obj_set_size(bot_left, 440, 40);
    lv_obj_align(bot_left, LV_ALIGN_LEFT_MID, BS_HUD_PAD_X, 0);
    lv_obj_set_flex_flow(bot_left, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bot_left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(bot_left, 12, 0);

    v->sd_icon = bs_icon_create(bot_left, BS_ICON_SD, 24, 24, lv_color_hex(BS_COL_ACCENT));
    v->sd_label = lv_label_create(bot_left);
    lv_obj_set_style_text_font(v->sd_label, f->med_24, 0);
    lv_obj_set_style_text_color(v->sd_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(v->sd_label, "30.1G (62%)");

    v->ret_icon = bs_icon_create(bot_left, BS_ICON_RETICLE_RING, 24, 24, lv_color_hex(BS_COL_TEXT_PRIMARY));
    v->ret_summary_label = lv_label_create(bot_left);
    lv_obj_set_style_text_font(v->ret_summary_label, f->med_24, 0);
    lv_obj_set_style_text_color(v->ret_summary_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(v->ret_summary_label, "G1/S1 300m");

    v->wireless_icon = bs_icon_create(bot_left, BS_ICON_WIFI, 24, 24, lv_color_hex(BS_COL_ACCENT));
    lv_obj_set_hidden(v->wireless_icon, true);

    lv_obj_t * bot_mid = bs_panel_create(v->live_bot_box);
    lv_obj_set_size(bot_mid, 380, 40);
    lv_obj_align(bot_mid, LV_ALIGN_LEFT_MID, 490, 0);
    lv_obj_set_flex_flow(bot_mid, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bot_mid, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(bot_mid, 14, 0);

    v->mode_sub_label = lv_label_create(bot_mid);
    lv_obj_set_style_text_font(v->mode_sub_label, f->med_24, 0);
    lv_obj_set_style_text_color(v->mode_sub_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(v->mode_sub_label, "白热 · ×1.0");

    v->freeze_pill = bs_pill_create(bot_mid, BS_HUD_FREEZE_W, BS_HUD_FREEZE_H,
                                    BS_COL_CYAN, BS_OPA_FREEZE_BG, BS_COL_CYAN, LV_OPA_COVER,
                                    ui_i18n_text("freezeTag"), f->semi_20, BS_COL_CYAN);
    lv_obj_set_hidden(v->freeze_pill.root, true);

    /* 菜单区底部条 (A02-A25，左侧业务摘要 + 复用顶部/右下常驻日期电量) */
    v->menu_bot_box = bs_panel_create(v->bot_bar);
    lv_obj_set_size(v->menu_bot_box, BS_SCREEN_W, BS_BOT_BAR_H);
    lv_obj_set_pos(v->menu_bot_box, 0, 0);
    lv_obj_set_hidden(v->menu_bot_box, true);

    v->menu_summary_label = lv_label_create(v->menu_bot_box);
    lv_obj_set_style_text_font(v->menu_summary_label, f->med_20, 0);
    lv_obj_set_style_text_color(v->menu_summary_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_long_mode(v->menu_summary_label, LV_LABEL_LONG_DOT);
    lv_obj_set_width(v->menu_summary_label, 860);
    lv_obj_align(v->menu_summary_label, LV_ALIGN_LEFT_MID, BS_HUD_PAD_X, 0);

    /* 05 拍照与录像页底部条：居中排布「[图标] 拍照」「[图标] 录像 [开关]」，左侧保留状态摘要，右侧保留日期/电量。
     * 两项是可聚焦胶囊，聚焦态与抽屉行一致（主绿底 22% + 2px 主绿描边）。 */
    v->cap_bot_box = bs_panel_create(v->bot_bar);
    lv_obj_set_size(v->cap_bot_box, BS_CAP_BAR_W, BS_CAP_BAR_ITEM_H);
    lv_obj_align(v->cap_bot_box, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_hidden(v->cap_bot_box, true);

    v->cap_item_capture.root = cap_bar_item_create(v->cap_bot_box, BS_ICON_CAMERA, ui_i18n_text("capture"),
                                                   &v->cap_item_capture, 0, false);
    v->cap_item_record.root = cap_bar_item_create(v->cap_bot_box, BS_ICON_RECORD, ui_i18n_text("record"),
                                                  &v->cap_item_record, BS_CAP_BAR_ITEM_W + BS_CAP_BAR_ITEM_GAP, true);

    /* 聚焦态样式：普通态透明底 + 弱描边，聚焦态主绿。 */
    cap_bar_item_style(&v->cap_item_capture);
    cap_bar_item_style(&v->cap_item_record);

    /* 手动去坏点页底部条：8 项水平铺满底栏，进入时隐藏既有底栏摘要与日期电量，退出后恢复。 */
    v->bp_bot_box = bs_panel_create(v->bot_bar);
    lv_obj_set_size(v->bp_bot_box, BS_BP_BAR_W, BS_BP_BAR_ITEM_H);
    lv_obj_align(v->bp_bot_box, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_hidden(v->bp_bot_box, true);
    for(uint8_t i = 0; i < BS_BP_BAR_ITEM_COUNT; i++) {
        bp_bar_item_create(v->bp_bot_box, i, &v->bp_items[i]);
    }

    /* BottomBar 右侧日期时间 + 电池图标/电量在实况、菜单、回放与校准屏常驻显示 */
    v->bot_right_box = bs_panel_create(v->bot_bar);
    lv_obj_set_size(v->bot_right_box, BS_HUD_BOTRIGHT_W, BS_HUD_BOTRIGHT_H);
    lv_obj_align(v->bot_right_box, LV_ALIGN_RIGHT_MID, -BS_HUD_PAD_X, 0);
    lv_obj_set_flex_flow(v->bot_right_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->bot_right_box, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->bot_right_box, 12, 0);

    v->bot_datetime_label = lv_label_create(v->bot_right_box);
    lv_obj_set_style_text_font(v->bot_datetime_label, f->reg_24, 0);
    lv_obj_set_style_text_color(v->bot_datetime_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(v->bot_datetime_label, "2026-11-16 18:20");

    v->bat_icon = bs_icon_create(v->bot_right_box, BS_ICON_BATTERY, 40, 22, lv_color_hex(BS_COL_ACCENT));
    v->bat_pct_label = lv_label_create(v->bot_right_box);
    lv_obj_set_style_text_font(v->bat_pct_label, f->semi_24, 0);
    lv_obj_set_style_text_color(v->bat_pct_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_text(v->bat_pct_label, "86%");

    /* ---- OSD-Off 极简透明屏 ---- */
    v->osd_off_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->osd_off_screen, false);
    lv_obj_set_style_bg_opa(v->osd_off_screen, LV_OPA_TRANSP, 0);

    v->osd_off_range_label = lv_label_create(v->osd_off_screen);
    lv_obj_set_style_text_font(v->osd_off_range_label, f->semi_32, 0);
    lv_obj_set_style_text_color(v->osd_off_range_label, lv_color_hex(BS_COL_AMBER), 0);
    lv_obj_align(v->osd_off_range_label, LV_ALIGN_TOP_RIGHT, -32, 24);
    lv_obj_set_hidden(v->osd_off_range_label, true);

    v->osd_off_countdown_pill = bs_pill_create(v->osd_off_screen, BS_HUD_COUNTDOWN_W, BS_HUD_COUNTDOWN_H,
                                               BS_COL_AMBER, BS_OPA_COUNTDOWN_BG, BS_COL_AMBER, LV_OPA_COVER,
                                               "0s", f->semi_20, BS_COL_AMBER);
    lv_obj_align(v->osd_off_countdown_pill.root, LV_ALIGN_TOP_RIGHT, -32, 70);
    lv_obj_set_hidden(v->osd_off_countdown_pill.root, true);

    /* ---- lv_layer_top() 3 槽 BMP 分划叠加裁剪视口 ---- */
    lv_obj_t * top = lv_layer_top();
    for(uint8_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        lv_obj_t * box = bs_panel_create(top);
        lv_obj_set_style_clip_corner(box, true, 0);
        lv_obj_set_hidden(box, true);
        lv_obj_t * img = lv_image_create(box);
        v->reticle_overlay_boxes[i] = box;
        v->reticle_overlay_images[i] = img;
    }

    bs_hud_bar_sync(v, st);
}

void bs_hud_bar_view_deinit(bs_hud_bar_view_t * v)
{
    if(v == NULL) return;
    for(uint8_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(v->reticle_overlay_boxes[i] != NULL) {
            lv_obj_delete(v->reticle_overlay_boxes[i]);
            v->reticle_overlay_boxes[i] = NULL;
            v->reticle_overlay_images[i] = NULL;
        }
    }
    if(v->osd_off_screen != NULL) {
        lv_obj_delete(v->osd_off_screen);
        v->osd_off_screen = NULL;
    }
    memset(v, 0, sizeof(*v));
}

void bs_hud_bar_view_relocalize(bs_hud_bar_view_t * v, const bs_state_t * st)
{
    bs_hud_bar_sync(v, st);
}

void bs_hud_bar_sync(bs_hud_bar_view_t * v, const bs_state_t * st)
{
    if(v == NULL || st == NULL) return;

    bool full_play = st->in_fullscreen_play;
    bool osd_vis = st->osd_all_on && !st->self_test_active && !full_play;
    bool is_bp = (st->page == BS_PAGE_IR_BADPIXEL);

    /* 红外手动去坏点页是专用精简界面：只有底栏校准菜单可见，
     * 顶部状态、计时、方位、拍摄指示以及姿态标尺全部隐藏。 */
    if(v->top_bar != NULL) lv_obj_set_hidden(v->top_bar, !osd_vis || is_bp);
    if(v->bot_bar != NULL) {
        bool bot_vis = osd_vis && (st->status_bar_on || is_bp || st->page == BS_PAGE_CAPTURE);
        lv_obj_set_hidden(v->bot_bar, !bot_vis);
    }

    /* 1. ModePill */
    if(v->mode_pill.label != NULL) {
        lv_label_set_text(v->mode_pill.label, ui_i18n_text(main_mode_key(st->main_mode)));
    }

    /* 2. 激光测距读数与倒计时 */
    const char * unit_s = (st->distance_unit == 0U) ? "m" : "yd";
    float scale = (st->distance_unit == 0U) ? 1.0f : 1.0936133f;
    bool show_range = st->lrf_power_on || (st->lrf_target_count > 0U);
    if(v->range_label != NULL) {
        lv_obj_set_hidden(v->range_label, !show_range);
        lv_obj_set_hidden(v->osd_off_range_label, !show_range);
        if(show_range) {
            char rbuf[48];
            if(st->lrf_target_count >= 2U) {
                snprintf(rbuf, sizeof(rbuf), "%.0f/%.0f%s",
                         (double)(st->lrf_first_dist * scale),
                         (double)(st->lrf_last_dist * scale),
                         unit_s);
            } else if(st->lrf_target_count == 1U) {
                snprintf(rbuf, sizeof(rbuf), "%.0f%s",
                         (double)(st->lrf_first_dist * scale), unit_s);
            } else {
                snprintf(rbuf, sizeof(rbuf), "----%s", unit_s);
            }
            lv_label_set_text(v->range_label, rbuf);
            lv_label_set_text(v->osd_off_range_label, rbuf);
        }
    }

    bool show_cd = (st->lrf_countdown_s > 0U);
    if(v->countdown_pill.root != NULL) {
        lv_obj_set_hidden(v->countdown_pill.root, !show_cd);
        lv_obj_set_hidden(v->osd_off_countdown_pill.root, !show_cd);
        if(show_cd) {
            lv_label_set_text_fmt(v->countdown_pill.label, "%us", (unsigned)st->lrf_countdown_s);
            lv_label_set_text_fmt(v->osd_off_countdown_pill.label, "%us", (unsigned)st->lrf_countdown_s);
        }
    }

    /* 3. 顶部方位角带（仅罗盘开启且有罗盘能力时显示） */
    bool show_azi = st->compass_on && (st->ability.compass > 0U);
    if(v->azimuth_box != NULL) {
        lv_obj_set_hidden(v->azimuth_box, !show_azi);
        if(show_azi) {
            int center = (int)lroundf(wrap_360(st->yaw_deg)) % 360;
            int left = (center + 315) % 360;
            int right = (center + 45) % 360;
            lv_label_set_text_fmt(v->azi_left_label, "%s %03d",
                                  dir8_from_deg((float)left), left);
            lv_label_set_text_fmt(v->azi_center_pill.label, "%s %03d°",
                                  dir8_from_deg((float)center), center);
            lv_label_set_text_fmt(v->azi_right_label, "%s %03d",
                                  dir8_from_deg((float)right), right);
        }
    }

    /* 4. 录制指示与拍照快门（图标显隐只由主控通知驱动） */
    bool rec_show = st->recording_visible && (st->record_sec >= 0);
    if(v->camera_icon != NULL) {
        lv_obj_set_hidden(v->camera_icon, !st->capture_active);
    }
    if(v->rec_dot != NULL && v->rec_timer_label != NULL) {
        lv_obj_set_hidden(v->rec_dot, !rec_show);
        lv_obj_set_hidden(v->rec_timer_label, !rec_show);
        if(rec_show) {
            int hh = st->record_sec / 3600;
            int mm = (st->record_sec % 3600) / 60;
            int ss = st->record_sec % 60;
            lv_label_set_text_fmt(v->rec_timer_label, "%02d:%02d:%02d", hh, mm, ss);
        }
    }

    /* 5. BottomBar：实况模式(A01) 与 菜单摘要(A02-A25) 互斥；
     *    05 拍照与录像页保留左侧菜单摘要并居中显示操作条；
     *    手动去坏点页独占整个底栏（临时隐藏既有状态摘要与日期/电量），退出后自动恢复。 */
    bool is_live = (st->page == BS_PAGE_LIVE);
    bool is_capture = (st->page == BS_PAGE_CAPTURE);
    if(v->live_bot_box != NULL) lv_obj_set_hidden(v->live_bot_box, !is_live);
    if(v->menu_bot_box != NULL) lv_obj_set_hidden(v->menu_bot_box, is_live || is_bp);
    if(v->bot_right_box != NULL) lv_obj_set_hidden(v->bot_right_box, is_bp);
    if(v->menu_summary_label != NULL) {
        lv_obj_set_width(v->menu_summary_label, is_capture ? BS_CAP_SUMMARY_W : 860);
    }
    if(v->cap_bot_box != NULL) {
        lv_obj_set_hidden(v->cap_bot_box, !is_capture);
        /* 文案跟随语言；录像开关 = 主控通知的录制状态（countUpTime>=0）。 */
        lv_label_set_text(v->cap_item_capture.label, ui_i18n_text("capture"));
        lv_label_set_text(v->cap_item_record.label, ui_i18n_text("record"));
        bs_switch_set_checked(&v->cap_item_record.sw, rec_show);
    }
    if(v->bp_bot_box != NULL) {
        lv_obj_set_hidden(v->bp_bot_box, !is_bp);
        if(is_bp) {
            bp_bar_sync_items(v, st);
        }
    }

    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&st->reticle);
    uint16_t prim_dist = 100U;
    if(gun != NULL && gun->count > 0U) {
        uint8_t idx = (gun->default_idx < gun->count) ? gun->default_idx : 0U;
        prim_dist = gun->items[idx].dist;
    }
    const char * pcolor_name = ui_i18n_text(bs_pseudo_color_key(st->pseudo_color));

    if(is_live) {
        lv_label_set_text_fmt(v->sd_label, "%.1fG (%u%%)",
                              (double)st->sd_avail_gb, (unsigned)st->sd_percent);

        bool ret_vis = st->reticle.visible;
        lv_obj_set_hidden(v->ret_icon, !ret_vis);
        lv_obj_set_hidden(v->ret_summary_label, !ret_vis);
        if(ret_vis && gun != NULL) {
            lv_label_set_text_fmt(v->ret_summary_label, "G%u/S%u %u%s",
                                  (unsigned)st->reticle.cur_gun + 1U,
                                  (unsigned)gun->style,
                                  (unsigned)prim_dist, unit_s);
        }

        if(st->wifi_on) {
            bs_icon_set_id(v->wireless_icon, BS_ICON_WIFI);
            lv_obj_set_hidden(v->wireless_icon, false);
        } else if(st->bt_on) {
            bs_icon_set_id(v->wireless_icon, BS_ICON_BT);
            lv_obj_set_hidden(v->wireless_icon, false);
        } else if(st->sle_on) {
            bs_icon_set_id(v->wireless_icon, BS_ICON_SLE);
            lv_obj_set_hidden(v->wireless_icon, false);
        } else {
            lv_obj_set_hidden(v->wireless_icon, true);
        }

        char zbuf[24];
        snprintf(zbuf, sizeof(zbuf), "×%.*f", (int)st->zoom_precision, (double)st->zoom_value);
        lv_label_set_text_fmt(v->mode_sub_label, "%s · %s", pcolor_name, zbuf);
        lv_obj_set_hidden(v->freeze_pill.root, !st->freeze_on);
        lv_label_set_text(v->freeze_pill.label, ui_i18n_text("freezeTag"));
    } else {
        char zbuf[24];
        snprintf(zbuf, sizeof(zbuf), "×%.*f", (int)st->zoom_precision, (double)st->zoom_value);
        if(st->page == BS_PAGE_COMPASS_CAL) {
            uint32_t tot = (st->compass_calib_total > 0U) ? st->compass_calib_total : 24U;
            uint32_t pts = (st->compass_calib_pts <= tot) ? st->compass_calib_pts : tot;
            char scbuf[32];
            if(pts >= tot && st->compass_calib_score <= 100U) {
                snprintf(scbuf, sizeof(scbuf), ui_i18n_text("calBotScoreFmt"), (unsigned)st->compass_calib_score);
            } else {
                snprintf(scbuf, sizeof(scbuf), "%s", ui_i18n_text("calBotWaitScore"));
            }
            lv_label_set_text_fmt(v->menu_summary_label, "%.1fG   CAL %u/%u PTS   %s",
                                  (double)st->sd_avail_gb, (unsigned)pts, (unsigned)tot, scbuf);
        } else {
            lv_label_set_text_fmt(v->menu_summary_label,
                                  is_capture ? "%.1fG  %s  G%u/S%u  %s" : "%.1fG   %s   G%u/S%u   %s",
                                  (double)st->sd_avail_gb,
                                  pcolor_name,
                                  (unsigned)st->reticle.cur_gun + 1U,
                                  gun != NULL ? (unsigned)gun->style : 1U,
                                  zbuf);
        }
    }

    /* BottomBar 右侧日期时间与电池状态在实况与菜单模式均常驻刷新 */
    lv_obj_set_hidden(v->bot_datetime_label, !st->osd_datetime_on);
    if(st->osd_datetime_on) {
        lv_label_set_text_fmt(v->bot_datetime_label, "%04d-%02d-%02d %02d:%02d",
                              (int)st->now.year, (int)st->now.month, (int)st->now.day,
                              (int)st->now.hour, (int)st->now.minute);
    }

    uint8_t bat_pct = (st->battery_percent > 100U) ? 100U : st->battery_percent;
    bool low_bat = (bat_pct < BS_LOW_BAT_ICON_PCT) && !st->ext_power;
    bs_icon_set_level(v->bat_icon, bat_pct);
    bs_icon_set_color(v->bat_icon,
                      lv_color_hex(low_bat ? BS_COL_DANGER : BS_COL_ACCENT));
    lv_obj_set_hidden(v->bat_pct_label, st->battery_display_mode == 0U);
    lv_obj_set_style_text_color(v->bat_pct_label,
                                lv_color_hex(low_bat ? BS_COL_DANGER : BS_COL_TEXT_PRIMARY), 0);
    if(low_bat) {
        lv_label_set_text_fmt(v->bat_pct_label, "%u%% !", (unsigned)bat_pct);
    } else {
        lv_label_set_text_fmt(v->bat_pct_label, "%u%%", (unsigned)bat_pct);
    }

    /* 6. 分划板 BMP 物理叠加层互斥避让 */
    bool hide_reticles = st->in_playback_page || st->in_fullscreen_play ||
                         st->self_test_active || (st->page == BS_PAGE_COMPASS_CAL) ||
                         is_bp;
    for(uint8_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(v->reticle_overlay_boxes[i] != NULL) {
            bool active = !hide_reticles && (st->reticle_overlay_state[i] != 0U);
            lv_obj_set_hidden(v->reticle_overlay_boxes[i], !active);
        }
    }
}

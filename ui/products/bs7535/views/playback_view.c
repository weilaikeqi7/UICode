/*
 * playback_view.c —— BS7535 方案 5A（4x2 纯 5:4 缩略图网格 + 筛选浮层 + A05 全屏播放器）实现。
 */
#include "ui/products/bs7535/views/playback_view.h"
#include "ui/kit/clock_timer.h"
#include "ui/kit/i18n.h"
#include "ui/kit/media_browser/media_paging.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/views/bs_icons.h"
#include "ui/products/bs7535/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static void format_size(int64_t bytes, char * out, size_t cap)
{
    if(bytes < 0) bytes = 0;
    if(bytes >= 1024LL * 1024LL) {
        snprintf(out, cap, "%.2fMB", (double)bytes / (1024.0 * 1024.0));
    } else if(bytes >= 1024LL) {
        snprintf(out, cap, "%.1fKB", (double)bytes / 1024.0);
    } else {
        snprintf(out, cap, "%lldB", (long long)bytes);
    }
}

static void format_ctime(uint32_t ts, char * out, size_t cap)
{
    time_t t = (time_t)ts;
    struct tm tm_val;
    memset(&tm_val, 0, sizeof(tm_val));
#if defined(_WIN32)
    if(localtime_s(&tm_val, &t) != 0) {
        snprintf(out, cap, "---- -- --:--:--");
        return;
    }
#else
    if(localtime_r(&t, &tm_val) == NULL) {
        snprintf(out, cap, "---- -- --:--:--");
        return;
    }
#endif
    snprintf(out, cap, "%04d-%02d-%02d %02d:%02d:%02d",
             tm_val.tm_year + 1900, tm_val.tm_mon + 1, tm_val.tm_mday,
             tm_val.tm_hour, tm_val.tm_min, tm_val.tm_sec);
}

void bs_playback_view_init(bs_playback_view_t * v, lv_obj_t * main_screen, const bs_state_t * st)
{
    if(v == NULL || main_screen == NULL) return;
    memset(v, 0, sizeof(*v));
    const bs_fonts_t * f = bs_fonts();

    /* ---- 中心面板 (1232x862 @ 24, 82) ---- */
    v->panel = bs_glass_box_create(main_screen, BS_PB_PANEL_W, BS_PB_PANEL_H,
                                   BS_COL_DRAWER_BG, BS_OPA_DRAWER_BG, BS_RADIUS_PANEL);
    lv_obj_set_pos(v->panel, BS_PB_PANEL_X, BS_PB_PANEL_Y);
    lv_obj_set_hidden(v->panel, true);

    /* InfoRow */
    v->info_title = lv_label_create(v->panel);
    lv_obj_set_style_text_font(v->info_title, f->med_22, 0);
    lv_obj_set_style_text_color(v->info_title, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_pos(v->info_title, BS_PB_PAD_X, BS_PB_INFO_Y);

    v->del_mode_badge = bs_pill_create(v->panel, 118, 30, BS_COL_DANGER, 46U,
                                       BS_COL_DANGER, LV_OPA_COVER,
                                       ui_i18n_text("pbDelBadge"), f->med_16, BS_COL_DANGER);
    lv_obj_set_pos(v->del_mode_badge.root, BS_PB_PAD_X + 270, BS_PB_INFO_Y - 2);
    lv_obj_set_hidden(v->del_mode_badge.root, true);

    v->info_right = lv_label_create(v->panel);
    lv_obj_set_style_text_font(v->info_right, f->reg_18, 0);
    lv_obj_set_style_text_color(v->info_right, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
    lv_obj_align(v->info_right, LV_ALIGN_TOP_RIGHT, -BS_PB_PAD_X, BS_PB_INFO_Y);

    /* ControlsRow: [筛选] [刷新] [删除模式] */
    v->btn_filter = bs_button_create(v->panel, 146, BS_PB_CTRL_H, ui_i18n_text("pbFilter"), false);
    lv_obj_set_pos(v->btn_filter.root, BS_PB_PAD_X, BS_PB_CTRL_Y);

    v->btn_refresh = bs_button_create(v->panel, 130, BS_PB_CTRL_H, ui_i18n_text("pbRefresh"), false);
    lv_obj_set_pos(v->btn_refresh.root, BS_PB_PAD_X + 162, BS_PB_CTRL_Y);

    v->btn_del_mode = bs_button_create(v->panel, 156, BS_PB_CTRL_H, ui_i18n_text("pbDelToggle"), false);
    lv_obj_set_pos(v->btn_del_mode.root, BS_PB_PANEL_W - BS_PB_PAD_X - 156, BS_PB_CTRL_Y);

    /* 4x2 纯 5:4 网格 */
    v->grid = bs_panel_create(v->panel);
    lv_obj_set_size(v->grid, BS_PB_GRID_W, BS_PB_GRID_H);
    lv_obj_set_pos(v->grid, BS_PB_PAD_X, BS_PB_GRID_Y);

    for(uint32_t i = 0; i < BS_PB_PAGE_SIZE_VAL; i++) {
        uint32_t col = i % BS_PB_GRID_COLS;
        uint32_t row = i / BS_PB_GRID_COLS;
        int32_t cx = (int32_t)col * (BS_PB_CARD_W + BS_PB_COL_GAP);
        int32_t cy = (int32_t)row * (BS_PB_CARD_H + BS_PB_ROW_GAP);

        bs_pb_card_t * c = &v->cards[i];
        c->card = lv_obj_create(v->grid);
        lv_obj_set_size(c->card, BS_PB_CARD_W, BS_PB_CARD_H);
        lv_obj_set_pos(c->card, cx, cy);
        lv_obj_set_scrollable(c->card, false);
        lv_obj_set_style_clip_corner(c->card, true, 0);
        lv_obj_set_style_radius(c->card, BS_RADIUS_CARD, 0);
        lv_obj_set_style_pad_all(c->card, 0, 0);
        lv_obj_set_style_outline_width(c->card, 0, 0);
        lv_obj_set_style_bg_color(c->card, lv_color_hex(BS_COL_CARD_BG), 0);
        lv_obj_set_style_bg_opa(c->card, BS_OPA_CARD_BG, 0);
        lv_obj_set_style_border_width(c->card, BS_BORDER_THIN, 0);
        lv_obj_set_style_border_color(c->card, lv_color_hex(BS_COL_BORDER_SUBTLE), 0);

        lv_obj_set_style_border_width(c->card, BS_BORDER_FOCUS, LV_PART_MAIN | LV_STATE_FOCUSED);
        lv_obj_set_style_border_color(c->card, lv_color_hex(BS_COL_ACCENT), LV_PART_MAIN | LV_STATE_FOCUSED);
        lv_obj_set_style_border_width(c->card, BS_BORDER_FOCUS, LV_PART_MAIN | LV_STATE_USER_1);
        lv_obj_set_style_border_color(c->card, lv_color_hex(BS_COL_DANGER), LV_PART_MAIN | LV_STATE_USER_1);

        /* 严格 5:4 图像区: 280 x 224 */
        c->thumb_box = bs_panel_create(c->card);
        lv_obj_set_size(c->thumb_box, BS_PB_THUMB_W, BS_PB_THUMB_H);
        lv_obj_set_pos(c->thumb_box, 0, 0);
        lv_obj_set_style_bg_color(c->thumb_box, lv_color_hex(BS_COL_SURFACE_DARK), 0);
        lv_obj_set_style_bg_opa(c->thumb_box, LV_OPA_COVER, 0);
        lv_obj_set_style_clip_corner(c->thumb_box, true, 0);

        c->fallback_icon = bs_icon_create(c->thumb_box, BS_ICON_PLAYBACK, 48, 48,
                                          lv_color_hex(BS_COL_TEXT_SECONDARY));
        lv_obj_center(c->fallback_icon);

        c->thumb_img = lv_image_create(c->thumb_box);
        lv_obj_set_size(c->thumb_img, BS_PB_THUMB_W, BS_PB_THUMB_H);
        lv_obj_set_pos(c->thumb_img, 0, 0);
        lv_image_set_inner_align(c->thumb_img, LV_IMAGE_ALIGN_COVER);
        lv_obj_set_hidden(c->thumb_img, true);

        c->type_badge = bs_pill_create(c->thumb_box, 72, 26, BS_COL_HUD_BG, 200U,
                                       BS_COL_ACCENT, LV_OPA_COVER,
                                       "VID", f->reg_14, BS_COL_ACCENT);
        lv_obj_set_pos(c->type_badge.root, 10, 10);

        c->dur_pill = bs_pill_create(c->thumb_box, 68, 26, BS_COL_HUD_BG, 200U,
                                     BS_COL_BORDER_SUBTLE, LV_OPA_COVER,
                                     "00:00", f->reg_14, BS_COL_TEXT_PRIMARY);
        lv_obj_set_pos(c->dur_pill.root, BS_PB_THUMB_W - 78, BS_PB_THUMB_H - 34);

        c->name_label = lv_label_create(c->card);
        lv_obj_set_style_text_font(c->name_label, f->med_16, 0);
        lv_obj_set_style_text_color(c->name_label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
        lv_label_set_long_mode(c->name_label, LV_LABEL_LONG_DOT);
        lv_obj_set_width(c->name_label, BS_PB_CARD_W - 24);
        lv_obj_set_pos(c->name_label, 12, BS_PB_THUMB_H + 10);

        c->meta_label = lv_label_create(c->card);
        lv_obj_set_style_text_font(c->meta_label, f->reg_14, 0);
        lv_obj_set_style_text_color(c->meta_label, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
        lv_label_set_long_mode(c->meta_label, LV_LABEL_LONG_DOT);
        lv_obj_set_width(c->meta_label, BS_PB_CARD_W - 24);
        lv_obj_set_pos(c->meta_label, 12, BS_PB_THUMB_H + 40);

        lv_obj_set_hidden(c->card, true);
    }

    v->empty_label = lv_label_create(v->grid);
    lv_obj_set_style_text_font(v->empty_label, f->med_22, 0);
    lv_obj_set_style_text_color(v->empty_label, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
    lv_obj_center(v->empty_label);
    lv_obj_set_hidden(v->empty_label, true);

    /* FootRow: 左侧「每页 N · 第 x / y 页」，右侧 [上一页][下一页]。
     * 页码文案含「每页」前缀、跨语言宽度可达 ~260px，放在两按钮之间必然与
     * 「下一页」重合，故左对齐到面板内边距处，按钮收紧靠右。 */
    v->btn_prev = bs_button_create(v->panel, 130, 44, ui_i18n_text("pbPrev"), false);
    lv_obj_set_pos(v->btn_prev.root, BS_PB_PANEL_W - BS_PB_PAD_X - 270, BS_PB_FOOT_Y);

    v->page_indicator = lv_label_create(v->panel);
    lv_obj_set_style_text_font(v->page_indicator, f->med_20, 0);
    lv_obj_set_style_text_color(v->page_indicator, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_obj_set_pos(v->page_indicator, BS_PB_PAD_X, BS_PB_FOOT_Y + 10);

    v->btn_next = bs_button_create(v->panel, 130, 44, ui_i18n_text("pbNext"), false);
    lv_obj_set_pos(v->btn_next.root, BS_PB_PANEL_W - BS_PB_PAD_X - 130, BS_PB_FOOT_Y);

    /* ---- FilterPopover ---- */
    v->filter_popover = bs_glass_box_create(v->panel, 420, 470,
                                            BS_COL_CARD_BG, LV_OPA_COVER, BS_RADIUS_PANEL);
    lv_obj_set_pos(v->filter_popover, BS_PB_PAD_X, BS_PB_GRID_Y);
    lv_obj_set_style_border_color(v->filter_popover, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_style_border_width(v->filter_popover, BS_BORDER_FOCUS, 0);
    lv_obj_set_hidden(v->filter_popover, true);

    v->filter_title = lv_label_create(v->filter_popover);
    lv_obj_set_style_text_font(v->filter_title, f->med_20, 0);
    lv_obj_set_style_text_color(v->filter_title, lv_color_hex(BS_COL_ACCENT), 0);
    lv_obj_set_pos(v->filter_title, 20, 16);

    for(uint32_t r = 0; r < 8U; r++) {
        lv_obj_t * row = lv_obj_create(v->filter_popover);
        lv_obj_set_size(row, 380, 44);
        lv_obj_set_pos(row, 20, 56 + (int32_t)r * 48);
        lv_obj_set_scrollable(row, false);
        lv_obj_set_style_radius(row, BS_RADIUS_ROW, 0);
        lv_obj_set_style_pad_all(row, 0, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(row, 0, 0);

        v->filter_names[r] = lv_label_create(row);
        lv_obj_set_style_text_font(v->filter_names[r], f->med_18, 0);
        lv_obj_set_style_text_color(v->filter_names[r], lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
        lv_obj_align(v->filter_names[r], LV_ALIGN_LEFT_MID, 12, 0);

        v->filter_vals[r] = lv_label_create(row);
        lv_obj_set_style_text_font(v->filter_vals[r], f->med_18, 0);
        lv_obj_set_style_text_color(v->filter_vals[r], lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
        lv_obj_align(v->filter_vals[r], LV_ALIGN_RIGHT_MID, -12, 0);

        v->filter_rows[r] = row;
    }

    /* ---- A05 全屏播放器（零暂停、零进度条、零按键提示） ---- */
    v->fullscreen_layer = bs_panel_create(main_screen);
    lv_obj_set_size(v->fullscreen_layer, BS_SCREEN_W, BS_SCREEN_H);
    lv_obj_set_pos(v->fullscreen_layer, 0, 0);
    lv_obj_set_hidden(v->fullscreen_layer, true);

    v->full_top_bar = bs_panel_create(v->fullscreen_layer);
    lv_obj_set_size(v->full_top_bar, BS_SCREEN_W, 56);
    lv_obj_set_style_bg_color(v->full_top_bar, lv_color_hex(BS_COL_HUD_BG), 0);
    lv_obj_set_style_bg_opa(v->full_top_bar, BS_OPA_FULLSCREEN_BAR, 0);
    v->full_filename = lv_label_create(v->full_top_bar);
    lv_obj_set_style_text_font(v->full_filename, f->med_20, 0);
    lv_obj_set_style_text_color(v->full_filename, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_label_set_long_mode(v->full_filename, LV_LABEL_LONG_DOT);
    lv_obj_set_width(v->full_filename, 700);
    lv_obj_align(v->full_filename, LV_ALIGN_LEFT_MID, 24, 0);

    v->full_meta = lv_label_create(v->full_top_bar);
    lv_obj_set_style_text_font(v->full_meta, f->reg_18, 0);
    lv_obj_set_style_text_color(v->full_meta, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
    lv_obj_align(v->full_meta, LV_ALIGN_RIGHT_MID, -24, 0);

    v->full_bot_bar = bs_panel_create(v->fullscreen_layer);
    lv_obj_set_size(v->full_bot_bar, BS_SCREEN_W, 56);
    lv_obj_set_pos(v->full_bot_bar, 0, BS_SCREEN_H - 56);
    lv_obj_set_style_bg_color(v->full_bot_bar, lv_color_hex(BS_COL_HUD_BG), 0);
    lv_obj_set_style_bg_opa(v->full_bot_bar, BS_OPA_FULLSCREEN_BAR, 0);
    v->full_dur = lv_label_create(v->full_bot_bar);
    lv_obj_set_style_text_font(v->full_dur, f->med_20, 0);
    lv_obj_set_style_text_color(v->full_dur, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
    lv_obj_align(v->full_dur, LV_ALIGN_LEFT_MID, 24, 0);

    v->full_size = lv_label_create(v->full_bot_bar);
    lv_obj_set_style_text_font(v->full_size, f->reg_18, 0);
    lv_obj_set_style_text_color(v->full_size, lv_color_hex(BS_COL_TEXT_SECONDARY), 0);
    lv_obj_align(v->full_size, LV_ALIGN_RIGHT_MID, -24, 0);

    bs_playback_view_relocalize(v, st);
}

void bs_playback_release_all_thumbs(bs_playback_view_t * v)
{
    if(v == NULL) return;
    for(uint32_t i = 0; i < BS_PB_PAGE_SIZE_VAL; i++) {
        ui_thumb_release(v->cards[i].thumb_img, &v->cards[i].img_slot);
    }
}

void bs_playback_view_deinit(bs_playback_view_t * v)
{
    if(v == NULL) return;
    bs_playback_release_all_thumbs(v);
    memset(v, 0, sizeof(*v));
}

void bs_playback_view_relocalize(bs_playback_view_t * v, const bs_state_t * st)
{
    if(v == NULL) return;
    lv_label_set_text(v->info_title, ui_i18n_text("pbTitle"));
    lv_label_set_text(v->del_mode_badge.label, ui_i18n_text("pbDelBadge"));
    lv_label_set_text(v->btn_filter.label, ui_i18n_text("pbFilter"));
    lv_label_set_text(v->btn_refresh.label, ui_i18n_text("pbRefresh"));
    lv_label_set_text(v->btn_del_mode.label, ui_i18n_text("pbDelToggle"));
    lv_label_set_text(v->btn_prev.label, ui_i18n_text("pbPrev"));
    lv_label_set_text(v->btn_next.label, ui_i18n_text("pbNext"));
    lv_label_set_text(v->empty_label, ui_i18n_text("pbEmpty"));
    lv_label_set_text(v->filter_title, ui_i18n_text("pbFilterTitle"));
    if(st != NULL) bs_playback_sync(v, st);
}

void bs_playback_sync(bs_playback_view_t * v, const bs_state_t * st)
{
    if(v == NULL || st == NULL) return;

    lv_obj_set_hidden(v->fullscreen_layer, !st->in_fullscreen_play);
    if(st->in_fullscreen_play) {
        lv_obj_set_hidden(v->panel, true);
        const ui_ipc_media_item_t * item =
            (st->playback_selected < st->playback.paging.item_count &&
             st->playback_selected < BS_PB_PAGE_SIZE_VAL)
            ? &st->playback_items[st->playback_selected] : NULL;
        lv_label_set_text_fmt(v->full_filename, "%s%s", ui_i18n_text("pbPlaying"),
                              item != NULL ? item->filename : "");
        if(item != NULL) {
            char tbuf[40], sbuf[24];
            format_ctime(item->create_time, tbuf, sizeof(tbuf));
            format_size(item->size, sbuf, sizeof(sbuf));
            uint32_t abs_idx = (st->playback.paging.page > 0U ? (st->playback.paging.page - 1U) * BS_PB_PAGE_SIZE_VAL : 0U)
                               + st->playback_selected + 1U;
            lv_label_set_text_fmt(v->full_meta, "%u / %u · %s",
                                  (unsigned)abs_idx, (unsigned)st->playback.paging.total_files, tbuf);
            lv_label_set_text(v->full_size, sbuf);
            if(item->type == 0U) {
                lv_obj_set_hidden(v->full_dur, true);
            } else {
                int dur = (item->duration > 0) ? item->duration : 0;
                lv_label_set_text_fmt(v->full_dur, ui_i18n_text("pbDuration"), dur / 60, dur % 60);
                lv_obj_set_hidden(v->full_dur, false);
            }
        } else {
            lv_label_set_text(v->full_meta, "");
            lv_label_set_text(v->full_size, "");
            lv_obj_set_hidden(v->full_dur, true);
        }
        return;
    }

    lv_obj_set_hidden(v->panel, !st->in_playback_page);
    if(!st->in_playback_page) return;

    bool del_mode = (st->playback.mode == UI_MEDIA_MODE_DELETE);
    lv_obj_set_hidden(v->del_mode_badge.root, !del_mode);
    bs_button_set_danger(&v->btn_del_mode, del_mode);

    lv_label_set_text_fmt(v->info_right, "%u · %u/%u",
                          (unsigned)st->playback.paging.total_files,
                          (unsigned)st->playback.paging.page,
                          (unsigned)st->playback.paging.page_count);
    lv_label_set_text_fmt(v->page_indicator, ui_i18n_text("pbPageInfo"),
                          (unsigned)BS_PB_PAGE_SIZE_VAL,
                          (unsigned)st->playback.paging.page,
                          (unsigned)st->playback.paging.page_count);

    uint32_t cnt = st->playback.paging.item_count;
    if(cnt > BS_PB_PAGE_SIZE_VAL) cnt = BS_PB_PAGE_SIZE_VAL;
    lv_obj_set_hidden(v->empty_label, cnt > 0U);

    for(uint32_t i = 0; i < BS_PB_PAGE_SIZE_VAL; i++) {
        bs_pb_card_t * c = &v->cards[i];
        if(i >= cnt) {
            lv_obj_set_hidden(c->card, true);
            continue;
        }
        const ui_ipc_media_item_t * item = &st->playback_items[i];
        bool is_sel = (i == st->playback_selected);
        lv_obj_clear_state(c->card, LV_STATE_USER_1);
        if(is_sel && del_mode) lv_obj_add_state(c->card, LV_STATE_USER_1);

        const char * tag = (item->type == 0U) ? "PIC" : ((item->type == 2U) ? "AUD" : "VID");
        if(del_mode) {
            lv_label_set_text_fmt(c->type_badge.label, "X %s", tag);
            lv_obj_set_style_bg_color(c->type_badge.root, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_style_border_color(c->type_badge.root, lv_color_hex(BS_COL_DANGER), 0);
            lv_obj_set_style_text_color(c->type_badge.label, lv_color_hex(BS_COL_TEXT_PRIMARY), 0);
        } else {
            lv_label_set_text(c->type_badge.label, tag);
            lv_obj_set_style_bg_color(c->type_badge.root, lv_color_hex(BS_COL_HUD_BG), 0);
            lv_obj_set_style_border_color(c->type_badge.root, lv_color_hex(BS_COL_ACCENT), 0);
            lv_obj_set_style_text_color(c->type_badge.label, lv_color_hex(BS_COL_ACCENT), 0);
        }

        if(item->type == 0U) {
            lv_obj_set_hidden(c->dur_pill.root, true);
        } else {
            int dur = (item->duration > 0) ? item->duration : 0;
            lv_label_set_text_fmt(c->dur_pill.label, "%02d:%02d", dur / 60, dur % 60);
            lv_obj_set_hidden(c->dur_pill.root, false);
        }

        lv_label_set_text(c->name_label, item->filename);
        char sbuf[24], tbuf[40];
        format_size(item->size, sbuf, sizeof(sbuf));
        format_ctime(item->create_time, tbuf, sizeof(tbuf));
        lv_label_set_text_fmt(c->meta_label, "%s · %s", tbuf, sbuf);

        lv_obj_set_hidden(c->card, false);
    }

    /* FilterPopover */
    lv_obj_set_hidden(v->filter_popover, !st->pb_filter_open);
    if(st->pb_filter_open) {
        const char * const type_k =
            (st->playback.filter.file_type == 0) ? "pbTypePic" :
            ((st->playback.filter.file_type == 1) ? "pbTypeVid" :
            ((st->playback.filter.file_type == 2) ? "pbTypeAud" : "pbTypeAll"));
        const char * const names[8] = {
            ui_i18n_text("pbFileType"), ui_i18n_text("dtYear"), ui_i18n_text("dtMonth"),
            ui_i18n_text("dtDay"), ui_i18n_text("dtHour"), ui_i18n_text("dtMinute"),
            ui_i18n_text("pbResetFilter"), ui_i18n_text("pbApplyFilter"),
        };
        char vbufs[8][32];
        snprintf(vbufs[0], 32, "%s", ui_i18n_text(type_k));
        ui_media_filter_text(&st->playback, UI_MEDIA_FIELD_YEAR, ui_i18n_text("pbTypeAll"), vbufs[1], 32);
        ui_media_filter_text(&st->playback, UI_MEDIA_FIELD_MONTH, ui_i18n_text("pbTypeAll"), vbufs[2], 32);
        ui_media_filter_text(&st->playback, UI_MEDIA_FIELD_DAY, ui_i18n_text("pbTypeAll"), vbufs[3], 32);
        ui_media_filter_text(&st->playback, UI_MEDIA_FIELD_HOUR, ui_i18n_text("pbTypeAll"), vbufs[4], 32);
        ui_media_filter_text(&st->playback, UI_MEDIA_FIELD_MINUTE, ui_i18n_text("pbTypeAll"), vbufs[5], 32);
        vbufs[6][0] = '\0';
        vbufs[7][0] = '\0';

        for(uint32_t r = 0; r < 8U; r++) {
            bool foc = (r == st->pb_filter_focus);
            bool lck = foc && st->pb_filter_lock;
            lv_label_set_text(v->filter_names[r], names[r]);
            lv_label_set_text(v->filter_vals[r], vbufs[r]);
            lv_obj_set_style_bg_color(v->filter_rows[r],
                                      lv_color_hex(lck ? BS_COL_AMBER : BS_COL_ACCENT), 0);
            lv_obj_set_style_bg_opa(v->filter_rows[r],
                                    foc ? BS_OPA_ROW_FOCUS : LV_OPA_TRANSP, 0);
            lv_obj_set_style_border_width(v->filter_rows[r], foc ? BS_BORDER_FOCUS : 0, 0);
            lv_obj_set_style_border_color(v->filter_rows[r],
                                          lv_color_hex(lck ? BS_COL_AMBER : BS_COL_ACCENT), 0);
            lv_obj_set_style_text_color(v->filter_vals[r],
                                        lv_color_hex(lck ? BS_COL_AMBER : BS_COL_TEXT_PRIMARY), 0);
        }
    }
}

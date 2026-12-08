/*
 * playback_view.c —— ZK1756 回放列表屏与播放条屏的 LVGL 构建/刷新实现。
 *
 * 呈现内容：过滤栏（ALL + 年月日时分数字框 + Search）、预览/删除模式按钮、
 *           表格或缩略图列表（启动参数二选一）、分页栏、底部半透明播放条。
 * 交互关系：features/playback_ctrl.c 在 IPC 文件列表/分页响应（0x03）与按键处理后
 *           调用 set_items / sync_filters / update_pager / rebuild_focus 刷新；
 *           焦点高亮由本文件 LV_EVENT_FOCUSED/DEFOCUSED 回调自维护。
 * 生命周期：init 创建两块独立 screen 与全部行池；deinit 先释放缩略图
 *           解码缓冲再删屏；relocalize 只重译文案。
 */
#include "ui/products/zk1756/views/playback_view.h"
#include "ui/base/image_path.h"
#include "ui/base/log.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/i18n.h"
#include "ui/products/zk1756/resources/font_table.h"
#include "ui/products/zk1756/views/components.h"
#include "ui/products/zk1756/views/layout_metrics.h"
#include "ui/products/zk1756/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>

/* 按钮配色：焦点=青字+青边框；模式选中(highlighted)=仅青边框。
 * 文字色同时写 DEFAULT 与 FOCUSED 两个选择器，覆盖旧的状态级样式防残留 */
static void apply_btn_style(zk_pb_btn_t * btn)
{
    if(btn == NULL || btn->root == NULL) return;
    bool focused = lv_obj_has_state(btn->root, LV_STATE_FOCUSED);
    uint32_t border = (focused || btn->highlighted) ? ZK_COLOR_ACCENT_CYAN : ZK_COLOR_BORDER_TEAL;
    uint32_t text = focused ? ZK_COLOR_ACCENT_CYAN : ZK_COLOR_TEXT_WHITE;

    lv_obj_set_style_border_color(btn->root, lv_color_hex(border), 0);
    lv_obj_set_style_border_opa(btn->root, 255, 0);
    if(btn->label != NULL) {
        lv_obj_set_style_text_color(btn->label, lv_color_hex(text), 0);
        lv_obj_set_style_text_color(btn->label, lv_color_hex(text), LV_PART_MAIN | LV_STATE_FOCUSED);
    }
}

/* 注册 LV_EVENT_ALL 但只响应焦点得失：其余事件（按键等）交给控制器回调 */
static void pb_btn_focus_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_FOCUSED || code == LV_EVENT_DEFOCUSED) {
        apply_btn_style((zk_pb_btn_t *)lv_event_get_user_data(e));
    }
}

static void init_pb_btn(zk_pb_btn_t * btn, lv_obj_t * parent, const char * text, int32_t w, int32_t h)
{
    btn->highlighted = false;
    btn->root = zk_panel_create(parent);
    lv_obj_set_size(btn->root, w, h);
    lv_obj_set_style_radius(btn->root, 4, 0);
    lv_obj_set_style_bg_color(btn->root, lv_color_hex(ZK_COLOR_PANEL_DARK), 0);
    lv_obj_set_style_bg_opa(btn->root, 255, 0);
    lv_obj_set_style_border_width(btn->root, 1, 0);

    btn->label = lv_label_create(btn->root);
    lv_obj_center(btn->label);
    lv_label_set_text(btn->label, text ? text : "");
    lv_obj_set_style_text_font(btn->label, zk_fonts()->regular_20, 0);

    apply_btn_style(btn);
    lv_obj_add_event_cb(btn->root, pb_btn_focus_cb, LV_EVENT_ALL, btn);
}

static void apply_spin_style(zk_pb_spin_t * spin)
{
    if(spin == NULL || spin->value == NULL) return;
    bool focused = lv_obj_has_state(spin->value, LV_STATE_FOCUSED);
    uint32_t border = focused ? ZK_COLOR_ACCENT_CYAN : ZK_COLOR_BORDER_TEAL;
    uint32_t text = focused ? ZK_COLOR_ACCENT_CYAN : ZK_COLOR_TEXT_WHITE;

    lv_obj_set_style_border_color(spin->value, lv_color_hex(border), 0);
    lv_obj_set_style_border_opa(spin->value, 255, 0);
    lv_obj_set_style_text_color(spin->value, lv_color_hex(text), 0);
    lv_obj_set_style_text_color(spin->value, lv_color_hex(text), LV_PART_MAIN | LV_STATE_FOCUSED);
}

static void pb_spin_focus_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_FOCUSED || code == LV_EVENT_DEFOCUSED) {
        apply_spin_style((zk_pb_spin_t *)lv_event_get_user_data(e));
    }
}

/* 过滤数字框：上下箭头用 opa=0 隐藏而非 hidden —— 保持 flex 占位，
 * 进入/退出编辑态时数字框位置不跳动；箭头不可点击，焦点只落在 value 上 */
static void init_pb_spin(zk_pb_spin_t * spin,
                         lv_obj_t * parent,
                         const char * init_val,
                         int32_t w,
                         ui_media_filter_field_t field)
{
    spin->field = field;
    spin->root = zk_panel_create(parent);
    lv_obj_set_flex_flow(spin->root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(spin->root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(spin->root, 2, 0);

    spin->up = lv_image_create(spin->root);
    lv_image_set_src(spin->up, IMAGES_PATH "imageup.png");
    lv_obj_set_style_opa(spin->up, LV_OPA_TRANSP, 0);
    lv_obj_set_style_image_recolor(spin->up, lv_color_hex(ZK_COLOR_ACCENT_CYAN), 0);
    lv_obj_set_style_image_recolor_opa(spin->up, LV_OPA_COVER, 0);
    lv_obj_set_clickable(spin->up, false);

    spin->value = lv_label_create(spin->root);
    lv_obj_set_size(spin->value, w, ZK_PB_SPIN_H);
    lv_label_set_text(spin->value, init_val ? init_val : "");
    lv_obj_set_style_text_align(spin->value, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(spin->value, zk_fonts()->regular_15, 0);
    lv_obj_set_style_radius(spin->value, 4, 0);
    lv_obj_set_style_bg_color(spin->value, lv_color_hex(ZK_COLOR_PANEL_DARK), 0);
    lv_obj_set_style_bg_opa(spin->value, 255, 0);
    lv_obj_set_style_border_width(spin->value, 1, 0);

    spin->down = lv_image_create(spin->root);
    lv_image_set_src(spin->down, IMAGES_PATH "imagedown.png");
    lv_obj_set_style_opa(spin->down, LV_OPA_TRANSP, 0);
    lv_obj_set_style_image_recolor(spin->down, lv_color_hex(ZK_COLOR_ACCENT_CYAN), 0);
    lv_obj_set_style_image_recolor_opa(spin->down, LV_OPA_COVER, 0);
    lv_obj_set_clickable(spin->down, false);

    apply_spin_style(spin);
    lv_obj_add_event_cb(spin->value, pb_spin_focus_cb, LV_EVENT_ALL, spin);
}

/* 日期分隔符 "-" / ":"：显式不可点击，纯显示不参与焦点导航 */
static void create_sep_label(lv_obj_t * parent, const char * text, int32_t w)
{
    lv_obj_t * lbl = lv_label_create(parent);
    lv_obj_set_width(lbl, w);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(lbl, zk_fonts()->regular_15, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_clickable(lbl, false);
}

/* 过滤栏分组间的小空隙占位（同样不可点击） */
static void create_spacer(lv_obj_t * parent, int32_t w)
{
    lv_obj_t * sp = zk_panel_create(parent);
    lv_obj_set_size(sp, w, ZK_PB_BTN_H);
    lv_obj_set_clickable(sp, false);
}

/* 表格行焦点：整行高亮（底色 + 4 格文字同步变青），焦点在 root 而非单元格 */
static void table_row_focus_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    zk_pb_table_row_t * row = (zk_pb_table_row_t *)lv_event_get_user_data(e);
    if(row == NULL) return;
    if(code == LV_EVENT_FOCUSED || code == LV_EVENT_DEFOCUSED) {
        bool foc = (code == LV_EVENT_FOCUSED);
        lv_obj_set_style_bg_opa(row->root, foc ? ZK_OPA_MENU_BG : 0, 0);
        uint32_t color = foc ? ZK_COLOR_ACCENT_CYAN : ZK_COLOR_TEXT_WHITE;
        for(int i = 0; i < 4; i++) {
            lv_obj_set_style_text_color(row->cells[i], lv_color_hex(color), 0);
            lv_obj_set_style_text_color(row->cells[i], lv_color_hex(color), LV_PART_MAIN | LV_STATE_FOCUSED);
        }
    }
}

/* 表格行：只画底边框作分隔线；单元格不可点击，整行作为焦点/按键目标；
 * 预建时隐藏，set_items 按页数据显隐 */
static void init_table_row(zk_pb_table_row_t * row, lv_obj_t * parent)
{
    static const int32_t k_col_w[4] = {
        ZK_PB_COL_NAME_W, ZK_PB_COL_SIZE_W, ZK_PB_COL_DUR_W, ZK_PB_COL_TIME_W
    };
    row->root = zk_panel_create(parent);
    lv_obj_set_size(row->root, ZK_PB_LIST_W, ZK_PB_TABLE_ROW_H);
    lv_obj_set_flex_flow(row->root, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row->root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(row->root, lv_color_hex(ZK_COLOR_BORDER_TEAL), 0);
    lv_obj_set_style_bg_opa(row->root, 0, 0);
    lv_obj_set_style_border_width(row->root, 1, 0);
    lv_obj_set_style_border_side(row->root, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(row->root, lv_color_hex(ZK_COLOR_BORDER_TEAL), 0);
    lv_obj_set_style_border_opa(row->root, 255, 0);

    for(int i = 0; i < 4; i++) {
        row->cells[i] = lv_label_create(row->root);
        lv_obj_set_size(row->cells[i], k_col_w[i], LV_SIZE_CONTENT);
        lv_label_set_text(row->cells[i], "");
        lv_obj_set_style_text_align(row->cells[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(row->cells[i], zk_fonts()->regular_18, 0);
        lv_obj_set_style_text_color(row->cells[i], lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
        lv_obj_set_clickable(row->cells[i], false);
    }
    lv_obj_set_hidden(row->root, true);
    lv_obj_add_event_cb(row->root, table_row_focus_cb, LV_EVENT_ALL, row);
}

static void apply_thumb_focus(zk_pb_thumb_card_t * card, bool focused)
{
    if(card == NULL || card->card == NULL) return;
    uint32_t border = focused ? ZK_COLOR_ACCENT_CYAN : ZK_COLOR_BORDER_TEAL;
    uint32_t text = focused ? ZK_COLOR_ACCENT_CYAN : ZK_COLOR_TEXT_WHITE;
    lv_obj_set_style_border_color(card->card, lv_color_hex(border), 0);
    lv_obj_set_style_border_opa(card->card, 255, 0);
    if(card->caption != NULL) {
        lv_obj_set_style_text_color(card->caption, lv_color_hex(text), 0);
        lv_obj_set_style_text_color(card->caption, lv_color_hex(text), LV_PART_MAIN | LV_STATE_FOCUSED);
    }
    if(card->duration != NULL) {
        lv_obj_set_style_text_color(card->duration, lv_color_hex(text), 0);
        lv_obj_set_style_text_color(card->duration, lv_color_hex(text), LV_PART_MAIN | LV_STATE_FOCUSED);
    }
}

static void thumb_card_focus_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    zk_pb_thumb_card_t * card = (zk_pb_thumb_card_t *)lv_event_get_user_data(e);
    if(code == LV_EVENT_FOCUSED) apply_thumb_focus(card, true);
    else if(code == LV_EVENT_DEFOCUSED) apply_thumb_focus(card, false);
}

/* 缩略图卡片：图片 COVER 等比铺满卡片，clip_corner + 禁止溢出
 * 让放大后的图像被圆角卡片裁剪；文件名条在卡片外下方，时长角标在卡内右下 */
static void init_thumb_card(zk_pb_thumb_card_t * card, lv_obj_t * parent)
{
    memset(card, 0, sizeof(*card));
    card->root = zk_panel_create(parent);
    lv_obj_set_size(card->root, ZK_PB_THUMB_W, ZK_PB_THUMB_H);

    card->card = zk_panel_create(card->root);
    lv_obj_set_size(card->card, ZK_PB_THUMB_W, ZK_PB_THUMB_CARD_H);
    lv_obj_set_pos(card->card, 0, 0);
    lv_obj_set_style_radius(card->card, 8, 0);
    lv_obj_set_style_bg_color(card->card, lv_color_hex(ZK_COLOR_PANEL_DARK), 0);
    lv_obj_set_style_bg_opa(card->card, 255, 0);
    lv_obj_set_style_border_width(card->card, 1, 0);
    lv_obj_set_overflow_visible(card->card, false);
    lv_obj_set_style_clip_corner(card->card, true, 0);

    card->thumb = lv_image_create(card->card);
    lv_obj_set_size(card->thumb, ZK_PB_THUMB_W, ZK_PB_THUMB_CARD_H);
    lv_obj_set_pos(card->thumb, 0, 0);
    lv_image_set_inner_align(card->thumb, LV_IMAGE_ALIGN_COVER);
    lv_obj_set_clickable(card->thumb, false);
    lv_obj_set_hidden(card->thumb, true);

    card->caption = lv_label_create(card->root);
    lv_obj_set_pos(card->caption, 0, ZK_PB_THUMB_CAPTION_Y);
    lv_obj_set_width(card->caption, ZK_PB_THUMB_W);
    lv_label_set_long_mode(card->caption, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_font(card->caption, zk_fonts()->regular_13, 0);
    lv_obj_set_style_text_color(card->caption, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_opa(card->caption, ZK_OPA_CAPTION_IDLE, 0);

    /* 角标内边距 ≈ 卡宽/32（整数运算随分辨率自适应，+96 为四舍五入偏置） */
    int32_t badge_pad = (ZK_PB_THUMB_W * 6 + 96) / 192;
    card->duration = lv_label_create(card->card);
    lv_obj_set_size(card->duration, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(card->duration, LV_ALIGN_BOTTOM_RIGHT, -badge_pad, -badge_pad);
    lv_label_set_long_mode(card->duration, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_font(card->duration, zk_fonts()->regular_13, 0);
    lv_obj_set_style_text_color(card->duration, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);

    apply_thumb_focus(card, false);
    lv_obj_set_hidden(card->root, true);
    lv_obj_add_event_cb(card->root, thumb_card_focus_cb, LV_EVENT_ALL, card);
}

/* 回放视图构建：列表形态由启动参数 playback_view 决定（表格/缩略图只建其一）；
 * 列表屏与播放条屏均为独立 screen，由 playback_ctrl 按需 lv_screen_load 切换 */
void zk_playback_view_init(zk_playback_view_t * v, const zk_state_t * st)
{
    if(v == NULL || st == NULL) return;
    memset(v, 0, sizeof(*v));
    v->is_thumb_view = (st->args.playback_view == UI_PLAYBACK_VIEW_THUMBNAIL);

    /* ---- 1. 回放列表主屏 ---- */
    v->screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->screen, false);
    lv_obj_set_style_bg_color(v->screen, lv_color_hex(ZK_COLOR_MENU_BG), 0);
    lv_obj_set_style_bg_opa(v->screen, 255, 0);

    v->storage_label = lv_label_create(v->screen);
    lv_obj_set_pos(v->storage_label, ZK_PB_MARGIN_X, ZK_PB_STORAGE_Y);
    lv_obj_set_style_text_font(v->storage_label, zk_fonts()->regular_20, 0);
    lv_obj_set_style_text_color(v->storage_label, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    zk_playback_view_update_storage(v, st->playback.paging.total_files);

    /* 过滤栏 */
    v->filter_bar = zk_panel_create(v->screen);
    lv_obj_set_pos(v->filter_bar, ZK_PB_MARGIN_X, ZK_PB_FILTER_Y);
    lv_obj_set_flex_flow(v->filter_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->filter_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->filter_bar, ZK_PB_FILTER_GAP, 0);

    init_pb_btn(&v->btn_all, v->filter_bar, ui_i18n_tr_literal("ALL"), ZK_PB_ALL_W, ZK_PB_BTN_H);
    create_spacer(v->filter_bar, 4);
    init_pb_spin(&v->spins[UI_MEDIA_FIELD_YEAR], v->filter_bar, "2025", ZK_PB_YEAR_W, UI_MEDIA_FIELD_YEAR);
    create_sep_label(v->filter_bar, "-", 5);
    init_pb_spin(&v->spins[UI_MEDIA_FIELD_MONTH], v->filter_bar, "12", ZK_PB_FIELD_W, UI_MEDIA_FIELD_MONTH);
    create_sep_label(v->filter_bar, "-", 5);
    init_pb_spin(&v->spins[UI_MEDIA_FIELD_DAY], v->filter_bar, "30", ZK_PB_FIELD_W, UI_MEDIA_FIELD_DAY);
    create_spacer(v->filter_bar, 4);
    init_pb_spin(&v->spins[UI_MEDIA_FIELD_HOUR], v->filter_bar, "12", ZK_PB_FIELD_W, UI_MEDIA_FIELD_HOUR);
    create_sep_label(v->filter_bar, ":", 3);
    init_pb_spin(&v->spins[UI_MEDIA_FIELD_MINUTE], v->filter_bar, "00", ZK_PB_FIELD_W, UI_MEDIA_FIELD_MINUTE);
    create_spacer(v->filter_bar, 4);
    init_pb_btn(&v->btn_search, v->filter_bar, ui_i18n_tr_literal("Search"), ZK_PB_SEARCH_W, ZK_PB_BTN_H);

    /* 模式按钮 */
    init_pb_btn(&v->btn_mode_play, v->screen, ui_i18n_tr_literal("Preview Mode"), ZK_PB_PREVIEW_W, ZK_PB_BTN_H);
    lv_obj_set_pos(v->btn_mode_play.root, ZK_PB_PREVIEW_X, ZK_PB_FILTER_Y);
    init_pb_btn(&v->btn_mode_delete, v->screen, ui_i18n_tr_literal("Delete Mode"), ZK_PB_DELETE_W, ZK_PB_BTN_H);
    lv_obj_set_pos(v->btn_mode_delete.root, ZK_PB_DELETE_X, ZK_PB_FILTER_Y);

    /* 列表区域 + 预分配池 */
    v->list_container = zk_panel_create(v->screen);
    if(v->is_thumb_view) {
        /* 网格间距：剩余宽均分 (列数+1) 份、剩余高均分 (行数+1) 份，四周与行列等距 */
        int32_t h_gap = (ZK_PB_LIST_W - ZK_PB_THUMB_W * ZK_PB_THUMB_COLS) / (ZK_PB_THUMB_COLS + 1);
        int32_t rows_h = ZK_PB_THUMB_H * ZK_PB_THUMB_ROWS;
        int32_t v_gap = (ZK_PB_THUMB_GRID_H > rows_h)
                            ? (ZK_PB_THUMB_GRID_H - rows_h) / (ZK_PB_THUMB_ROWS + 1)
                            : 0;
        lv_obj_set_size(v->list_container, ZK_PB_LIST_W, ZK_PB_THUMB_GRID_H);
        lv_obj_set_pos(v->list_container, ZK_PB_MARGIN_X, ZK_PB_LIST_Y);
        lv_obj_set_flex_flow(v->list_container, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_flex_align(v->list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_style_pad_column(v->list_container, h_gap, 0);
        lv_obj_set_style_pad_row(v->list_container, v_gap, 0);
        lv_obj_set_style_pad_left(v->list_container, h_gap, 0);
        lv_obj_set_style_pad_top(v->list_container, v_gap, 0);

        for(uint32_t i = 0; i < ZK_PB_THUMB_MAX_ROWS; i++) {
            init_thumb_card(&v->thumb_cards[i], v->list_container);
        }
    } else {
        static const int32_t k_col_w[4] = {
            ZK_PB_COL_NAME_W, ZK_PB_COL_SIZE_W, ZK_PB_COL_DUR_W, ZK_PB_COL_TIME_W
        };
        static const char * const k_col_titles[4] = { "Name", "Size", "Duration", "Time" };

        lv_obj_set_size(v->list_container, ZK_PB_LIST_W, LV_SIZE_CONTENT);
        lv_obj_set_pos(v->list_container, ZK_PB_MARGIN_X, ZK_PB_LIST_Y);
        lv_obj_set_flex_flow(v->list_container, LV_FLEX_FLOW_COLUMN);

        v->table_header = zk_panel_create(v->list_container);
        lv_obj_set_size(v->table_header, ZK_PB_LIST_W, ZK_PB_TABLE_HDR_H);
        lv_obj_set_flex_flow(v->table_header, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(v->table_header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_bg_color(v->table_header, lv_color_hex(ZK_COLOR_PANEL_DARK), 0);
        lv_obj_set_style_bg_opa(v->table_header, 255, 0);
        lv_obj_set_style_border_width(v->table_header, 1, 0);
        lv_obj_set_style_border_side(v->table_header, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_color(v->table_header, lv_color_hex(ZK_COLOR_BORDER_TEAL), 0);
        lv_obj_set_style_border_opa(v->table_header, 255, 0);

        for(int i = 0; i < 4; i++) {
            v->table_header_cells[i] = lv_label_create(v->table_header);
            lv_obj_set_size(v->table_header_cells[i], k_col_w[i], LV_SIZE_CONTENT);
            lv_label_set_text(v->table_header_cells[i], k_col_titles[i]);
            lv_obj_set_style_text_align(v->table_header_cells[i], LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_set_style_text_font(v->table_header_cells[i], zk_fonts()->medium_18, 0);
            lv_obj_set_style_text_color(v->table_header_cells[i], lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
        }

        for(uint32_t i = 0; i < ZK_PB_TABLE_MAX_ROWS; i++) {
            init_table_row(&v->table_rows[i], v->list_container);
        }
    }

    /* 分页栏 */
    v->pager_bar = zk_panel_create(v->screen);
    lv_obj_align(v->pager_bar, LV_ALIGN_BOTTOM_RIGHT, -ZK_PB_MARGIN_X, ZK_PB_PAGER_Y);
    lv_obj_set_flex_flow(v->pager_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->pager_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->pager_bar, ZK_PB_PAGER_GAP, 0);

    init_pb_btn(&v->btn_back, v->pager_bar, ui_i18n_tr_literal("Back"), ZK_PB_BACK_W, ZK_PB_BTN_H);
    init_pb_btn(&v->btn_prev, v->pager_bar, ui_i18n_tr_literal("Previous"), ZK_PB_PREV_W, ZK_PB_BTN_H);
    init_pb_btn(&v->indicator, v->pager_bar, "1/1", ZK_PB_PAGE_W, ZK_PB_BTN_H);
    lv_obj_set_style_text_font(v->indicator.label, zk_fonts()->regular_13, 0);
    init_pb_btn(&v->btn_next, v->pager_bar, ui_i18n_tr_literal("Next"), ZK_PB_NEXT_W, ZK_PB_BTN_H);

    /* 删除二次确认弹窗（居中叠放在列表屏上，默认隐藏） */
    v->delete_dialog = zk_dialog_box_create(
        v->screen, ZK_DLG_W, ZK_DLG_H, "Confirm deleting this file?", "OK", "Cancel");
    lv_obj_center(v->delete_dialog.root);
    lv_obj_set_hidden(v->delete_dialog.root, true);

    /* ---- 2. 播放条屏 (PlayBar) ---- */
    /* 屏背景全透明：全屏播放时视频在下层渲染，LVGL 只叠加底部半透明控制条 */
    v->playbar_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->playbar_screen, false);
    lv_obj_set_style_bg_color(v->playbar_screen, lv_color_hex(ZK_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(v->playbar_screen, 0, 0);

    v->playbar_panel = zk_panel_create(v->playbar_screen);
    lv_obj_set_size(v->playbar_panel, ZK_PLAYBAR_W, ZK_PLAYBAR_H);
    lv_obj_align(v->playbar_panel, LV_ALIGN_BOTTOM_MID, 0, ZK_PLAYBAR_Y);
    lv_obj_set_style_radius(v->playbar_panel, 12, 0);
    lv_obj_set_style_bg_color(v->playbar_panel, lv_color_hex(ZK_COLOR_PANEL_DARK), 0);
    lv_obj_set_style_bg_opa(v->playbar_panel, ZK_OPA_PLAYBAR_BG, 0);

    v->playbar_prev = lv_image_create(v->playbar_panel);
    lv_image_set_src(v->playbar_prev, IMAGES_PATH "img_prev.png");
    lv_obj_align(v->playbar_prev, LV_ALIGN_CENTER, -ZK_PLAYBAR_BTN_OFFSET, 0);

    v->playbar_stop = lv_image_create(v->playbar_panel);
    lv_image_set_src(v->playbar_stop, IMAGES_PATH "img_stop.png");
    lv_obj_align(v->playbar_stop, LV_ALIGN_CENTER, 0, 0);

    v->playbar_next = lv_image_create(v->playbar_panel);
    lv_image_set_src(v->playbar_next, IMAGES_PATH "img_next.png");
    lv_obj_align(v->playbar_next, LV_ALIGN_CENTER, ZK_PLAYBAR_BTN_OFFSET, 0);

    zk_playback_view_relocalize(v, st);
    zk_playback_view_sync_filters(v, &st->playback);
    zk_playback_view_refresh_modes(v, &st->playback);
    zk_playback_view_update_pager(v, &st->playback);
}

/* 销毁顺序关键：先 ui_thumb_release 解绑并释放解码缓冲，再删屏；
 * lv_obj_delete 只销毁控件，不会释放 img_slot 持有的堆像素 */
void zk_playback_view_deinit(zk_playback_view_t * v)
{
    if(v == NULL) return;
    if(v->is_thumb_view) {
        for(uint32_t i = 0; i < ZK_PB_THUMB_MAX_ROWS; i++) {
            ui_thumb_release(v->thumb_cards[i].thumb, &v->thumb_cards[i].img_slot);
        }
    }
    if(v->screen != NULL) {
        lv_obj_delete(v->screen);
        v->screen = NULL;
    }
    if(v->playbar_screen != NULL) {
        lv_obj_delete(v->playbar_screen);
        v->playbar_screen = NULL;
    }
    memset(v, 0, sizeof(*v));
}

void zk_playback_view_set_btn_highlight(zk_pb_btn_t * btn, bool highlighted)
{
    if(btn == NULL) return;
    btn->highlighted = highlighted;
    apply_btn_style(btn);
}

/* 编辑态切换：箭头用 opa 显隐（保 flex 占位），USER_1 位记录编辑态供控制器查询 */
void zk_playback_view_set_spin_editing(zk_pb_spin_t * spin, bool editing)
{
    if(spin == NULL) return;
    lv_opa_t opa = editing ? LV_OPA_COVER : LV_OPA_TRANSP;
    if(spin->up != NULL) lv_obj_set_style_opa(spin->up, opa, 0);
    if(spin->down != NULL) lv_obj_set_style_opa(spin->down, opa, 0);
    if(spin->value != NULL) lv_obj_set_state(spin->value, LV_STATE_USER_1, editing);
}

bool zk_playback_view_is_spin_editing(const zk_pb_spin_t * spin)
{
    return (spin != NULL && spin->value != NULL) ? lv_obj_has_state(spin->value, LV_STATE_USER_1) : false;
}

void zk_playback_view_clear_spin_editing(zk_playback_view_t * v)
{
    if(v == NULL) return;
    for(int f = 0; f < 5; f++) {
        zk_playback_view_set_spin_editing(&v->spins[f], false);
    }
}

void zk_playback_view_update_storage(zk_playback_view_t * v, uint32_t total_files)
{
    if(v == NULL || v->storage_label == NULL) return;
    lv_label_set_text_fmt(v->storage_label, "%u %s",
                          (unsigned)total_files,
                          ui_i18n_tr_literal("Storage Files"));
}

void zk_playback_view_update_pager(zk_playback_view_t * v, const ui_media_browser_state_t * pb)
{
    if(v == NULL || pb == NULL || v->indicator.label == NULL) return;
    uint32_t page = pb->paging.page;
    uint32_t page_count = pb->paging.page_count;
    /* 兜底：已有页号但总页数未回（IPC 首页数据未到）时按 1 页显示，避免 "1/0" */
    if(page > 0U && page_count == 0U) page_count = 1U;
    lv_label_set_text_fmt(v->indicator.label, "%u/%u", (unsigned)page, (unsigned)page_count);
}

void zk_playback_view_refresh_modes(zk_playback_view_t * v, const ui_media_browser_state_t * pb)
{
    if(v == NULL || pb == NULL) return;
    zk_playback_view_set_btn_highlight(&v->btn_mode_play, pb->mode == UI_MEDIA_MODE_PLAY);
    zk_playback_view_set_btn_highlight(&v->btn_mode_delete, pb->mode == UI_MEDIA_MODE_DELETE);
}

/* 过滤值文本由 kit 纯函数统一生成：未设过滤显示 ALL，否则显示数字 */
void zk_playback_view_sync_filters(zk_playback_view_t * v, const ui_media_browser_state_t * pb)
{
    if(v == NULL || pb == NULL) return;
    const char * all_lbl = ui_i18n_tr_literal("ALL");
    char buf[16];
    for(int f = 0; f < 5; f++) {
        ui_media_filter_text(pb, (ui_media_filter_field_t)f, all_lbl, buf, sizeof(buf));
        if(v->spins[f].value != NULL) {
            lv_label_set_text(v->spins[f].value, buf);
        }
    }
}

void zk_playback_view_show_delete_dialog(zk_playback_view_t * v, const char * filename)
{
    if(v == NULL || v->delete_dialog.root == NULL || v->delete_dialog.text_label == NULL) return;
    lv_obj_set_style_text_font(v->delete_dialog.text_label, zk_fonts()->medium_15, 0);
    lv_obj_set_width(v->delete_dialog.text_label, lv_pct(100));
    lv_label_set_long_mode(v->delete_dialog.text_label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_align(v->delete_dialog.text_label, LV_TEXT_ALIGN_CENTER, 0);
    char buf[UI_IPC_FILENAME_MAX + 96];
    if(filename != NULL && filename[0] != '\0') {
        snprintf(buf, sizeof(buf), "%s\n%s",
                 ui_i18n_tr_literal("Confirm deleting this file?"), filename);
    } else {
        snprintf(buf, sizeof(buf), "%s", ui_i18n_tr_literal("Confirm deleting this file?"));
    }
    lv_label_set_text(v->delete_dialog.text_label, buf);
    lv_obj_set_hidden(v->delete_dialog.root, false);
    lv_obj_move_foreground(v->delete_dialog.root);
}

void zk_playback_view_hide_delete_dialog(zk_playback_view_t * v)
{
    if(v == NULL || v->delete_dialog.root == NULL) return;
    lv_obj_set_hidden(v->delete_dialog.root, true);
}

void zk_playback_view_relocalize(zk_playback_view_t * v, const zk_state_t * st)
{
    if(v == NULL || st == NULL) return;
    lv_label_set_text(v->btn_all.label, ui_i18n_tr_literal("ALL"));
    lv_label_set_text(v->btn_search.label, ui_i18n_tr_literal("Search"));
    lv_label_set_text(v->btn_mode_play.label, ui_i18n_tr_literal("Preview Mode"));
    lv_label_set_text(v->btn_mode_delete.label, ui_i18n_tr_literal("Delete Mode"));
    lv_label_set_text(v->btn_back.label, ui_i18n_tr_literal("Back"));
    lv_label_set_text(v->btn_prev.label, ui_i18n_tr_literal("Previous"));
    lv_label_set_text(v->btn_next.label, ui_i18n_tr_literal("Next"));
    if(v->delete_dialog.ok_btn.label != NULL) {
        lv_label_set_text(v->delete_dialog.ok_btn.label, ui_i18n_tr_literal("OK"));
    }
    if(v->delete_dialog.cancel_btn.label != NULL) {
        lv_label_set_text(v->delete_dialog.cancel_btn.label, ui_i18n_tr_literal("Cancel"));
    }
    if(st->playback_delete_confirm_open) {
        zk_playback_view_show_delete_dialog(v, st->playback_delete_target);
    } else if(v->delete_dialog.text_label != NULL) {
        lv_label_set_text(v->delete_dialog.text_label,
                          ui_i18n_tr_literal("Confirm deleting this file?"));
    }

    zk_playback_view_update_storage(v, st->playback.paging.total_files);
    zk_playback_view_sync_filters(v, &st->playback);

    if(!v->is_thumb_view) {
        static const char * const k_col_titles[4] = { "Name", "Size", "Duration", "Time" };
        for(int i = 0; i < 4; i++) {
            if(v->table_header_cells[i] == NULL) continue;
            const char * t = k_col_titles[i];
            /* 非源语言下 Time 列优先用 "Date Created" 词条（语义更明确），
             * 词条缺失时回退 "Time"；源语言直接翻译 Time */
            if(i == 3 && !ui_i18n_is_source_lang()) {
                t = ui_i18n_text_or("Date Created", t);
            } else {
                t = ui_i18n_tr_literal(t);
            }
            lv_label_set_text(v->table_header_cells[i], t);
        }
    }
}

/* 一页数据填充预分配池：超出 count 的槽位隐藏（缩略图槽同时释放解码缓冲）；
 * 缩略图优先走 TJPGD 整图解码，失败时回退 LVGL 文件系统按路径直接加载 */
void zk_playback_view_set_items(zk_playback_view_t * v,
                                const zk_pb_view_item_t * items,
                                uint16_t count)
{
    if(v == NULL) return;
    uint16_t max_rows = v->is_thumb_view ? ZK_PB_THUMB_MAX_ROWS : ZK_PB_TABLE_MAX_ROWS;
    if(count > max_rows) count = max_rows;
    v->active_count = count;

    if(v->is_thumb_view) {
        for(uint16_t i = 0; i < ZK_PB_THUMB_MAX_ROWS; i++) {
            zk_pb_thumb_card_t * card = &v->thumb_cards[i];
            if(i >= count || items == NULL) {
                ui_thumb_release(card->thumb, &card->img_slot);
                lv_obj_set_hidden(card->root, true);
                continue;
            }
            const zk_pb_view_item_t * it = &items[i];
            if(it->thumb_path[0] != '\0') {
                if(!ui_thumb_load_to_image(card->thumb, &card->img_slot, it->thumb_path)) {
                    lv_image_set_src(card->thumb, it->thumb_path);
                    lv_obj_set_hidden(card->thumb, false);
                }
            } else {
                ui_thumb_release(card->thumb, &card->img_slot);
            }
            /* 照片（media_type==0U）隐藏时长角标，仅视频/音频显示时长 */
            if(it->media_type == 0U) {
                lv_label_set_text(card->duration, "");
                lv_obj_set_hidden(card->duration, true);
            } else {
                lv_label_set_text(card->duration, it->duration);
                lv_obj_set_hidden(card->duration, false);
            }
            lv_label_set_text(card->caption, it->file);
            lv_obj_set_hidden(card->root, false);
        }
    } else {
        for(uint16_t i = 0; i < ZK_PB_TABLE_MAX_ROWS; i++) {
            zk_pb_table_row_t * row = &v->table_rows[i];
            if(i >= count || items == NULL) {
                lv_obj_set_hidden(row->root, true);
                continue;
            }
            const zk_pb_view_item_t * it = &items[i];
            lv_label_set_text(row->cells[0], it->file);
            lv_label_set_text(row->cells[1], it->size);
            lv_label_set_text(row->cells[2], it->duration);
            lv_label_set_text(row->cells[3], it->time);
            lv_obj_set_hidden(row->root, false);
        }
    }
}

lv_obj_t * zk_playback_view_item_obj(const zk_playback_view_t * v, uint16_t idx)
{
    if(v == NULL || idx >= v->active_count) return NULL;
    return v->is_thumb_view ? v->thumb_cards[idx].root : v->table_rows[idx].root;
}

int16_t zk_playback_view_index_of_obj(const zk_playback_view_t * v, const lv_obj_t * obj)
{
    if(v == NULL || obj == NULL) return -1;
    for(uint16_t i = 0; i < v->active_count; i++) {
        if(zk_playback_view_item_obj(v, i) == obj) return (int16_t)i;
    }
    return -1;
}

/* 焦点组事务重建（ui_focus_set_list 一次性换组）：
 * 顺序 = ALL → 5 个过滤数字框 → Search → 预览/删除模式 → 数据行 → Back/Prev/Next；
 * 页码指示器纯显示不入组。容量 32 ≥ 固定 9 + 最多 12 行 + 分页 3 */
void zk_playback_view_rebuild_focus(const zk_playback_view_t * v, lv_obj_t * focus_target)
{
    if(v == NULL) return;
    lv_obj_t * objs[32];
    uint32_t n = 0;

    objs[n++] = v->btn_all.root;
    for(int f = 0; f < 5; f++) {
        objs[n++] = v->spins[f].value;
    }
    objs[n++] = v->btn_search.root;
    objs[n++] = v->btn_mode_play.root;
    objs[n++] = v->btn_mode_delete.root;

    for(uint16_t i = 0; i < v->active_count; i++) {
        lv_obj_t * item = zk_playback_view_item_obj(v, i);
        if(item != NULL) objs[n++] = item;
    }

    objs[n++] = v->btn_back.root;
    objs[n++] = v->btn_prev.root;
    objs[n++] = v->btn_next.root;

    bool ok = ui_focus_set_list(objs, n, focus_target);
    UI_LOG_USER("[PLAYBACK] focus group rebuilt: count=%u ok=%d", (unsigned)n, (int)ok);
}

/*
 * playback_view.c —— 回放页视图实现
 *
 * 列表屏支持两种形态（启动参数 playback_view 决定，运行期不切换）：
 * 缩略图网格（flex ROW_WRAP，间距按画布宽动态均分）或表格（4 列定宽）。
 * 按启动参数 is_thumb_view 仅预创建缩略图卡或表格行其中一套条目池，
 * set_items 复用填充、多余项隐藏；缩略图经 kit ui_thumb_load_to_image
 * 在 UI 线程同步 TJPGD 解码为 RGB888 堆缓冲，隐藏/销毁前须 ui_thumb_release
 * 先解绑图像源再释放堆内存，防 UAF 与泄漏。
 * 焦点槽位→对象映射见文件尾 focus_obj_at（与 playback_ctrl 的
 * 线性槽位模型一一对应）。
 */
#include "ui/products/rg26c/views/playback_view.h"
#include "ui/base/image_path.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/resources/font_table.h"
#include "ui/products/rg26c/views/layout_metrics.h"
#include "ui/products/rg26c/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>

static void create_filter_sep(lv_obj_t * parent, const char * text)
{
    lv_obj_t * lbl = lv_label_create(parent);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, rg_fonts()->inter_regular_13, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(RG_COLOR_TEXT1), 0);
}

static void create_filter_gap(lv_obj_t * parent, int32_t w)
{
    lv_obj_t * gap = rg_panel_create(parent);
    lv_obj_set_size(gap, w, 1);
}

static lv_obj_t * create_pb_dialog_btn(lv_obj_t * parent, const char * text)
{
    lv_obj_t * lbl = lv_label_create(parent);
    lv_obj_set_size(lbl, lv_pct(100), LV_SIZE_CONTENT);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(lbl, rg_fonts()->misans_regular_16, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_radius(lbl, 4, 0);
    lv_obj_set_style_pad_ver(lbl, 12, 0);
    lv_obj_set_style_bg_color(lbl, lv_color_hex(RG_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(lbl, 0, 0);
    lv_obj_set_style_bg_color(lbl, lv_color_hex(RG_COLOR_BG3), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(lbl, RG_OPA_BG3, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_text_color(lbl, lv_color_hex(RG_COLOR_TEXT2), LV_PART_MAIN | LV_STATE_FOCUSED);
    return lbl;
}

/* 表格行焦点回调：整行 4 个 cell 一起染色（焦点在行 root 上，
 * 子 label 不会自动继承文本色）；普通态与 FOCUSED 态都写防状态样式覆盖 */
static void table_row_focus_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    rg_pb_table_row_t * row = (rg_pb_table_row_t *)lv_event_get_user_data(e);
    if(row == NULL) return;
    if(code == LV_EVENT_FOCUSED || code == LV_EVENT_DEFOCUSED) {
        uint32_t col = (code == LV_EVENT_FOCUSED) ? RG_COLOR_TEXT2 : RG_COLOR_TEXT1;
        for(int i = 0; i < 4; i++) {
            lv_obj_set_style_text_color(row->cells[i], lv_color_hex(col), 0);
            lv_obj_set_style_text_color(row->cells[i], lv_color_hex(col), LV_PART_MAIN | LV_STATE_FOCUSED);
        }
    }
}

static void init_table_row(rg_pb_table_row_t * row, lv_obj_t * parent)
{
    static const int32_t k_col_w[4] = {
        RG_PB_COL_NAME_W, RG_PB_COL_SIZE_W, RG_PB_COL_DUR_W, RG_PB_COL_TIME_W
    };
    row->root = rg_panel_create(parent);
    lv_obj_set_size(row->root, RG_PB_TABLE_W, RG_PB_TABLE_ROW_H);
    lv_obj_set_flex_flow(row->root, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row->root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    for(int i = 0; i < 4; i++) {
        row->cells[i] = lv_label_create(row->root);
        lv_obj_set_size(row->cells[i], k_col_w[i], LV_SIZE_CONTENT);
        lv_label_set_text(row->cells[i], "");
        lv_obj_set_style_text_align(row->cells[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(row->cells[i], rg_fonts()->inter_regular_14, 0);
        lv_obj_set_style_text_color(row->cells[i], lv_color_hex(RG_COLOR_TEXT1), 0);
    }
    lv_obj_set_hidden(row->root, true);
    lv_obj_add_event_cb(row->root, table_row_focus_cb, LV_EVENT_ALL, row);
}

/* 缩略图卡焦点在 root 上，子对象 card/caption 不会自动继承焦点状态，
 * 须借 FOCUSED/DEFOCUSED 事件手动转染 card 边框与 caption 文本色 */
static void apply_thumb_focus(rg_pb_thumb_card_t * card, bool focused)
{
    if(card == NULL || card->card == NULL) return;
    uint32_t border = focused ? RG_COLOR_BORDER2 : RG_COLOR_BORDER3;
    uint32_t text = focused ? RG_COLOR_TEXT2 : RG_COLOR_TEXT1;
    lv_obj_set_style_border_color(card->card, lv_color_hex(border), 0);
    if(card->caption != NULL) {
        lv_obj_set_style_text_color(card->caption, lv_color_hex(text), 0);
    }
}

static void thumb_card_focus_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    rg_pb_thumb_card_t * card = (rg_pb_thumb_card_t *)lv_event_get_user_data(e);
    if(code == LV_EVENT_FOCUSED) apply_thumb_focus(card, true);
    else if(code == LV_EVENT_DEFOCUSED) apply_thumb_focus(card, false);
}

/* 预创建一张缩略图卡：圆角裁剪的图片区 + 右下角时长 + 底部文件名。
 * COVER 对齐让任意比例缩略图铺满卡片不变形（裁边） */
static void init_thumb_card(rg_pb_thumb_card_t * card, lv_obj_t * parent)
{
    memset(card, 0, sizeof(*card));
    card->root = rg_panel_create(parent);
    lv_obj_set_size(card->root, RG_PB_THUMB_W, RG_PB_THUMB_H);

    card->card = rg_panel_create(card->root);
    lv_obj_set_size(card->card, RG_PB_THUMB_W, RG_PB_THUMB_IMG_H);
    lv_obj_set_pos(card->card, 0, 0);
    lv_obj_set_style_radius(card->card, 6, 0);
    lv_obj_set_style_bg_color(card->card, lv_color_hex(RG_COLOR_BG6), 0);
    lv_obj_set_style_bg_opa(card->card, RG_OPA_BG6, 0);
    lv_obj_set_style_border_width(card->card, 1, 0);
    lv_obj_set_overflow_visible(card->card, false);
    lv_obj_set_style_clip_corner(card->card, true, 0);

    card->thumb = lv_image_create(card->card);
    lv_obj_set_size(card->thumb, RG_PB_THUMB_W, RG_PB_THUMB_IMG_H);
    lv_obj_set_pos(card->thumb, 0, 0);
    lv_image_set_inner_align(card->thumb, LV_IMAGE_ALIGN_COVER);
    lv_obj_set_hidden(card->thumb, true);

    card->duration = lv_label_create(card->card);
    lv_obj_align(card->duration, LV_ALIGN_BOTTOM_RIGHT, -4, -3);
    lv_obj_set_style_text_font(card->duration, rg_fonts()->inter_regular_13, 0);
    lv_obj_set_style_text_color(card->duration, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(card->duration, "");

    card->caption = lv_label_create(card->root);
    lv_obj_set_pos(card->caption, 0, RG_PB_THUMB_IMG_H);
    lv_obj_set_size(card->caption, RG_PB_THUMB_W, 20);
    lv_label_set_long_mode(card->caption, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_font(card->caption, rg_fonts()->inter_regular_13, 0);
    lv_obj_set_style_text_color(card->caption, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_label_set_text(card->caption, "");

    apply_thumb_focus(card, false);
    lv_obj_set_hidden(card->root, true);
    lv_obj_add_event_cb(card->root, thumb_card_focus_cb, LV_EVENT_ALL, card);
}

/* 建列表屏 + 视频播放屏；st 提供画布尺寸/framed 形态/视图形态与初始过滤值。
 * framed 形态各区块 Y 坐标单独一套（让开边条与底部信息带） */
void rg_playback_view_init(rg_playback_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    memset(v, 0, sizeof(*v));
    v->is_thumb_view = (st->args.playback_view == UI_PLAYBACK_VIEW_THUMBNAIL);

    int32_t filter_y = st->framed_mode ? RG_PB_FILTER_Y_FRAMED : RG_PB_FILTER_Y_FULL;
    int32_t grid_y   = st->framed_mode ? RG_PB_GRID_Y_FRAMED   : RG_PB_GRID_Y_FULL;
    int32_t pager_b  = st->framed_mode ? RG_PB_PAGER_B_FRAMED  : RG_PB_PAGER_B_FULL;

    /* ---- 1. 回放列表主屏 ---- */
    v->screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->screen, false);
    lv_obj_set_style_bg_color(v->screen, lv_color_hex(RG_COLOR_BG3), 0);
    lv_obj_set_style_bg_opa(v->screen, RG_OPA_BG3, 0);

    v->page = rg_page_root_create(v->screen, st->canvas_w, st->content_h);

    v->filter_bar = rg_panel_create(v->page);
    lv_obj_set_pos(v->filter_bar, RG_PB_MARGIN_X, filter_y);
    lv_obj_set_flex_flow(v->filter_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->filter_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->filter_bar, RG_PB_FILTER_GAP, 0);

    rg_pb_btn_init(&v->btn_all, v->filter_bar, ui_i18n_text("all"), RG_PB_BTN_SMALL_W, RG_PB_BTN_H);
    /* 步进框统一 keep_arrow_space=true：编辑切换时过滤栏布局不跳动；
     * 分隔符用紧凑 label 文本（"-" / ":"）与 6px 占位条，避免 960 画布下挤压右侧按钮 */
    create_filter_gap(v->filter_bar, 6);
    v->spins[UI_MEDIA_FIELD_YEAR] = rg_date_spin_create(v->filter_bar, "2026", RG_PB_SPIN_W, true, true);
    create_filter_sep(v->filter_bar, "-");
    v->spins[UI_MEDIA_FIELD_MONTH] = rg_date_spin_create(v->filter_bar, "01", RG_PB_SPIN_W, true, true);
    create_filter_sep(v->filter_bar, "-");
    v->spins[UI_MEDIA_FIELD_DAY] = rg_date_spin_create(v->filter_bar, "01", RG_PB_SPIN_W, true, true);
    create_filter_gap(v->filter_bar, 6);
    v->spins[UI_MEDIA_FIELD_HOUR] = rg_date_spin_create(v->filter_bar, "00", RG_PB_SPIN_W, true, true);
    create_filter_sep(v->filter_bar, ":");
    v->spins[UI_MEDIA_FIELD_MINUTE] = rg_date_spin_create(v->filter_bar, "00", RG_PB_SPIN_W, true, true);
    create_filter_gap(v->filter_bar, 6);
    rg_pb_btn_init(&v->btn_search, v->filter_bar, ui_i18n_text("search"), RG_PB_BTN_SMALL_W, RG_PB_BTN_H);

    /* 右侧两模式按钮独立挂在 page 上：左侧 filter_bar 因步进框含占位箭头总高比
     * RG_PB_BTN_H 多约 14px，flex 居中后左侧按钮下移约 7px，故取 filter_y + 7 保持水平对齐 */
    rg_pb_btn_init(&v->btn_mode_play, v->page, ui_i18n_text("playMode"), RG_PB_BTN_MODE_W, RG_PB_BTN_H);
    lv_obj_align(v->btn_mode_play.root, LV_ALIGN_TOP_RIGHT, RG_PB_MODE_PLAY_X, filter_y + 7);
    rg_pb_btn_init(&v->btn_mode_delete, v->page, ui_i18n_text("deleteMode"), RG_PB_BTN_MODE_W, RG_PB_BTN_H);
    lv_obj_align(v->btn_mode_delete.root, LV_ALIGN_TOP_RIGHT, RG_PB_MODE_DEL_X, filter_y + 7);

    /* 中间内容容器 */
    v->list_container = rg_panel_create(v->page);
    if(v->is_thumb_view) {
        /* 网格间距动态计算：水平间隙 = 剩余宽度均分到 COLS+1 份，
         * 垂直居中垫 top pad，适配 1024/960 两种画布宽 */
        int32_t grid_w = st->canvas_w - 32;
        int32_t grid_h = st->content_h - grid_y - pager_b - RG_PB_BTN_H;
        int32_t h_gap  = (grid_w - RG_PB_THUMB_W * RG_PB_THUMB_COLS) / (RG_PB_THUMB_COLS + 1);
        int32_t used_h = RG_PB_THUMB_H * RG_PB_THUMB_ROWS + RG_PB_THUMB_V_GAP * (RG_PB_THUMB_ROWS - 1);
        int32_t v_pad  = (grid_h > used_h) ? ((grid_h - used_h) / 2) : 0;

        lv_obj_set_size(v->list_container, grid_w, grid_h);
        lv_obj_align(v->list_container, LV_ALIGN_TOP_MID, 0, grid_y);
        lv_obj_set_flex_flow(v->list_container, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_flex_align(v->list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_style_pad_column(v->list_container, h_gap, 0);
        lv_obj_set_style_pad_row(v->list_container, RG_PB_THUMB_V_GAP, 0);
        lv_obj_set_style_pad_left(v->list_container, h_gap, 0);
        lv_obj_set_style_pad_top(v->list_container, v_pad, 0);

        for(uint32_t i = 0; i < RG_PB_THUMB_MAX_ROWS; i++) {
            init_thumb_card(&v->thumb_cards[i], v->list_container);
        }
    } else {
        static const int32_t k_col_w[4] = {
            RG_PB_COL_NAME_W, RG_PB_COL_SIZE_W, RG_PB_COL_DUR_W, RG_PB_COL_TIME_W
        };
        static const char * const k_col_titles[4] = { "fileName", "fileSize", "duration", "fileTime" };

        lv_obj_set_size(v->list_container, RG_PB_TABLE_W, LV_SIZE_CONTENT);
        lv_obj_align(v->list_container, LV_ALIGN_TOP_MID, 0, grid_y);
        lv_obj_set_flex_flow(v->list_container, LV_FLEX_FLOW_COLUMN);

        v->table_header = rg_panel_create(v->list_container);
        lv_obj_set_size(v->table_header, RG_PB_TABLE_W, RG_PB_TABLE_HDR_H);
        lv_obj_set_flex_flow(v->table_header, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(v->table_header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_bg_color(v->table_header, lv_color_hex(RG_COLOR_BG6), 0);
        lv_obj_set_style_bg_opa(v->table_header, RG_OPA_BG6, 0);

        for(int i = 0; i < 4; i++) {
            v->table_header_cells[i] = lv_label_create(v->table_header);
            lv_obj_set_size(v->table_header_cells[i], k_col_w[i], LV_SIZE_CONTENT);
            lv_label_set_text(v->table_header_cells[i], ui_i18n_text(k_col_titles[i]));
            lv_obj_set_style_text_align(v->table_header_cells[i], LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_set_style_text_font(v->table_header_cells[i], rg_fonts()->misans_regular_14, 0);
            lv_obj_set_style_text_color(v->table_header_cells[i], lv_color_hex(RG_COLOR_TEXT1), 0);
        }

        for(uint32_t i = 0; i < RG_PB_TABLE_MAX_ROWS; i++) {
            init_table_row(&v->table_rows[i], v->list_container);
        }
    }

    /* 底部分页栏 */
    v->pager_bar = rg_panel_create(v->page);
    lv_obj_align(v->pager_bar, LV_ALIGN_BOTTOM_RIGHT, -RG_PB_MARGIN_X, -pager_b);
    lv_obj_set_flex_flow(v->pager_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->pager_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->pager_bar, RG_PB_PAGER_GAP, 0);

    rg_pb_btn_init(&v->btn_back, v->pager_bar, ui_i18n_text("exit"), RG_PB_BTN_BACK_W, RG_PB_BTN_H);
    rg_pb_btn_init(&v->btn_prev, v->pager_bar, ui_i18n_text("pageUp"), RG_PB_BTN_MODE_W, RG_PB_BTN_H);
    /* btn_page 仅为只读页码显示，不入焦点组（focus_obj_at 跳过） */
    rg_pb_btn_init(&v->btn_page, v->pager_bar, "1/1", RG_PB_BTN_SMALL_W, RG_PB_BTN_H);
    rg_pb_btn_init(&v->btn_next, v->pager_bar, ui_i18n_text("pageDown"), RG_PB_BTN_MODE_W, RG_PB_BTN_H);

    /* 删除二次确认弹窗（挂在 v->page 居中，默认隐藏） */
    v->delete_dialog = rg_panel_create(v->page);
    lv_obj_set_style_min_width(v->delete_dialog, 280, 0);
    lv_obj_set_style_max_width(v->delete_dialog, 460, 0);
    lv_obj_center(v->delete_dialog);
    lv_obj_set_flex_flow(v->delete_dialog, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v->delete_dialog, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(v->delete_dialog, 4, 0);
    lv_obj_set_style_bg_color(v->delete_dialog, lv_color_hex(RG_COLOR_BG2), 0);
    lv_obj_set_style_bg_opa(v->delete_dialog, RG_OPA_BG2, 0);
    lv_obj_set_style_border_width(v->delete_dialog, 1, 0);
    lv_obj_set_style_border_color(v->delete_dialog, lv_color_hex(RG_COLOR_BORDER2), 0);
    lv_obj_set_hidden(v->delete_dialog, true);

    v->delete_text = lv_label_create(v->delete_dialog);
    lv_obj_set_style_max_width(v->delete_text, 456, 0);
    lv_label_set_long_mode(v->delete_text, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_align(v->delete_text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(v->delete_text, rg_fonts()->misans_regular_16, 0);
    lv_obj_set_style_text_color(v->delete_text, lv_color_hex(RG_COLOR_TEXT1), 0);
    lv_obj_set_style_pad_hor(v->delete_text, 24, 0);
    lv_obj_set_style_pad_ver(v->delete_text, 16, 0);
    lv_label_set_text(v->delete_text, ui_i18n_text("deleteFileQuestion"));

    v->delete_ok = create_pb_dialog_btn(v->delete_dialog, ui_i18n_text("confirm"));
    v->delete_cancel = create_pb_dialog_btn(v->delete_dialog, ui_i18n_text("cancel"));

    /* ---- 2. 视频播放屏 ---- */
    /* 全透明：视频由底层硬件直出，这里只叠底部操作提示条；
     * video_page 兼作按键接收对象（入焦点组） */
    v->video_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(v->video_screen, false);
    lv_obj_set_style_bg_color(v->video_screen, lv_color_hex(RG_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(v->video_screen, 0, 0);

    v->video_page = rg_page_root_create(v->video_screen, st->canvas_w, st->content_h);

    v->play_bar = rg_panel_create(v->video_page);
    lv_obj_set_size(v->play_bar, RG_PLAYBAR_W, RG_PLAYBAR_H);
    lv_obj_align(v->play_bar, LV_ALIGN_BOTTOM_MID, 0, RG_PLAYBAR_Y);
    lv_obj_set_style_radius(v->play_bar, 12, 0);
    lv_obj_set_style_bg_color(v->play_bar, lv_color_hex(RG_COLOR_BG1), 0);
    lv_obj_set_style_bg_opa(v->play_bar, RG_OPA_BG1, 0);

    /* 三个操作图标坐标基于 RG_PLAYBAR_W=750 居中硬编码，调整播放条宽度需同步修改 */
    v->play_prev = lv_image_create(v->play_bar);
    lv_image_set_src(v->play_prev, IMAGES_PATH "playleft.png");
    lv_obj_set_pos(v->play_prev, 328, 35);

    v->play_stop = lv_image_create(v->play_bar);
    lv_image_set_src(v->play_stop, IMAGES_PATH "playstop.png");
    lv_obj_set_pos(v->play_stop, 363, 30);

    v->play_next = lv_image_create(v->play_bar);
    lv_image_set_src(v->play_next, IMAGES_PATH "playright.png");
    lv_obj_set_pos(v->play_next, 409, 35);

    rg_playback_view_sync_filters(v, &st->playback);
    rg_playback_view_refresh_modes(v, &st->playback);
    rg_playback_view_update_pager(v, &st->playback);
}

/* 销毁：先对全部缩略图槽调 ui_thumb_release 先解绑图像源再释放 RGB888 堆内存
 * （防 UAF 与泄漏），再删两棵屏树 */
void rg_playback_view_deinit(rg_playback_view_t * v)
{
    if(v == NULL) return;
    if(v->is_thumb_view) {
        for(uint32_t i = 0; i < RG_PB_THUMB_MAX_ROWS; i++) {
            ui_thumb_release(v->thumb_cards[i].thumb, &v->thumb_cards[i].img_slot);
        }
    }
    if(v->screen != NULL) {
        lv_obj_delete(v->screen);
        v->screen = NULL;
    }
    if(v->video_screen != NULL) {
        lv_obj_delete(v->video_screen);
        v->video_screen = NULL;
    }
    memset(v, 0, sizeof(*v));
}

/* 过滤栏数值同步：字段文本（含"全部"占位）由 kit 统一格式化 */
void rg_playback_view_sync_filters(rg_playback_view_t * v, const ui_media_browser_state_t * pb)
{
    if(v == NULL || pb == NULL) return;
    char buf[16];
    const char * all_str = ui_i18n_text("all");
    for(int f = 0; f < 5; f++) {
        ui_media_filter_text(pb, (ui_media_filter_field_t)f,
                             all_str, buf, sizeof(buf));
        if(v->spins[f].num_label != NULL) {
            lv_label_set_text(v->spins[f].num_label, buf);
        }
    }
}

void rg_playback_view_refresh_modes(rg_playback_view_t * v, const ui_media_browser_state_t * pb)
{
    if(v == NULL || pb == NULL) return;
    rg_pb_btn_set_highlight(&v->btn_mode_play, pb->mode == UI_MEDIA_MODE_PLAY);
    rg_pb_btn_set_highlight(&v->btn_mode_delete, pb->mode == UI_MEDIA_MODE_DELETE);
}

void rg_playback_view_update_pager(rg_playback_view_t * v, const ui_media_browser_state_t * pb)
{
    if(v == NULL || pb == NULL || v->btn_page.label == NULL) return;
    lv_label_set_text_fmt(v->btn_page.label, "%u/%u",
                          (unsigned)pb->paging.page,
                          (unsigned)pb->paging.page_count);
}

/* 填充当前页条目：前 count 个池对象复用显示，其余隐藏；
 * 缩略图经 kit ui_thumb_load_to_image 在 UI 线程同步 TJPGD 解码为 RGB888 堆缓冲，
 * 隐藏前须 ui_thumb_release 先解绑图像源再释放堆内存，防 UAF 与泄漏 */
void rg_playback_view_set_items(rg_playback_view_t * v,
                                const rg_pb_view_item_t * items,
                                uint16_t count)
{
    if(v == NULL) return;
    if(v->is_thumb_view) {
        if(count > RG_PB_THUMB_MAX_ROWS) count = RG_PB_THUMB_MAX_ROWS;
        for(uint16_t i = 0; i < count; i++) {
            rg_pb_thumb_card_t * card = &v->thumb_cards[i];
            const rg_pb_view_item_t * it = &items[i];

            (void)ui_thumb_load_to_image(card->thumb, &card->img_slot, it->thumb_path);
            lv_label_set_text(card->caption, it->file);
            /* 时长角标只对有duration的视频显示；照片隐藏 */
            if(it->media_type == 1U && it->duration[0] != '\0') {
                lv_label_set_text(card->duration, it->duration);
                lv_obj_set_hidden(card->duration, false);
            } else {
                lv_label_set_text(card->duration, "");
                lv_obj_set_hidden(card->duration, true);
            }
            apply_thumb_focus(card, false);
            lv_obj_set_hidden(card->root, false);
        }
        for(uint16_t i = count; i < RG_PB_THUMB_MAX_ROWS; i++) {
            rg_pb_thumb_card_t * card = &v->thumb_cards[i];
            ui_thumb_release(card->thumb, &card->img_slot);
            lv_obj_set_hidden(card->root, true);
        }
    } else {
        if(count > RG_PB_TABLE_MAX_ROWS) count = RG_PB_TABLE_MAX_ROWS;
        for(uint16_t i = 0; i < count; i++) {
            rg_pb_table_row_t * row = &v->table_rows[i];
            const rg_pb_view_item_t * it = &items[i];
            lv_label_set_text(row->cells[0], it->file);
            lv_label_set_text(row->cells[1], it->size);
            lv_label_set_text(row->cells[2], it->duration);
            lv_label_set_text(row->cells[3], it->time);
            lv_obj_set_hidden(row->root, false);
        }
        for(uint16_t i = count; i < RG_PB_TABLE_MAX_ROWS; i++) {
            lv_obj_set_hidden(v->table_rows[i].root, true);
        }
    }
}

void rg_playback_view_show_delete_dialog(rg_playback_view_t * v, const char * filename)
{
    if(v == NULL || v->delete_dialog == NULL || v->delete_text == NULL) return;
    char buf[160];
    if(filename != NULL && filename[0] != '\0') {
        snprintf(buf, sizeof(buf), "%s\n%s", ui_i18n_text("deleteFileQuestion"), filename);
    } else {
        snprintf(buf, sizeof(buf), "%s", ui_i18n_text("deleteFileQuestion"));
    }
    lv_label_set_text(v->delete_text, buf);
    lv_obj_set_hidden(v->delete_dialog, false);
    lv_obj_move_foreground(v->delete_dialog);
}

void rg_playback_view_hide_delete_dialog(rg_playback_view_t * v)
{
    if(v == NULL || v->delete_dialog == NULL) return;
    lv_obj_set_hidden(v->delete_dialog, true);
}

/* 槽位总数 = 固定前 9 槽 + 页内条目数 + 返回/上一页/下一页 3 槽 */
uint8_t rg_playback_view_focus_count(const rg_state_t * st)
{
    if(st == NULL) return 12U;
    uint32_t items = st->playback.paging.item_count;
    if(items > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) items = UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
    return (uint8_t)(9U + items + 3U);
}

/* 槽位→对象查表（与 playback_ctrl 的 NAV 分派顺序严格一致）：
 * 步进框返回 num_label（入组对象），条目按当前视图形态取卡/行 root；
 * 越界兜底回"全部"按钮，避免焦点丢失 */
lv_obj_t * rg_playback_view_focus_obj_at(rg_playback_view_t * v,
                                         const rg_state_t * st,
                                         uint8_t focus_idx)
{
    if(v == NULL || st == NULL) return NULL;
    uint16_t item_cnt = (uint16_t)st->playback.paging.item_count;
    if(focus_idx == 0U) return v->btn_all.root;
    if(focus_idx >= 1U && focus_idx <= 5U) return v->spins[focus_idx - 1U].num_label;
    if(focus_idx == 6U) return v->btn_search.root;
    if(focus_idx == 7U) return v->btn_mode_play.root;
    if(focus_idx == 8U) return v->btn_mode_delete.root;
    if(focus_idx >= 9U && focus_idx < 9U + item_cnt) {
        uint16_t k = (uint16_t)(focus_idx - 9U);
        return v->is_thumb_view ? v->thumb_cards[k].root : v->table_rows[k].root;
    }
    if(focus_idx == 9U + item_cnt) return v->btn_back.root;
    if(focus_idx == 9U + item_cnt + 1U) return v->btn_prev.root;
    if(focus_idx == 9U + item_cnt + 2U) return v->btn_next.root;
    return v->btn_all.root;
}

/* 语言切换：重译按钮/表头并同步阿拉伯语 RTL 文本方向，重新同步过滤文本 */
void rg_playback_view_relocalize(rg_playback_view_t * v, const rg_state_t * st)
{
    if(v == NULL || st == NULL) return;
    bool rtl = ui_i18n_is_rtl();
    lv_base_dir_t dir = rtl ? LV_BASE_DIR_RTL : LV_BASE_DIR_LTR;

    lv_obj_t * const btn_labels[] = {
        v->btn_all.label, v->btn_search.label,
        v->btn_mode_play.label, v->btn_mode_delete.label,
        v->btn_back.label, v->btn_prev.label, v->btn_next.label,
        v->delete_text, v->delete_ok, v->delete_cancel,
    };
    for(size_t i = 0; i < sizeof(btn_labels) / sizeof(btn_labels[0]); i++) {
        if(btn_labels[i] != NULL) {
            lv_obj_set_style_base_dir(btn_labels[i], dir, 0);
        }
    }

    lv_label_set_text(v->btn_all.label, ui_i18n_text("all"));
    lv_label_set_text(v->btn_search.label, ui_i18n_text("search"));
    lv_label_set_text(v->btn_mode_play.label, ui_i18n_text("playMode"));
    lv_label_set_text(v->btn_mode_delete.label, ui_i18n_text("deleteMode"));
    lv_label_set_text(v->btn_back.label, ui_i18n_text("exit"));
    lv_label_set_text(v->btn_prev.label, ui_i18n_text("pageUp"));
    lv_label_set_text(v->btn_next.label, ui_i18n_text("pageDown"));
    if(v->delete_ok != NULL) lv_label_set_text(v->delete_ok, ui_i18n_text("confirm"));
    if(v->delete_cancel != NULL) lv_label_set_text(v->delete_cancel, ui_i18n_text("cancel"));
    if(st->pb_delete_confirm_open) {
        rg_playback_view_show_delete_dialog(v, st->pb_delete_target);
    } else if(v->delete_text != NULL) {
        lv_label_set_text(v->delete_text, ui_i18n_text("deleteFileQuestion"));
    }
    if(!v->is_thumb_view) {
        static const char * const k_col_titles[4] = { "fileName", "fileSize", "duration", "fileTime" };
        for(int i = 0; i < 4; i++) {
            if(v->table_header_cells[i] != NULL) {
                lv_obj_set_style_base_dir(v->table_header_cells[i], dir, 0);
                lv_label_set_text(v->table_header_cells[i], ui_i18n_text(k_col_titles[i]));
            }
        }
    }
    rg_playback_view_sync_filters(v, &st->playback);
}

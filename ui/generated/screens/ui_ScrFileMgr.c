#include "ui.h"

lv_obj_t * ui_file_mgr_page = NULL;
lv_obj_t * ui_playback_storage_label = NULL;
lv_obj_t * ui_playback_filter_bar = NULL;
lv_obj_t * ui_playback_filter_clear = NULL;
lv_obj_t * ui_playback_filter_spacer1 = NULL;
lv_obj_t * ui_playback_filter_year = NULL;
lv_obj_t * ui_playback_filter_sep1 = NULL;
lv_obj_t * ui_playback_filter_month = NULL;
lv_obj_t * ui_playback_filter_sep2 = NULL;
lv_obj_t * ui_playback_filter_day = NULL;
lv_obj_t * ui_playback_filter_spacer2 = NULL;
lv_obj_t * ui_playback_filter_hour = NULL;
lv_obj_t * ui_playback_filter_sep3 = NULL;
lv_obj_t * ui_playback_filter_minute = NULL;
lv_obj_t * ui_playback_filter_spacer3 = NULL;
lv_obj_t * ui_playback_btn_search = NULL;
lv_obj_t * ui_playback_btn_play_mode = NULL;
lv_obj_t * ui_playback_btn_delete_mode = NULL;
lv_obj_t * ui_playback_list_container = NULL;
lv_obj_t * ui_playback_list_header = NULL;
lv_obj_t * ui_playback_header_name = NULL;
lv_obj_t * ui_playback_header_size = NULL;
lv_obj_t * ui_playback_header_duration = NULL;
lv_obj_t * ui_playback_header_time = NULL;
lv_obj_t * ui_playback_page_bar = NULL;
lv_obj_t * ui_playback_btn_back = NULL;
lv_obj_t * ui_playback_btn_prev_page = NULL;
lv_obj_t * ui_playback_btn_next_page = NULL;
lv_obj_t * ui_playback_page_indicator = NULL;
lv_obj_t * ui_playback_focus_list[24];
// event funtions

// build funtions

/* 设计稿配色（Figma: 4键热瞄 / 菜单-文件删除） */
#define FILEMGR_COLOR_TEXT 0xFFFFFF
#define FILEMGR_COLOR_ACCENT 0x2EEEFC
#define FILEMGR_COLOR_PANEL 0x122128
#define FILEMGR_COLOR_LINE 0x316671
#define FILEMGR_COLOR_ROW_SEL 0x316671

/* 焦点态样式：聚焦时青框青字，失焦时浅框白字 */
static void file_mgr_button_focus_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_current_target(e);
    lv_obj_t * label = ui_comp_get_child(btn, UI_COMP_BTN_BTNL);
    if(label == NULL) return;

    if(code == LV_EVENT_FOCUSED) {
        lv_obj_set_style_text_color(label, lv_color_hex(FILEMGR_COLOR_ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    } else if(code == LV_EVENT_DEFOCUSED) {
        lv_obj_set_style_text_color(label, lv_color_hex(FILEMGR_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

static void file_mgr_set_button_style(lv_obj_t * btn, uint32_t width, uint32_t height)
{
    lv_obj_set_width(btn, width);
    lv_obj_set_height(btn, height);
    lv_obj_set_style_bg_color(btn, lv_color_hex(FILEMGR_COLOR_PANEL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(btn, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(btn, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* 失焦：浅色边框 */
    lv_obj_set_style_border_color(btn, lv_color_hex(FILEMGR_COLOR_LINE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(btn, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* 聚焦：青色边框 */
    lv_obj_set_style_border_color(btn, lv_color_hex(FILEMGR_COLOR_ACCENT), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(btn, 255, LV_PART_MAIN | LV_STATE_FOCUSED);

    lv_obj_t * label = ui_comp_get_child(btn, UI_COMP_BTN_BTNL);
    if(label != NULL) {
        lv_obj_set_style_text_color(label, lv_color_hex(FILEMGR_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(label, ui_font_WebnarRegular20, LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    /* 后注册，覆盖组件默认的聚焦文字色 */
    lv_obj_add_event_cb(btn, file_mgr_button_focus_cb, LV_EVENT_FOCUSED | LV_EVENT_DEFOCUSED, NULL);
}

static void file_mgr_set_date_item(lv_obj_t * item, uint32_t num_width, const char * text)
{
    lv_obj_set_height(item, LV_SIZE_CONTENT);
    lv_obj_t * num = ui_comp_get_child(item, UI_COMP_DATEITEM_NUM);
    if(num == NULL) return;

    lv_obj_set_width(num, num_width);
    lv_label_set_text(num, text);

    lv_obj_set_style_text_color(num, lv_color_hex(FILEMGR_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(num, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(num, lv_color_hex(FILEMGR_COLOR_ACCENT), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_text_opa(num, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_text_align(num, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(num, ui_font_WebnarRegular15, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_radius(num, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(num, lv_color_hex(FILEMGR_COLOR_PANEL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(num, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(num, lv_color_hex(FILEMGR_COLOR_PANEL), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(num, 255, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(num, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(num, lv_color_hex(FILEMGR_COLOR_LINE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(num, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(num, lv_color_hex(FILEMGR_COLOR_ACCENT), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(num, 255, LV_PART_MAIN | LV_STATE_FOCUSED);

    /* 设计稿方格 28px 高：文字行高 20 + 上下 pad 3 + 边框 1 */
    lv_obj_set_style_pad_left(num, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(num, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(num, 3, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(num, 3, LV_PART_MAIN | LV_STATE_DEFAULT);
}

static lv_obj_t * file_mgr_create_separator(lv_obj_t * parent, const char * text, uint32_t width)
{
    lv_obj_t * sep = ui_list_label_create(parent);
    lv_label_set_text(sep, text);
    lv_obj_set_width(sep, width);
    lv_obj_set_style_text_align(sep, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(sep, lv_color_hex(FILEMGR_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(sep, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(sep, ui_font_WebnarRegular15, LV_PART_MAIN | LV_STATE_DEFAULT);
    return sep;
}

static lv_obj_t * file_mgr_create_spacer(lv_obj_t * parent, uint32_t width)
{
    lv_obj_t * spacer = ui_list_label_create(parent);
    lv_label_set_text(spacer, "");
    lv_obj_set_width(spacer, width);
    return spacer;
}

static void file_mgr_create_header_label(lv_obj_t * parent, lv_obj_t ** out, uint32_t width, const char * text)
{
    *out = lv_label_create(parent);
    lv_obj_set_width(*out, width);
    lv_obj_set_height(*out, LV_SIZE_CONTENT);
    lv_label_set_text(*out, text);
    lv_obj_set_style_text_align(*out, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(*out, ui_font_WebnarMedium18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(*out, lv_color_hex(FILEMGR_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(*out, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
}

void ui_file_mgr_page_screen_init(void)
{
    ui_file_mgr_page = lv_obj_create(NULL);
    lv_obj_set_scrollable(ui_file_mgr_page, false); /// Flags
    lv_obj_set_style_bg_color(ui_file_mgr_page, lv_color_hex(0x2E2D2F), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_file_mgr_page, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* 顶部存储信息：left 20 / top 20 / Webnar 20px */
    ui_playback_storage_label = lv_label_create(ui_file_mgr_page);
    lv_obj_set_x(ui_playback_storage_label, 20);
    lv_obj_set_y(ui_playback_storage_label, 20);
    lv_obj_set_width(ui_playback_storage_label, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_playback_storage_label, LV_SIZE_CONTENT);
    lv_label_set_text(ui_playback_storage_label, "0 Storage Files.");
    lv_obj_set_style_text_font(ui_playback_storage_label, ui_font_WebnarRegular20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_playback_storage_label, lv_color_hex(FILEMGR_COLOR_TEXT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_playback_storage_label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* 过滤栏：left 20 / top 67，行内间距 6（与设计稿逐格对齐） */
    ui_playback_filter_bar = lv_obj_create(ui_file_mgr_page);
    lv_obj_set_width(ui_playback_filter_bar, LV_SIZE_CONTENT); /// 1
    lv_obj_set_height(ui_playback_filter_bar, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_playback_filter_bar, 20);
    lv_obj_set_y(ui_playback_filter_bar, 67);
    lv_obj_set_flex_flow(ui_playback_filter_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_playback_filter_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(ui_playback_filter_bar, false); /// Flags
    lv_obj_set_style_radius(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_playback_filter_bar, 6, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* ALL：20..86，66x42，激活态青色边框 */
    ui_playback_filter_clear = ui_button_create(ui_playback_filter_bar);
    file_mgr_set_button_style(ui_playback_filter_clear, 66, 42);

    /* 间距补足到 16px（设计稿 ALL→年份 = 16） */
    ui_playback_filter_spacer1 = file_mgr_create_spacer(ui_playback_filter_bar, 4);

    /* 年份：102..157，55x28 */
    ui_playback_filter_year = ui_date_item_create(ui_playback_filter_bar);
    file_mgr_set_date_item(ui_playback_filter_year, 55, "2025");

    ui_playback_filter_sep1 = file_mgr_create_separator(ui_playback_filter_bar, "-", 5);

    /* 月份：174..217，43x28 */
    ui_playback_filter_month = ui_date_item_create(ui_playback_filter_bar);
    file_mgr_set_date_item(ui_playback_filter_month, 43, "12");

    ui_playback_filter_sep2 = file_mgr_create_separator(ui_playback_filter_bar, "-", 5);

    /* 日：234..277，43x28 */
    ui_playback_filter_day = ui_date_item_create(ui_playback_filter_bar);
    file_mgr_set_date_item(ui_playback_filter_day, 43, "30");

    ui_playback_filter_spacer2 = file_mgr_create_spacer(ui_playback_filter_bar, 4);

    /* 时：293..336，43x28 */
    ui_playback_filter_hour = ui_date_item_create(ui_playback_filter_bar);
    file_mgr_set_date_item(ui_playback_filter_hour, 43, "12");

    ui_playback_filter_sep3 = file_mgr_create_separator(ui_playback_filter_bar, ":", 3);

    /* 分：351..394，43x28 */
    ui_playback_filter_minute = ui_date_item_create(ui_playback_filter_bar);
    file_mgr_set_date_item(ui_playback_filter_minute, 43, "00");

    ui_playback_filter_spacer3 = file_mgr_create_spacer(ui_playback_filter_bar, 4);

    /* Search：410..501，91x42 */
    ui_playback_btn_search = ui_button_create(ui_playback_filter_bar);
    file_mgr_set_button_style(ui_playback_btn_search, 91, 42);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_search, UI_COMP_BTN_BTNL), "Search");

    /* Preview / Delete：右侧 710..1004 */
    /* 默认激活播放模式：青色边框 + 青字 */
    ui_playback_btn_play_mode = ui_button_create(ui_file_mgr_page);
    file_mgr_set_button_style(ui_playback_btn_play_mode, 154, 42);
    lv_obj_set_align(ui_playback_btn_play_mode, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_playback_btn_play_mode, 688);
    lv_obj_set_y(ui_playback_btn_play_mode, 67);
    lv_obj_set_style_radius(ui_playback_btn_play_mode, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_playback_btn_play_mode, 4, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_play_mode, UI_COMP_BTN_BTNL), "Preview Mode");

    /* 删除模式默认未激活：灰边框 + 白字 */
    ui_playback_btn_delete_mode = ui_button_create(ui_file_mgr_page);
    file_mgr_set_button_style(ui_playback_btn_delete_mode, 141, 42);
    lv_obj_set_align(ui_playback_btn_delete_mode, LV_ALIGN_TOP_LEFT);
    lv_obj_set_x(ui_playback_btn_delete_mode, 877);
    lv_obj_set_y(ui_playback_btn_delete_mode, 67);
    lv_obj_set_style_radius(ui_playback_btn_delete_mode, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_playback_btn_delete_mode, 4, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_delete_mode, UI_COMP_BTN_BTNL), "Delete Mode");

    /*
     * 默认播放模式激活：失焦边框跟随激活态（青/灰），
     * 聚焦时两个按钮都统一高亮青色。
     */
    lv_obj_set_style_border_color(ui_playback_btn_play_mode, lv_color_hex(FILEMGR_COLOR_ACCENT), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_playback_btn_delete_mode, lv_color_hex(FILEMGR_COLOR_LINE), LV_PART_MAIN | LV_STATE_DEFAULT);

    /* 列表：left 20 / top 129 / 宽 984 */
    ui_playback_list_container = lv_obj_create(ui_file_mgr_page);
    lv_obj_set_width(ui_playback_list_container, 984);
    lv_obj_set_x(ui_playback_list_container, 20);
    lv_obj_set_y(ui_playback_list_container, 129);
    lv_obj_set_height(ui_playback_list_container, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(ui_playback_list_container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_playback_list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_playback_list_container, false);
    lv_obj_set_style_bg_opa(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* 表头：984x48，深色底 + 底部 1px 分隔线 */
    ui_playback_list_header = lv_obj_create(ui_playback_list_container);
    lv_obj_set_width(ui_playback_list_header, 984);
    lv_obj_set_height(ui_playback_list_header, 48);
    lv_obj_set_scrollable(ui_playback_list_header, false);
    lv_obj_set_flex_flow(ui_playback_list_header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_playback_list_header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(ui_playback_list_header, lv_color_hex(FILEMGR_COLOR_PANEL), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_playback_list_header, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_playback_list_header, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui_playback_list_header, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_playback_list_header, lv_color_hex(FILEMGR_COLOR_LINE), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_playback_list_header, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* 列宽与设计稿一致：316 / 203 / 240 / 225 = 984 */
    file_mgr_create_header_label(ui_playback_list_header, &ui_playback_header_name, 316, "Name");
    file_mgr_create_header_label(ui_playback_list_header, &ui_playback_header_size, 203, "Size");
    file_mgr_create_header_label(ui_playback_list_header, &ui_playback_header_duration, 240, "Duration");
    file_mgr_create_header_label(ui_playback_list_header, &ui_playback_header_time, 225, "Time");

    /* 底部分页：Back / Previous / 1-2 / Next，右侧对齐，间距 16 */
    ui_playback_page_bar = lv_obj_create(ui_file_mgr_page);
    lv_obj_set_width(ui_playback_page_bar, LV_SIZE_CONTENT); /// 1
    lv_obj_set_height(ui_playback_page_bar, LV_SIZE_CONTENT); /// 1
    lv_obj_set_x(ui_playback_page_bar, -20);
    lv_obj_set_y(ui_playback_page_bar, -66);
    lv_obj_set_align(ui_playback_page_bar, LV_ALIGN_BOTTOM_RIGHT);
    lv_obj_set_flex_flow(ui_playback_page_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_playback_page_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_scrollable(ui_playback_page_bar, false); /// Flags
    lv_obj_set_style_radius(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_playback_page_bar, 16, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_playback_btn_back = ui_button_create(ui_playback_page_bar);
    file_mgr_set_button_style(ui_playback_btn_back, 100, 42);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_back, UI_COMP_BTN_BTNL), "Back");

    ui_playback_btn_prev_page = ui_button_create(ui_playback_page_bar);
    file_mgr_set_button_style(ui_playback_btn_prev_page, 99, 42);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_prev_page, UI_COMP_BTN_BTNL), "Previous");

    ui_playback_page_indicator = ui_button_create(ui_playback_page_bar);
    file_mgr_set_button_style(ui_playback_page_indicator, 42, 42);
    lv_label_set_text(ui_comp_get_child(ui_playback_page_indicator, UI_COMP_BTN_BTNL), "1/1");
    lv_obj_set_style_text_font(ui_comp_get_child(ui_playback_page_indicator, UI_COMP_BTN_BTNL),
                               ui_font_WebnarRegular13,
                               LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_playback_btn_next_page = ui_button_create(ui_playback_page_bar);
    file_mgr_set_button_style(ui_playback_btn_next_page, 69, 42);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_next_page, UI_COMP_BTN_BTNL), "Next");
}

void ui_file_mgr_page_screen_destroy(void)
{
    if(ui_file_mgr_page)
        lv_obj_del(ui_file_mgr_page);

    // NULL screen variables
    ui_file_mgr_page = NULL;
    ui_playback_storage_label = NULL;
    ui_playback_filter_bar = NULL;
    ui_playback_filter_clear = NULL;
    ui_playback_filter_spacer1 = NULL;
    ui_playback_filter_year = NULL;
    ui_playback_filter_sep1 = NULL;
    ui_playback_filter_month = NULL;
    ui_playback_filter_sep2 = NULL;
    ui_playback_filter_day = NULL;
    ui_playback_filter_spacer2 = NULL;
    ui_playback_filter_hour = NULL;
    ui_playback_filter_sep3 = NULL;
    ui_playback_filter_minute = NULL;
    ui_playback_filter_spacer3 = NULL;
    ui_playback_btn_search = NULL;
    ui_playback_btn_play_mode = NULL;
    ui_playback_btn_delete_mode = NULL;
    ui_playback_list_container = NULL;
    ui_playback_list_header = NULL;
    ui_playback_header_name = NULL;
    ui_playback_header_size = NULL;
    ui_playback_header_duration = NULL;
    ui_playback_header_time = NULL;
    ui_playback_page_bar = NULL;
    ui_playback_btn_back = NULL;
    ui_playback_btn_prev_page = NULL;
    ui_playback_btn_next_page = NULL;
    ui_playback_page_indicator = NULL;
}

#include "ui.h"

lv_obj_t * ui_file_mgr_page = NULL;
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

void ui_file_mgr_page_screen_init(void)
{
    ui_file_mgr_page = lv_obj_create(NULL);
    lv_obj_set_scrollable(ui_file_mgr_page, false); /// Flags
    lv_obj_set_style_bg_color(ui_file_mgr_page, lv_color_hex(0x2E2D2F), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_file_mgr_page, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_playback_filter_bar = lv_obj_create(ui_file_mgr_page);
    lv_obj_set_width(ui_playback_filter_bar, LV_SIZE_CONTENT); /// 1
    lv_obj_set_height(ui_playback_filter_bar, LV_SIZE_CONTENT); /// 1
    /* Top-left filter row */
    lv_obj_set_x(ui_playback_filter_bar, 16);
    lv_obj_set_y(ui_playback_filter_bar, 52);
    lv_obj_set_flex_flow(ui_playback_filter_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_playback_filter_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_playback_filter_bar, false); /// Flags
    lv_obj_set_style_radius(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_playback_filter_bar, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_playback_filter_bar, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_playback_filter_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_playback_filter_bar, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_playback_filter_clear = ui_button_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_clear, 0);
    lv_obj_set_y(ui_playback_filter_clear, 0);

    ui_playback_filter_spacer1 = ui_list_label_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_spacer1, 0);
    lv_obj_set_y(ui_playback_filter_spacer1, 0);
    lv_label_set_text(ui_playback_filter_spacer1, "   ");

    ui_playback_filter_year = ui_date_item_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_year, 0);
    lv_obj_set_y(ui_playback_filter_year, 0);
    lv_obj_set_width(ui_comp_get_child(ui_playback_filter_year, UI_COMP_DATEITEM_NUM), 60);

    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_year, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_year, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_year, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_year, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_playback_filter_sep1 = ui_list_label_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_sep1, 0);
    lv_obj_set_y(ui_playback_filter_sep1, 0);
    lv_label_set_text(ui_playback_filter_sep1, " - ");

    ui_playback_filter_month = ui_date_item_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_month, 0);
    lv_obj_set_y(ui_playback_filter_month, 0);
    lv_obj_set_width(ui_comp_get_child(ui_playback_filter_month, UI_COMP_DATEITEM_NUM), 60);

    lv_label_set_text(ui_comp_get_child(ui_playback_filter_month, UI_COMP_DATEITEM_NUM), "12");
    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_month, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_month, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_month, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_month, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_playback_filter_sep2 = ui_list_label_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_sep2, 0);
    lv_obj_set_y(ui_playback_filter_sep2, 0);
    lv_label_set_text(ui_playback_filter_sep2, " - ");

    ui_playback_filter_day = ui_date_item_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_day, 0);
    lv_obj_set_y(ui_playback_filter_day, 0);
    lv_obj_set_width(ui_comp_get_child(ui_playback_filter_day, UI_COMP_DATEITEM_NUM), 60);

    lv_label_set_text(ui_comp_get_child(ui_playback_filter_day, UI_COMP_DATEITEM_NUM), "30");

    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_day, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_day, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_day, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_day, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_playback_filter_spacer2 = ui_list_label_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_spacer2, 0);
    lv_obj_set_y(ui_playback_filter_spacer2, 0);
    lv_label_set_text(ui_playback_filter_spacer2, "   ");

    ui_playback_filter_hour = ui_date_item_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_hour, 0);
    lv_obj_set_y(ui_playback_filter_hour, 0);
    lv_obj_set_width(ui_comp_get_child(ui_playback_filter_hour, UI_COMP_DATEITEM_NUM), 60);

    lv_label_set_text(ui_comp_get_child(ui_playback_filter_hour, UI_COMP_DATEITEM_NUM), "12");

    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_hour, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_hour, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_hour, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_hour, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_playback_filter_sep3 = ui_list_label_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_sep3, 0);
    lv_obj_set_y(ui_playback_filter_sep3, 0);
    lv_label_set_text(ui_playback_filter_sep3, " : ");

    ui_playback_filter_minute = ui_date_item_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_minute, 0);
    lv_obj_set_y(ui_playback_filter_minute, 0);
    lv_obj_set_width(ui_comp_get_child(ui_playback_filter_minute, UI_COMP_DATEITEM_NUM), 60);

    lv_label_set_text(ui_comp_get_child(ui_playback_filter_minute, UI_COMP_DATEITEM_NUM), "59");
    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_minute, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_minute, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_comp_get_child(ui_playback_filter_minute, UI_COMP_DATEITEM_NUM),
                              lv_color_hex(0x122128),
                              LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(ui_comp_get_child(ui_playback_filter_minute, UI_COMP_DATEITEM_NUM), 255, LV_PART_MAIN | LV_STATE_FOCUSED);

    ui_playback_filter_spacer3 = ui_list_label_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_filter_spacer3, 0);
    lv_obj_set_y(ui_playback_filter_spacer3, 0);
    lv_label_set_text(ui_playback_filter_spacer3, "   ");

    ui_playback_btn_search = ui_button_create(ui_playback_filter_bar);
    lv_obj_set_x(ui_playback_btn_search, 0);
    lv_obj_set_y(ui_playback_btn_search, 0);
    lv_obj_set_width(ui_playback_btn_search, 70);

    lv_label_set_text(ui_comp_get_child(ui_playback_btn_search, UI_COMP_BTN_BTNL), "Search");

    /* Top-right mode buttons */
    ui_playback_btn_play_mode = ui_button_create(ui_file_mgr_page);
    lv_obj_set_width(ui_playback_btn_play_mode, 170);
    lv_obj_set_height(ui_playback_btn_play_mode, 36);
    lv_obj_set_align(ui_playback_btn_play_mode, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_playback_btn_play_mode, -194);
    lv_obj_set_y(ui_playback_btn_play_mode, 52);

    lv_label_set_text(ui_comp_get_child(ui_playback_btn_play_mode, UI_COMP_BTN_BTNL), "Playback Mode");

    ui_playback_btn_delete_mode = ui_button_create(ui_file_mgr_page);
    lv_obj_set_width(ui_playback_btn_delete_mode, 170);
    lv_obj_set_height(ui_playback_btn_delete_mode, 36);
    lv_obj_set_align(ui_playback_btn_delete_mode, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_x(ui_playback_btn_delete_mode, -14);
    lv_obj_set_y(ui_playback_btn_delete_mode, 52);

    lv_label_set_text(ui_comp_get_child(ui_playback_btn_delete_mode, UI_COMP_BTN_BTNL), "Deletion Mode");

    ui_playback_list_container = lv_obj_create(ui_file_mgr_page);
    lv_obj_set_width(ui_playback_list_container, 928);
    lv_obj_set_align(ui_playback_list_container, LV_ALIGN_TOP_MID);
    lv_obj_set_y(ui_playback_list_container, 104);
    lv_obj_set_height(ui_playback_list_container, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(ui_playback_list_container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ui_playback_list_container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_playback_list_container, false);
    lv_obj_set_style_bg_color(ui_playback_list_container, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_playback_list_container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_playback_list_header = lv_obj_create(ui_playback_list_container);
    lv_obj_set_width(ui_playback_list_header, 928);
    lv_obj_set_height(ui_playback_list_header, 36);
    lv_obj_set_scrollable(ui_playback_list_header, false);
    lv_obj_set_flex_flow(ui_playback_list_header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_playback_list_header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    lv_obj_set_style_bg_color(ui_playback_list_header, lv_color_hex(0x122128), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_playback_list_header, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_radius(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_playback_list_header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_playback_header_name = lv_label_create(ui_playback_list_header);
    lv_obj_set_width(ui_playback_header_name, 300);
    lv_obj_set_height(ui_playback_header_name, LV_SIZE_CONTENT);
    lv_label_set_text(ui_playback_header_name, "Name");
    lv_obj_set_style_text_align(ui_playback_header_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_playback_header_name, ui_font_WebnarMedium18, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_playback_header_name,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_Text);
    ui_object_set_themeable_style_property(ui_playback_header_name,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_Text);

    ui_playback_header_size = lv_label_create(ui_playback_list_header);
    lv_obj_set_width(ui_playback_header_size, 199);
    lv_obj_set_height(ui_playback_header_size, LV_SIZE_CONTENT);
    lv_label_set_text(ui_playback_header_size, "Size");
    lv_obj_set_style_text_align(ui_playback_header_size, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_playback_header_size, ui_font_WebnarMedium18, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_playback_header_size,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_Text);
    ui_object_set_themeable_style_property(ui_playback_header_size,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_Text);

    ui_playback_header_duration = lv_label_create(ui_playback_list_header);
    lv_obj_set_width(ui_playback_header_duration, 220);
    lv_obj_set_height(ui_playback_header_duration, LV_SIZE_CONTENT);
    lv_label_set_text(ui_playback_header_duration, "Duration");
    lv_obj_set_style_text_align(ui_playback_header_duration, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_playback_header_duration, ui_font_WebnarMedium18, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_playback_header_duration,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_Text);
    ui_object_set_themeable_style_property(ui_playback_header_duration,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_Text);

    ui_playback_header_time = lv_label_create(ui_playback_list_header);
    lv_obj_set_width(ui_playback_header_time, 209);
    lv_obj_set_height(ui_playback_header_time, LV_SIZE_CONTENT);
    lv_label_set_text(ui_playback_header_time, "Time");
    lv_obj_set_style_text_align(ui_playback_header_time, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_playback_header_time, ui_font_WebnarMedium18, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(ui_playback_header_time,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_Text);
    ui_object_set_themeable_style_property(ui_playback_header_time,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_Text);

    ui_playback_page_bar = lv_obj_create(ui_file_mgr_page);
    lv_obj_set_width(ui_playback_page_bar, LV_SIZE_CONTENT); /// 1
    lv_obj_set_height(ui_playback_page_bar, LV_SIZE_CONTENT); /// 1
    /* Bottom-right pagination */
    lv_obj_set_x(ui_playback_page_bar, -16);
    lv_obj_set_y(ui_playback_page_bar, -74);
    lv_obj_set_align(ui_playback_page_bar, LV_ALIGN_BOTTOM_RIGHT);
    lv_obj_set_flex_flow(ui_playback_page_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ui_playback_page_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_scrollable(ui_playback_page_bar, false); /// Flags
    lv_obj_set_style_radius(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_playback_page_bar, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_playback_page_bar, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(ui_playback_page_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(ui_playback_page_bar, 12, LV_PART_MAIN | LV_STATE_DEFAULT);

    /* Keep Back in codebase but hide it to match reference layout */
    ui_playback_btn_back = ui_button_create(ui_playback_page_bar);
    lv_obj_set_width(ui_playback_btn_back, 100);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_back, UI_COMP_BTN_BTNL), "Back");

    ui_playback_btn_prev_page = ui_button_create(ui_playback_page_bar);
    lv_obj_set_width(ui_playback_btn_prev_page, 170);
    lv_obj_set_height(ui_playback_btn_prev_page, 36);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_prev_page, UI_COMP_BTN_BTNL), "Previous Page");

    ui_playback_page_indicator = ui_button_create(ui_playback_page_bar);
    lv_label_set_text(ui_comp_get_child(ui_playback_page_indicator, UI_COMP_BTN_BTNL), "1/1");

    ui_playback_btn_next_page = ui_button_create(ui_playback_page_bar);
    lv_obj_set_width(ui_playback_btn_next_page, 170);
    lv_obj_set_height(ui_playback_btn_next_page, 36);
    lv_label_set_text(ui_comp_get_child(ui_playback_btn_next_page, UI_COMP_BTN_BTNL), "Next Page");
}

void ui_file_mgr_page_screen_destroy(void)
{
    if(ui_file_mgr_page)
        lv_obj_del(ui_file_mgr_page);

    // NULL screen variables
    ui_file_mgr_page = NULL;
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

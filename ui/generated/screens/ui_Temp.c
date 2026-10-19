//
// Created by Administrator on 2026/4/20.
//

#include "ui.h"

lv_obj_t * ui_temp_page = NULL;
lv_obj_t * ui_temp_distance_box = NULL;
lv_obj_t * ui_temp_distance_label = NULL;

void ui_temp_page_screen_init(void)
{
    ui_temp_page = lv_obj_create(NULL);
    lv_obj_set_scrollable(ui_temp_page, false); /// Flags
    ui_object_set_themeable_style_property(ui_temp_page,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_BG_COLOR,
                                           _ui_theme_color_transparent);
    ui_object_set_themeable_style_property(ui_temp_page,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_transparent);

    ui_temp_distance_box = ui_panel_create(ui_temp_page);
    lv_obj_set_width(ui_temp_distance_box, 120);
    lv_obj_set_height(ui_temp_distance_box, 40);
    lv_obj_set_x(ui_temp_distance_box, -20);
    lv_obj_set_y(ui_temp_distance_box, 40);
    lv_obj_set_align(ui_temp_distance_box, LV_ALIGN_TOP_RIGHT);
    lv_obj_set_hidden(ui_temp_distance_box, true); /// Flags

    ui_temp_distance_label = lv_label_create(ui_temp_distance_box);
    lv_obj_set_width(ui_temp_distance_label, LV_SIZE_CONTENT); /// 1
    lv_obj_set_height(ui_temp_distance_label, LV_SIZE_CONTENT); /// 1
    lv_obj_set_align(ui_temp_distance_label, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_temp_distance_label, "----M");
    ui_object_set_themeable_style_property(ui_temp_distance_label,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_Text);
    ui_object_set_themeable_style_property(ui_temp_distance_label,
                                           LV_PART_MAIN | LV_STATE_DEFAULT,
                                           LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_Text);
    lv_obj_set_style_text_font(ui_temp_distance_label, ui_font_WebnarRegular24, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_move_to_index(ui_temp_distance_label, 0);
}

void ui_temp_page_screen_destroy(void)
{
    if(ui_temp_page)
        lv_obj_del(ui_temp_page);

    // NULL screen variables
    ui_temp_page = NULL;
    ui_temp_distance_box = NULL;
    ui_temp_distance_label = NULL;
}

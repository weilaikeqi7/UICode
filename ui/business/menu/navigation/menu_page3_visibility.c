//
// Created by jinxing on 2026/1/5.
//

#include "menu_visibility.h"
#include "menu_layout.h"
#include "ui_focus_manager.h"

void show_menu_page3_item2_item2(void)
{
    lv_label_set_text_fmt(ui_comp_get_child(ui_number_digit1, UI_COMP_NUM_PANELNUM_LABEL), "%c", UI_STATE_DECLINATION.sign);
    lv_label_set_text_fmt(ui_comp_get_child(ui_number_digit2, UI_COMP_NUM_PANELNUM_LABEL), "%d", UI_STATE_DECLINATION.deg_hundreds);
    lv_label_set_text_fmt(ui_comp_get_child(ui_number_digit3, UI_COMP_NUM_PANELNUM_LABEL), "%d", UI_STATE_DECLINATION.deg_tens);
    lv_label_set_text_fmt(ui_comp_get_child(ui_number_digit4, UI_COMP_NUM_PANELNUM_LABEL), "%d", UI_STATE_DECLINATION.deg_ones);
    lv_label_set_text_fmt(ui_comp_get_child(ui_number_digit5, UI_COMP_NUM_PANELNUM_LABEL), "%d", UI_STATE_DECLINATION.frac_tenths);
    lv_label_set_text_fmt(ui_comp_get_child(ui_number_digit6, UI_COMP_NUM_PANELNUM_LABEL), "%d", UI_STATE_DECLINATION.frac_hundredths);

    lv_obj_set_hidden(ui_number_input, false);

    lv_obj_t * objects[] = {
        ui_comp_get_child(ui_number_digit1, UI_COMP_NUM_PANELNUM),
        ui_comp_get_child(ui_number_digit2, UI_COMP_NUM_PANELNUM),
        ui_comp_get_child(ui_number_digit3, UI_COMP_NUM_PANELNUM),
        ui_comp_get_child(ui_number_digit4, UI_COMP_NUM_PANELNUM),
        ui_comp_get_child(ui_number_digit5, UI_COMP_NUM_PANELNUM),
        ui_comp_get_child(ui_number_digit6, UI_COMP_NUM_PANELNUM),
        ui_number_input_ok,
        ui_number_input_cancel,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page3_item2_item2(void)
{
    lv_obj_set_hidden(ui_number_input, true);
    lv_obj_set_state(ui_compass_calib_row_declination, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {ui_compass_calib_row_calibration, ui_compass_calib_row_declination, ui_compass_calib_row_return};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_compass_calib_row_declination);
    menu_layout_apply();
}

void show_menu_page3_item6(void)
{
    lv_obj_set_hidden(ui_menu_settings, false);

    lv_obj_t * objects[] = {
        ui_settings_row_date, ui_settings_row_time, ui_settings_row_language,
        ui_settings_row_factory_reset, ui_settings_row_format_sd, ui_settings_row_system_info,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page3_item6(void)
{
    lv_obj_set_hidden(ui_menu_settings, true);
    lv_obj_set_state(ui_rowsetting, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_rowstandby, ui_rowcompasscalibration, ui_rowdeadpixel,
        ui_rowstatusbar, ui_rowdeletefile, ui_rowsetting,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_rowsetting);
    menu_layout_apply();
}

void show_menu_page3_item6_item1(void)
{
    lv_obj_set_hidden(ui_date_editor, false);

    lv_obj_t * objects[] = {
        ui_date_editor_year, ui_date_editor_month, ui_date_editor_day, ui_date_editor_confirm,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    UI_STATE_DATE.year = (ROE_S16)g_datetime.year;
    UI_STATE_DATE.month = (ROE_S8)g_datetime.month;
    UI_STATE_DATE.day = (ROE_S8)g_datetime.day;
    UI_STATE_TIME.hour = (ROE_S8)g_datetime.hour;
    UI_STATE_TIME.min = (ROE_S8)g_datetime.min;
    UI_STATE_TIME.sec = (ROE_S8)0;
    lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_year, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.year);
    lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_month, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.month);
    lv_label_set_text_fmt(ui_comp_get_child(ui_date_editor_day, UI_COMP_ROWITEM1_LABEL), "%d", UI_STATE_DATE.day);
    menu_layout_apply();
}

void hidden_menu_page3_item6_item1(void)
{
    lv_obj_set_hidden(ui_date_editor, true);
    lv_obj_set_state(ui_settings_row_date, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_settings_row_date, ui_settings_row_time, ui_settings_row_language,
        ui_settings_row_factory_reset, ui_settings_row_format_sd, ui_settings_row_system_info,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void show_menu_page3_item6_item2(void)
{
    lv_obj_set_hidden(ui_time_editor, false);

    lv_obj_t * objects[] = {ui_time_editor_hour, ui_time_editor_minute, ui_time_editor_confirm};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    UI_STATE_DATE.year = (ROE_S16)g_datetime.year;
    UI_STATE_DATE.month = (ROE_S8)g_datetime.month;
    UI_STATE_DATE.day = (ROE_S8)g_datetime.day;
    UI_STATE_TIME.hour = (ROE_S8)g_datetime.hour;
    UI_STATE_TIME.min = (ROE_S8)g_datetime.min;
    UI_STATE_TIME.sec = (ROE_S8)0;
    lv_label_set_text_fmt(ui_comp_get_child(ui_time_editor_hour, UI_COMP_ROWITEM1_LABEL), "%02d", UI_STATE_TIME.hour);
    lv_label_set_text_fmt(ui_comp_get_child(ui_time_editor_minute, UI_COMP_ROWITEM1_LABEL), "%02d", UI_STATE_TIME.min);
    menu_layout_apply();
}

void hidden_menu_page3_item6_item2(void)
{
    lv_obj_set_hidden(ui_time_editor, true);
    lv_obj_set_state(ui_settings_row_time, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_settings_row_date, ui_settings_row_time, ui_settings_row_language,
        ui_settings_row_factory_reset, ui_settings_row_format_sd, ui_settings_row_system_info,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_settings_row_time);
    menu_layout_apply();
}

void show_menu_page3_item6_item4(void)
{
    lv_obj_set_hidden(ui_dialog_factory_reset, false);

    lv_obj_t * objects[] = {ui_dialog_factory_reset_ok, ui_dialog_factory_reset_cancel};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_dialog_factory_reset_cancel);
    menu_layout_apply();
}

void hidden_menu_page3_item6_item4(void)
{
    lv_obj_set_hidden(ui_dialog_factory_reset, true);
    lv_obj_set_state(ui_settings_row_factory_reset, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_settings_row_date, ui_settings_row_time, ui_settings_row_language,
        ui_settings_row_factory_reset, ui_settings_row_format_sd, ui_settings_row_system_info,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_settings_row_factory_reset);
    menu_layout_apply();
}

void show_menu_page3_item6_item5(void)
{
    lv_obj_set_hidden(ui_dialog_info, false);

    lv_obj_t * objects[] = {ui_dialog_info_ok};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page3_item6_item5(void)
{
    lv_obj_set_hidden(ui_dialog_info, true);
    lv_obj_set_state(ui_settings_row_system_info, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_settings_row_date, ui_settings_row_time, ui_settings_row_language,
        ui_settings_row_factory_reset, ui_settings_row_format_sd, ui_settings_row_system_info,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_settings_row_system_info);
    menu_layout_apply();
}

void show_menu_page3_item6_item6(void)
{
    lv_obj_set_hidden(ui_dialog_format_sd, false);

    lv_obj_t * objects[] = {
        ui_comp_get_child(ui_dialog_format_sd, UI_COMP_DIALOGEG_DIALOGOK),
        ui_comp_get_child(ui_dialog_format_sd, UI_COMP_DIALOGEG_DIALOGCANCEL),
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(objects[1]);
    menu_layout_apply();
}

void hidden_menu_page3_item6_item6(void)
{
    lv_obj_set_hidden(ui_dialog_format_sd, true);
    lv_obj_set_state(ui_settings_row_format_sd, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_settings_row_date, ui_settings_row_time, ui_settings_row_language,
        ui_settings_row_factory_reset, ui_settings_row_format_sd, ui_settings_row_system_info,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_settings_row_format_sd);
    menu_layout_apply();
}

void show_menu_page3_item3_item1(void)
{
    lv_obj_set_hidden(ui_bad_pixel_panel, false);

    lv_obj_t * objects[] = {
        ui_bad_pixel_threshold_row, ui_bad_pixel_clear_row, ui_bad_pixel_restore_row,
        ui_bad_pixel_save_row, ui_bad_pixel_return_row,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    lv_label_set_text_fmt(ui_comp_get_child(ui_bad_pixel_threshold_row, UI_COMP_MCITEM_MCP2P1L2),
                          "%u",
                          g_app.bad_point.threshold);
    lv_label_set_text_fmt(ui_comp_get_child(ui_bad_pixel_count_row, UI_COMP_MCITEM_MCP2P1L2), "%u", g_app.bad_point.bpnum);
    menu_layout_apply();
}

void hidden_menu_page3_item3_item1(void)
{
    lv_obj_set_hidden(ui_bad_pixel_panel, true);
    lv_obj_set_state(ui_rowdeadpixel, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_rowstandby, ui_rowcompasscalibration, ui_rowdeadpixel,
        ui_rowstatusbar, ui_rowdeletefile, ui_rowsetting,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_rowdeadpixel);
    menu_layout_apply();
}

void show_menu_page3_item2_item1(void)
{
    lv_obj_set_hidden(ui_dialog_compass_calib, false);

    lv_obj_t * objects[] = {
        ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGOK),
        ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGCANCEL),
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page3_item2_item1(void)
{
    lv_obj_set_hidden(ui_dialog_compass_calib, true);
    lv_obj_set_state(ui_compass_calib_row_calibration, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {ui_compass_calib_row_calibration, ui_compass_calib_row_declination, ui_compass_calib_row_return};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_compass_calib_row_calibration);
    menu_layout_apply();
}

void show_menu_page3_item3_item1_item3(void)
{
    lv_obj_set_hidden(ui_dialog_pixel_clear, false);

    lv_obj_t * objects[] = {
        ui_comp_get_child(ui_dialog_pixel_clear, UI_COMP_DIALOGEG_DIALOGOK),
        ui_comp_get_child(ui_dialog_pixel_clear, UI_COMP_DIALOGEG_DIALOGCANCEL),
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page3_item3_item1_item3(void)
{
    lv_obj_set_hidden(ui_dialog_pixel_clear, true);
    lv_obj_set_state(ui_bad_pixel_clear_row, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_bad_pixel_threshold_row, ui_bad_pixel_clear_row, ui_bad_pixel_restore_row,
        ui_bad_pixel_save_row, ui_bad_pixel_return_row,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_bad_pixel_clear_row);
    menu_layout_apply();
}

//
// Created by jinxing on 2026/1/5.
//

#include "menu_visibility.h"
#include "menu_layout.h"

#include "ui/business/reticle/distance_editor.h"
#include "ui_ipc_request_sender.h"
#include "reticle_feature.h"
#include "ui_focus_manager.h"
#include "menu_builder.h"

void show_menu_page1(void)
{
    menu_top_show_page(0);
    lv_obj_set_hidden(ui_menu_page1_title, false);
    /* 菜单打开时一律隐藏横滚条：它会与菜单区域重叠。
     * 不依赖 tilt 状态，避免状态不同步时残留。 */
    lv_obj_set_hidden(ui_attitude_roll, true);
    menu_layout_apply();
}

void hidden_menu_page1(void)
{
    menu_top_hide();
    lv_obj_set_hidden(ui_menu_page1_title, true);
    if(g_app.video.tilt == ON)
        lv_obj_set_hidden(ui_attitude_roll, false);
    UiIpcSendExitMenuRequest(global_parameters.send_msg_queue_id);
    menu_layout_apply();
}

void show_menu_page1_item1(void)
{
    lv_obj_set_hidden(ui_menu_page2, false);

    lv_obj_t * objects[] = {ui_lrf_row_switch, ui_lrf_row_single_measure, ui_lrf_row_continuous_measure, ui_lrf_row_unit, ui_lrf_row_return};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page1_item1(void)
{
    lv_obj_set_hidden(ui_menu_page2, true);
    lv_obj_set_state(ui_rowlrf, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_rowlrf, ui_rowimagemode, ui_rowbrightness, ui_rowcontrast,
        ui_rowsharpness, ui_rowexpansion, ui_rowpip,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void show_menu_page1_item2(void)
{
    lv_obj_set_hidden(ui_submenu_image_mode, false);

    lv_obj_t * objects[] = {
        ui_image_mode_row_white_hot, ui_image_mode_row_black_hot, ui_image_mode_row_iron_red, ui_image_mode_row_desert_yellow, ui_image_mode_row_green_hot,
        ui_image_mode_row_red_hot, ui_image_mode_row_highlight, ui_image_mode_row_outline, ui_image_mode_row_return,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page1_item2(void)
{
    lv_obj_set_hidden(ui_submenu_image_mode, true);
    lv_obj_set_state(ui_rowimagemode, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_rowlrf, ui_rowimagemode, ui_rowbrightness, ui_rowcontrast,
        ui_rowsharpness, ui_rowexpansion, ui_rowpip,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));

    ui_focus_group_focus(ui_rowimagemode);
    menu_layout_apply();
}

void show_menu_page2(void)
{
    menu_top_show_page(1);
    lv_obj_set_hidden(ui_menu_page1_title, false);
    lv_obj_set_hidden(ui_attitude_roll, true);
    menu_layout_apply();
}

void hidden_menu_page2(void)
{
    menu_top_hide();
    lv_obj_set_hidden(ui_menu_page1_title, true);
    if(g_app.video.tilt == ON)
        lv_obj_set_hidden(ui_attitude_roll, false);
    UiIpcSendExitMenuRequest(global_parameters.send_msg_queue_id);
    menu_layout_apply();
}

void show_menu_page3(void)
{
    menu_top_show_page(2);
    lv_obj_set_hidden(ui_menu_page1_title, false);
    lv_obj_set_hidden(ui_attitude_roll, true);
    menu_layout_apply();
}

void hidden_menu_page3(void)
{
    menu_top_hide();
    lv_obj_set_hidden(ui_menu_page1_title, true);
    if(g_app.video.tilt == ON)
        lv_obj_set_hidden(ui_attitude_roll, false);
    UiIpcSendExitMenuRequest(global_parameters.send_msg_queue_id);
    menu_layout_apply();
}

void show_menu_page3_item1(void)
{
    lv_obj_set_hidden(ui_submenu_standby, false);

    lv_obj_t * objects[] = {ui_standby_row_switch, ui_standby_row_time, ui_standby_row_return};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page3_item1(void)
{
    lv_obj_set_hidden(ui_submenu_standby, true);
    lv_obj_set_state(ui_rowstandby, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_rowstandby, ui_rowcompasscalibration, ui_rowdeadpixel,
        ui_rowstatusbar, ui_rowdeletefile, ui_rowsetting,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void show_menu_page3_item2(void)
{
    lv_obj_set_hidden(ui_submenu_compass_calib, false);

    lv_obj_t * objects[] = {ui_compass_calib_row_calibration, ui_compass_calib_row_declination, ui_compass_calib_row_return};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page3_item2(void)
{
    lv_obj_set_hidden(ui_submenu_compass_calib, true);
    lv_obj_set_state(ui_rowcompasscalibration, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_rowstandby, ui_rowcompasscalibration, ui_rowdeadpixel,
        ui_rowstatusbar, ui_rowdeletefile, ui_rowsetting,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_rowcompasscalibration);
    menu_layout_apply();
}

void show_menu_page3_item3(void)
{
    lv_obj_set_hidden(ui_bad_pixel_menu, false);

    lv_obj_t * objects[] = {ui_bad_pixel_repair_row, ui_hot_pixel_repair_row, ui_bad_pixel_menu_return};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    menu_layout_apply();
}

void hidden_menu_page3_item3(void)
{
    lv_obj_set_hidden(ui_bad_pixel_menu, true);
    lv_obj_set_hidden(ui_hot_pixel_panel, true);
    lv_obj_set_state(ui_bad_pixel_repair_row, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_hot_pixel_repair_row, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_rowdeadpixel, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {
        ui_rowstandby, ui_rowcompasscalibration, ui_rowdeadpixel,
        ui_rowstatusbar, ui_rowdeletefile, ui_rowsetting,
    };
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_rowdeadpixel);
    menu_layout_apply();
}

void hidden_all_menu(void)
{
    if(g_app.video.tilt == ON)
        lv_obj_set_hidden(ui_attitude_roll, false);
    lv_obj_set_hidden(ui_menu_page1_title, true);
    lv_obj_set_hidden(ui_menu_page1_window1, true);
    lv_obj_set_hidden(ui_menu_page1_window2, true);
    lv_obj_set_hidden(ui_menu_page1_window3, true);
    lv_obj_set_hidden(ui_menu_page2, true);
    lv_obj_set_state(ui_rowlrf, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_rowimagemode, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_rowbrightness, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_rowcontrast, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_rowsharpness, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_lrf_row_unit, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_submenu_image_mode, true);
    lv_obj_set_state(ui_rowreticle, LV_STATE_USER_1, false);
    dialog_close(ui_dialog_save_reticle);
    dialog_close(ui_dialog_save_changes);
    dialog_close(s_dlg_zero);
    distance_editor_close();
    reticle_feature_clear_user_dirty();
    reticle_feature_close();
    lv_obj_set_hidden(ui_submenu_standby, true);
    lv_obj_set_state(ui_rowstandby, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_submenu_compass_calib, true);
    lv_obj_set_state(ui_rowcompasscalibration, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_bad_pixel_menu, true);
    lv_obj_set_state(ui_rowdeadpixel, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_dialog_pixel_clear, true);
    lv_obj_set_state(ui_bad_pixel_clear_row, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_menu_settings, true);
    lv_obj_set_state(ui_rowsetting, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_standby_row_time, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_dialog_compass_calib, true);
    lv_obj_set_state(ui_compass_calib_row_calibration, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_number_input, true);
    lv_obj_set_state(ui_compass_calib_row_declination, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_comp_get_child(ui_number_digit1, UI_COMP_NUM_PANELNUM), LV_STATE_USER_1, false);
    lv_obj_set_state(ui_comp_get_child(ui_number_digit2, UI_COMP_NUM_PANELNUM), LV_STATE_USER_1, false);
    lv_obj_set_state(ui_comp_get_child(ui_number_digit3, UI_COMP_NUM_PANELNUM), LV_STATE_USER_1, false);
    lv_obj_set_state(ui_comp_get_child(ui_number_digit4, UI_COMP_NUM_PANELNUM), LV_STATE_USER_1, false);
    lv_obj_set_state(ui_comp_get_child(ui_number_digit5, UI_COMP_NUM_PANELNUM), LV_STATE_USER_1, false);
    lv_obj_set_state(ui_comp_get_child(ui_number_digit6, UI_COMP_NUM_PANELNUM), LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit1, UI_COMP_NUM_IMAGEUP), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit1, UI_COMP_NUM_IMAGEDOWN), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit2, UI_COMP_NUM_IMAGEUP), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit2, UI_COMP_NUM_IMAGEDOWN), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit3, UI_COMP_NUM_IMAGEUP), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit3, UI_COMP_NUM_IMAGEDOWN), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit4, UI_COMP_NUM_IMAGEUP), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit4, UI_COMP_NUM_IMAGEDOWN), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit5, UI_COMP_NUM_IMAGEUP), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit5, UI_COMP_NUM_IMAGEDOWN), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit6, UI_COMP_NUM_IMAGEUP), true);
    lv_obj_set_hidden(ui_comp_get_child(ui_number_digit6, UI_COMP_NUM_IMAGEDOWN), true);
    lv_obj_set_hidden(ui_bad_pixel_panel, true);
    lv_obj_set_hidden(ui_hot_pixel_panel, true);
    lv_obj_set_state(ui_bad_pixel_repair_row, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_hot_pixel_repair_row, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_bad_pixel_threshold_row, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_date_editor, true);
    lv_obj_set_state(ui_settings_row_date, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_time_editor, true);
    lv_obj_set_state(ui_settings_row_time, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_settings_row_language, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_dialog_factory_reset, true);
    lv_obj_set_state(ui_settings_row_factory_reset, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_dialog_info, true);
    lv_obj_set_state(ui_settings_row_system_info, LV_STATE_USER_1, false);
    lv_obj_set_hidden(ui_dialog_format_sd, true);
    lv_obj_set_state(ui_settings_row_format_sd, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_date_editor_year, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_date_editor_month, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_date_editor_day, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_time_editor_hour, LV_STATE_USER_1, false);
    lv_obj_set_state(ui_time_editor_minute, LV_STATE_USER_1, false);
    ui_focus_group_clear();
    UiIpcSendExitMenuRequest(global_parameters.send_msg_queue_id);
    menu_layout_apply();
}

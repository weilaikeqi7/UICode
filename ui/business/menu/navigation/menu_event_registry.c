//
// Created by jinxing on 2026/1/8.
//

#include "reticle_feature.h"
#include "menu_event_registry.h"
#include "menu_event_internal.h"

void add_event_of_menu(void)
{
    /* 子菜单行（menu1row* / rowitem2* / rowswitch1 / rowitem1-5 / settingrow* /
     * reticlerow* / distancerow* / calibrationrow*）的事件已在 menu_sub_build()
     * 内随创建一并绑定（见 ui/business/menu/menu_subpages.c），此处不再重复注册。 */
    lv_obj_add_event_cb(ui_comp_get_child(ui_number_digit1, UI_COMP_NUM_PANELNUM), ui_event_number_input_digit1, LV_EVENT_ALL, ui_number_digit1);
    lv_obj_add_event_cb(ui_comp_get_child(ui_number_digit2, UI_COMP_NUM_PANELNUM), ui_event_number_input_digit2, LV_EVENT_ALL, ui_number_digit2);
    lv_obj_add_event_cb(ui_comp_get_child(ui_number_digit3, UI_COMP_NUM_PANELNUM), ui_event_number_input_digit3, LV_EVENT_ALL, ui_number_digit3);
    lv_obj_add_event_cb(ui_comp_get_child(ui_number_digit4, UI_COMP_NUM_PANELNUM), ui_event_number_input_digit4, LV_EVENT_ALL, ui_number_digit4);
    lv_obj_add_event_cb(ui_comp_get_child(ui_number_digit5, UI_COMP_NUM_PANELNUM), ui_event_number_input_digit5, LV_EVENT_ALL, ui_number_digit5);
    lv_obj_add_event_cb(ui_comp_get_child(ui_number_digit6, UI_COMP_NUM_PANELNUM), ui_event_number_input_digit6, LV_EVENT_ALL, ui_number_digit6);
    lv_obj_add_event_cb(ui_number_input_ok, ui_event_number_input_ok, LV_EVENT_ALL, ui_number_input_ok);
    lv_obj_add_event_cb(ui_number_input_cancel, ui_event_number_input_cancel, LV_EVENT_ALL, ui_number_input_cancel);
    lv_obj_add_event_cb(ui_date_editor_year, ui_event_date_year, LV_EVENT_ALL, ui_date_editor_year);
    lv_obj_add_event_cb(ui_date_editor_month, ui_event_date_month, LV_EVENT_ALL, ui_date_editor_month);
    lv_obj_add_event_cb(ui_date_editor_day, ui_event_date_day, LV_EVENT_ALL, ui_date_editor_day);
    lv_obj_add_event_cb(ui_date_editor_confirm, ui_event_date_confirm, LV_EVENT_ALL, ui_date_editor_confirm);
    lv_obj_add_event_cb(ui_time_editor_hour, ui_event_time_hour, LV_EVENT_ALL, ui_time_editor_hour);
    lv_obj_add_event_cb(ui_time_editor_minute, ui_event_time_minute, LV_EVENT_ALL, ui_time_editor_minute);
    lv_obj_add_event_cb(ui_time_editor_confirm, ui_event_time_confirm, LV_EVENT_ALL, ui_time_editor_confirm);
    lv_obj_add_event_cb(ui_dialog_factory_reset_ok, ui_event_dialog_factory_reset_ok, LV_EVENT_ALL, ui_dialog_factory_reset_ok);
    lv_obj_add_event_cb(ui_dialog_factory_reset_cancel, ui_event_dialog_factory_reset_cancel, LV_EVENT_ALL, ui_dialog_factory_reset_cancel);
    lv_obj_add_event_cb(ui_comp_get_child(ui_dialog_format_sd, UI_COMP_DIALOGEG_DIALOGOK),
                        ui_event_dialog_format_sd_ok,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_dialog_format_sd, UI_COMP_DIALOGEG_DIALOGOK));
    lv_obj_add_event_cb(ui_comp_get_child(ui_dialog_format_sd, UI_COMP_DIALOGEG_DIALOGCANCEL),
                        ui_event_dialog_format_sd_cancel,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_dialog_format_sd, UI_COMP_DIALOGEG_DIALOGCANCEL));
    lv_obj_add_event_cb(ui_dialog_info_ok, ui_event_dialog_info_ok, LV_EVENT_ALL, ui_dialog_info_ok);
    reticle_feature_init();
    reticle_feature_bind_events();
    play_event_init();
    lv_obj_add_event_cb(
        ui_comp_get_child(ui_dialog_power_off, UI_COMP_DIALOGEG_DIALOGOK),
        ui_event_dialog_power_off_ok,
        LV_EVENT_ALL,
        NULL);
    lv_obj_add_event_cb(
        ui_comp_get_child(ui_dialog_power_off, UI_COMP_DIALOGEG_DIALOGCANCEL),
        ui_event_dialog_power_off_cancel,
        LV_EVENT_ALL,
        NULL);
    lv_obj_add_event_cb(ui_bad_pixel_repair_row, ui_event_bad_pixel_open, LV_EVENT_ALL, ui_bad_pixel_repair_row);
    lv_obj_add_event_cb(ui_bad_pixel_menu_return, ui_event_bad_pixel_menu_return, LV_EVENT_ALL, ui_bad_pixel_menu_return);
    lv_obj_add_event_cb(ui_bad_pixel_threshold_row, ui_event_bad_pixel_threshold, LV_EVENT_ALL, ui_bad_pixel_threshold_row);
    lv_obj_add_event_cb(ui_bad_pixel_clear_row, ui_event_bad_pixel_clear, LV_EVENT_ALL, ui_bad_pixel_clear_row);
    lv_obj_add_event_cb(ui_bad_pixel_restore_row, ui_event_bad_pixel_restore, LV_EVENT_ALL, ui_bad_pixel_restore_row);
    lv_obj_add_event_cb(ui_bad_pixel_save_row, ui_event_bad_pixel_save, LV_EVENT_ALL, ui_bad_pixel_save_row);
    lv_obj_add_event_cb(ui_bad_pixel_return_row, ui_event_bad_pixel_return, LV_EVENT_ALL, ui_bad_pixel_return_row);
    lv_obj_add_event_cb(ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGOK),
                        ui_event_compass_start,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGOK));
    lv_obj_add_event_cb(ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGCANCEL),
                        ui_event_compass_cancel,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGCANCEL));
    lv_obj_add_event_cb(ui_comp_get_child(ui_dialog_pixel_clear, UI_COMP_DIALOGEG_DIALOGOK),
                        ui_event_dialog_pixel_clear_ok,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_dialog_pixel_clear, UI_COMP_DIALOGEG_DIALOGOK));
    lv_obj_add_event_cb(ui_comp_get_child(ui_dialog_pixel_clear, UI_COMP_DIALOGEG_DIALOGCANCEL),
                        ui_event_dialog_pixel_clear_cancel,
                        LV_EVENT_ALL,
                        ui_comp_get_child(ui_dialog_pixel_clear, UI_COMP_DIALOGEG_DIALOGCANCEL));
    lv_obj_add_event_cb(ui_self_check_confirm_label, ui_event_self_check_confirm, LV_EVENT_ALL, ui_self_check_confirm_label);
}

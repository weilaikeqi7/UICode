#ifndef ZKSL_75_6LC_MAINPAGE_EVENT_INTERNAL_H
#define ZKSL_75_6LC_MAINPAGE_EVENT_INTERNAL_H

#include "event_registry.h"
#include "ui/ipc/requests/request_sender.h"
#include "ui/core/ui_focus_manager.h"
#include "visibility.h"

void ui_apply_user_common_config(void);

void ui_apply_user_media_config(void);

void usercfg_set_show_datetime(ROE_U8 show);

void usercfg_set_shutdown_timeout_sec(ROE_U16 sec);

void usermedia_set_burst_count(ROE_U8 count);

void usermedia_set_max_record_duration_sec(ROE_U16 sec);

void usermedia_set_recoil_pre_record_duration_sec(ROE_U16 sec);

void switch_distance_label_unit(lv_obj_t * label, target_unit_t target_unit);

void restore_declination(void);

void ui_event_top_row_lrf(lv_event_t * e);

void ui_event_top_row_reticle(lv_event_t * e);

void ui_event_top_row_ballistic(lv_event_t * e);

void ui_event_top_row_standby(lv_event_t * e);

void ui_event_top_row_compass_calib(lv_event_t * e);

void ui_event_top_row_bad_pixel(lv_event_t * e);

void ui_event_top_row_status_bar(lv_event_t * e);

void ui_event_top_row_playback(lv_event_t * e);

void ui_event_top_row_settings(lv_event_t * e);

void ui_event_lrf_unit(lv_event_t * e);

void ui_event_top_row_microphone(lv_event_t * e);

void ui_event_top_row_rav(lv_event_t * e);

void ui_event_standby_switch(lv_event_t * e);

void ui_event_standby_time(lv_event_t * e);

void ui_event_top_row_image_mode(lv_event_t * e);

void ui_event_top_row_brightness(lv_event_t * e);

void ui_event_top_row_contrast(lv_event_t * e);

void ui_event_top_row_sharpness(lv_event_t * e);

void ui_event_top_row_extend(lv_event_t * e);

void ui_event_top_row_pip(lv_event_t * e);

void ui_event_lrf_switch(lv_event_t * e);

void ui_event_lrf_single_measure(lv_event_t * e);

void ui_event_lrf_continuous_measure(lv_event_t * e);

void ui_event_lrf_return(lv_event_t * e);

void ui_event_image_mode_white_hot(lv_event_t * e);

void ui_event_image_mode_black_hot(lv_event_t * e);

void ui_event_image_mode_iron_red(lv_event_t * e);

void ui_event_image_mode_desert_yellow(lv_event_t * e);

void ui_event_image_mode_green_hot(lv_event_t * e);

void ui_event_image_mode_red_hot(lv_event_t * e);

void ui_event_image_mode_highlight(lv_event_t * e);

void ui_event_image_mode_outline(lv_event_t * e);

void ui_event_image_mode_return(lv_event_t * e);

void ui_event_top_row_wifi(lv_event_t * e);

void ui_event_top_row_bluetooth(lv_event_t * e);

void ui_event_top_row_tilt(lv_event_t * e);

void ui_event_top_row_compass(lv_event_t * e);

void ui_event_standby_return(lv_event_t * e);

void ui_event_compass_calib_start(lv_event_t * e);

void ui_event_compass_calib_declination(lv_event_t * e);

void ui_event_compass_calib_return(lv_event_t * e);

void ui_event_number_input_digit1(lv_event_t * e);

void ui_event_number_input_digit2(lv_event_t * e);

void ui_event_number_input_digit3(lv_event_t * e);

void ui_event_number_input_digit4(lv_event_t * e);

void ui_event_number_input_digit5(lv_event_t * e);

void ui_event_number_input_digit6(lv_event_t * e);

void ui_event_number_input_ok(lv_event_t * e);

void ui_event_number_input_cancel(lv_event_t * e);

void ui_event_settings_date(lv_event_t * e);

void ui_event_settings_time(lv_event_t * e);

void ui_event_settings_language(lv_event_t * e);

void ui_event_settings_factory_reset(lv_event_t * e);

void ui_event_settings_system_info(lv_event_t * e);

void ui_event_settings_format_sd(lv_event_t * e);

int is_leap_year(int year);

int days_in_month(int year, int month);

void ui_event_date_year(lv_event_t * e);

void ui_event_date_month(lv_event_t * e);

void ui_event_date_day(lv_event_t * e);

void ui_event_date_confirm(lv_event_t * e);

void ui_event_time_hour(lv_event_t * e);

void ui_event_time_minute(lv_event_t * e);

void ui_event_time_confirm(lv_event_t * e);

void ui_event_dialog_factory_reset_ok(lv_event_t * e);

void ui_event_dialog_factory_reset_cancel(lv_event_t * e);

void ui_event_dialog_info_ok(lv_event_t * e);

void ui_event_dialog_format_sd_ok(lv_event_t * e);

void ui_event_dialog_format_sd_cancel(lv_event_t * e);

void ui_event_dialog_power_off_ok(lv_event_t * e);

void ui_event_dialog_power_off_cancel(lv_event_t * e);

void ui_event_self_check_confirm(lv_event_t * e);

void ui_event_bad_pixel_open(lv_event_t * e);

void ui_event_bad_pixel_menu_return(lv_event_t * e);

void ui_event_bad_pixel_threshold(lv_event_t * e);

void ui_event_bad_pixel_clear(lv_event_t * e);

void ui_event_bad_pixel_restore(lv_event_t * e);

void ui_event_bad_pixel_save(lv_event_t * e);

void ui_event_bad_pixel_return(lv_event_t * e);

void ui_event_hot_pixel_open(lv_event_t * e);

void ui_event_hot_pixel_clear(lv_event_t * e);

void ui_event_hot_pixel_restore(lv_event_t * e);

void ui_event_hot_pixel_save(lv_event_t * e);

void ui_event_hot_pixel_return(lv_event_t * e);

void bad_pixel_unify_row_width(void);

void ui_event_compass_start(lv_event_t * e);

void ui_event_compass_cancel(lv_event_t * e);

#endif

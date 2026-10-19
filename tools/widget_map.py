# -*- coding: utf-8 -*-
"""控件全局名 / 事件函数名重命名映射（一次性迁移脚本）"""
import io
import json
import os
import re
import sys

# ---------------------------------------------------------------- widget names
W = {
    # ---------- 屏幕 / 顶层容器 ----------
    'ui_MainPage': 'ui_main_page',
    'ui_ScrFileMgr': 'ui_file_mgr_page',
    'ui_PlayBar': 'ui_play_bar_page',
    'ui_self': 'ui_self_check_page',
    'ui_Temp': 'ui_temp_page',
    'ui____initial_actions0': 'ui_initial_actions',

    # ---------- 状态栏 ----------
    'ui_contstatusbar': 'ui_status_bar',
    'ui_contstatusitems': 'ui_status_items',
    'ui_contitemsd': 'ui_status_sd_item',
    'ui_imgsd': 'ui_status_sd_icon',
    'ui_labelsd': 'ui_status_sd_label',
    'ui_contitempolarity': 'ui_status_polarity_item',
    'ui_imgpolarity': 'ui_status_polarity_icon',
    'ui_contitemgun': 'ui_status_gun_item',
    'ui_imggun': 'ui_status_gun_label',
    'ui_labeldistance': 'ui_status_distance_label',
    'ui_contitemzoom': 'ui_status_zoom_item',
    'ui_imgzoom': 'ui_status_zoom_icon',
    'ui_panelzoom': 'ui_status_zoom_panel',
    'ui_labelzoom': 'ui_status_zoom_label',
    'ui_contitemwifi': 'ui_status_wifi_item',
    'ui_imgwifi': 'ui_status_wifi_icon',
    'ui_contstatusbattery': 'ui_status_battery',
    'ui_contitemdate': 'ui_status_date_item',
    'ui_labeldate': 'ui_status_date_label',
    'ui_contitemtime': 'ui_status_time_item',
    'ui_labeltime': 'ui_status_time_label',
    'ui_imgbattery': 'ui_status_battery_icon',

    # ---------- 姿态 ----------
    'ui_contyaw': 'ui_attitude_yaw',
    'ui_arrowyawimage': 'ui_attitude_yaw_arrow',
    'ui_yawscale': 'ui_attitude_yaw_scale',
    'ui_controll': 'ui_attitude_roll',
    'ui_rollscale': 'ui_attitude_roll_scale',
    'ui_controlllabel': 'ui_attitude_roll_label_box',
    'ui_rolllabel': 'ui_attitude_roll_label',
    'ui_arrowrollimage': 'ui_attitude_roll_arrow',
    'ui_contpitch': 'ui_attitude_pitch',
    'ui_pitchscale': 'ui_attitude_pitch_scale',
    'ui_contpitchlabel': 'ui_attitude_pitch_label_box',
    'ui_pitchlabel': 'ui_attitude_pitch_label',
    'ui_arrowpitchimage': 'ui_attitude_pitch_arrow',

    # ---------- 测距 / 录像 ----------
    'ui_contdistance': 'ui_range_readout',
    'ui_distancelabel': 'ui_range_readout_label',
    'ui_contrecord': 'ui_record_indicator',
    'ui_recordimage': 'ui_record_icon',
    'ui_recordtime': 'ui_record_time_box',
    'ui_recordtimelabel': 'ui_record_time_label',

    # ---------- 顶层菜单（三页窗口） ----------
    'ui_contmenu': 'ui_menu_page1',
    'ui_lbltitle': 'ui_menu_page1_title',
    'ui_contpages': 'ui_menu_page1_rows',
    'ui_contpage1': 'ui_menu_page1_window1',
    'ui_contpage2': 'ui_menu_page1_window2',
    'ui_contpage3': 'ui_menu_page1_window3',
    'ui_contmenu2': 'ui_menu_page2',
    'ui_lbltitle2': 'ui_menu_page2_title',
    'ui_contpages2': 'ui_menu_page2_rows',
    'ui_contmenusetting': 'ui_menu_settings',
    'ui_lbltitle3': 'ui_menu_settings_title',
    'ui_contpagesetting': 'ui_menu_settings_rows',
    'ui_contmenureticle': 'ui_menu_reticle',
    'ui_lbltitle4': 'ui_menu_reticle_title',
    'ui_contpagereticle': 'ui_menu_reticle_rows',
    'ui_contmenudistance': 'ui_menu_distance',
    'ui_lbltitle5': 'ui_menu_distance_title',
    'ui_contpagedistance': 'ui_menu_distance_rows',
    'ui_contmenucalibration': 'ui_menu_calibration',
    'ui_lbltitle6': 'ui_menu_calibration_title',
    'ui_contpagecalibration': 'ui_menu_calibration_rows',

    # ---------- 子菜单容器 ----------
    'ui_contpage': 'ui_submenu_lrf',
    'ui_contitem2': 'ui_submenu_image_mode',
    'ui_page3item1': 'ui_submenu_standby',
    'ui_page3item2': 'ui_submenu_compass_calib',

    # ---------- 数字输入 ----------
    'ui_numInput': 'ui_number_input',
    'ui_dialog': 'ui_number_input_panel',
    'ui_num1': 'ui_number_digit1',
    'ui_num2': 'ui_number_digit2',
    'ui_num3': 'ui_number_digit3',
    'ui_num4': 'ui_number_digit4',
    'ui_point': 'ui_number_decimal_point',
    'ui_num5': 'ui_number_digit5',
    'ui_num6': 'ui_number_digit6',
    'ui_options': 'ui_number_input_actions',
    'ui_rowitemOK': 'ui_number_input_ok',
    'ui_rowitemCANCEL': 'ui_number_input_cancel',

    # ---------- 通用弹框 ----------
    'ui_DialogReset': 'ui_dialog_factory_reset',
    'ui_dialogresettext': 'ui_dialog_factory_reset_panel',
    'ui_resetLabel': 'ui_dialog_factory_reset_label',
    'ui_optionsreset': 'ui_dialog_factory_reset_actions',
    'ui_resetOK': 'ui_dialog_factory_reset_ok',
    'ui_resetCANCEL': 'ui_dialog_factory_reset_cancel',
    'ui_DialogInfo': 'ui_dialog_info',
    'ui_dialoginfotext': 'ui_dialog_info_panel',
    'ui_infoLabel': 'ui_dialog_info_label',
    'ui_optionsinfo': 'ui_dialog_info_actions',
    'ui_infoOK': 'ui_dialog_info_ok',
    'ui_DialogCompass': 'ui_dialog_compass_calib',
    'ui_DialogPixelClear': 'ui_dialog_pixel_clear',
    'ui_DialogFormattingSd': 'ui_dialog_format_sd',
    'ui_poweroff': 'ui_dialog_power_off',
    'ui_savereticle': 'ui_dialog_save_reticle',
    'ui_savechanges': 'ui_dialog_save_changes',

    # ---------- 日期 / 时间 ----------
    'ui_contdate': 'ui_date_editor',
    'ui_rowitemyear': 'ui_date_editor_year',
    'ui_rowitemmonth': 'ui_date_editor_month',
    'ui_rowitemday': 'ui_date_editor_day',
    'ui_rowitemdateback': 'ui_date_editor_confirm',
    'ui_conttime': 'ui_time_editor',
    'ui_rowitemhour': 'ui_time_editor_hour',
    'ui_rowitemmin': 'ui_time_editor_minute',
    'ui_rowitemtimeback': 'ui_time_editor_confirm',

    # ---------- 分划板 ----------
    'ui_editdistance': 'ui_reticle_distance_editor',
    'ui_reticlerow1': 'ui_reticle_row_visible',
    'ui_reticlerow2': 'ui_reticle_row_rotate',
    'ui_reticlerow3': 'ui_reticle_row_profile',
    'ui_reticlerow4': 'ui_reticle_row_style',
    'ui_reticlerow5': 'ui_reticle_row_color',
    'ui_reticlerow6': 'ui_reticle_row_reset',
    'ui_reticlerow7': 'ui_reticle_row_add_distance',
    'ui_reticlerow8': 'ui_reticle_row_save',
    'ui_distancerow1': 'ui_distance_row_calibration',
    'ui_distancerow2': 'ui_distance_row_set_primary',
    'ui_distancerow3': 'ui_distance_row_modify',
    'ui_distancerow4': 'ui_distance_row_delete',
    'ui_calibrationrow1': 'ui_calibration_row_zero_x',
    'ui_calibrationrow2': 'ui_calibration_row_zero_y',
    'ui_calibrationrow3': 'ui_calibration_row_zero_clear',
    'ui_calibrationrow4': 'ui_calibration_row_digital_zoom',
    'ui_calibrationrow5': 'ui_calibration_row_freeze',

    # ---------- 分划线渲染 ----------
    'ui_dividing_contimage': 'ui_reticle_overlay_boxes',
    'ui_dividing_image': 'ui_reticle_overlay_images',

    # ---------- 坏点修复 ----------
    'ui_dead_pixels_cont': 'ui_bad_pixel_menu',
    'ui_bad_pixel': 'ui_bad_pixel_repair_row',
    'ui_pixel_return': 'ui_bad_pixel_menu_return',
    'ui_bad_pixel_return': 'ui_bad_pixel_repair_return',
    'ui_bad_pixel_cont': 'ui_bad_pixel_panel',
    'ui_bad_pixel_item1': 'ui_bad_pixel_count_row',
    'ui_bad_pixel_item2': 'ui_bad_pixel_threshold_row',
    'ui_bad_pixel_item3': 'ui_bad_pixel_clear_row',
    'ui_bad_pixel_item4': 'ui_bad_pixel_restore_row',
    'ui_bad_pixel_item5': 'ui_bad_pixel_save_row',
    'ui_bad_pixel_item6': 'ui_bad_pixel_return_row',

    # ---------- LRF 子菜单 ----------
    'ui_menu1row1': 'ui_lrf_row_switch',
    'ui_menu1row2': 'ui_lrf_row_single_measure',
    'ui_menu1row3': 'ui_lrf_row_continuous_measure',
    'ui_menu1row4': 'ui_lrf_row_unit',
    'ui_menu1row5': 'ui_lrf_row_return',

    # ---------- 图像模式子菜单 ----------
    'ui_rowitem21': 'ui_image_mode_row_white_hot',
    'ui_rowitem22': 'ui_image_mode_row_black_hot',
    'ui_rowitem23': 'ui_image_mode_row_iron_red',
    'ui_rowitem24': 'ui_image_mode_row_desert_yellow',
    'ui_rowitem25': 'ui_image_mode_row_green_hot',
    'ui_rowitem26': 'ui_image_mode_row_red_hot',
    'ui_rowitem27': 'ui_image_mode_row_highlight',
    'ui_rowitem28': 'ui_image_mode_row_outline',
    'ui_rowitem29': 'ui_image_mode_row_return',

    # ---------- 待机 / 罗盘子菜单 ----------
    'ui_rowswitch1': 'ui_standby_row_switch',
    'ui_rowitem1': 'ui_standby_row_time',
    'ui_rowitem2': 'ui_standby_row_return',
    'ui_rowitem3': 'ui_compass_calib_row_calibration',
    'ui_rowitem4': 'ui_compass_calib_row_declination',
    'ui_rowitem5': 'ui_compass_calib_row_return',

    # ---------- 设置页 ----------
    'ui_settingrow1': 'ui_settings_row_date',
    'ui_settingrow2': 'ui_settings_row_time',
    'ui_settingrow3': 'ui_settings_row_language',
    'ui_settingrow4': 'ui_settings_row_factory_reset',
    'ui_settingrow5': 'ui_settings_row_system_info',
    'ui_settingrow6': 'ui_settings_row_format_sd',

    # ---------- 播放页 ----------
    'ui_UPLIST': 'ui_playback_filter_bar',
    'ui_BTN': 'ui_playback_filter_clear',
    'ui_LISTLABEL1': 'ui_playback_filter_spacer1',
    'ui_year': 'ui_playback_filter_year',
    'ui_LISTABEL': 'ui_playback_filter_sep1',
    'ui_month': 'ui_playback_filter_month',
    'ui_LISTLABEL2': 'ui_playback_filter_sep2',
    'ui_day': 'ui_playback_filter_day',
    'ui_LISTLABEL3': 'ui_playback_filter_spacer2',
    'ui_hour': 'ui_playback_filter_hour',
    'ui_LISTLABEL4': 'ui_playback_filter_sep3',
    'ui_min': 'ui_playback_filter_minute',
    'ui_LISTLABEL5': 'ui_playback_filter_spacer3',
    'ui_BTN1': 'ui_playback_btn_search',
    'ui_BTN2': 'ui_playback_btn_play_mode',
    'ui_BTN3': 'ui_playback_btn_delete_mode',
    'ui_List_Container': 'ui_playback_list_container',
    'ui_List_Header': 'ui_playback_list_header',
    'ui_List_Header_Item1': 'ui_playback_header_name',
    'ui_List_Header_Item2': 'ui_playback_header_size',
    'ui_List_Header_Item3': 'ui_playback_header_duration',
    'ui_List_Header_Item4': 'ui_playback_header_time',
    'ui_DOWNLIST': 'ui_playback_page_bar',
    'ui_BTN4': 'ui_playback_btn_back',
    'ui_BTN5': 'ui_playback_btn_prev_page',
    'ui_BTN6': 'ui_playback_btn_next_page',
    'ui_BTN7': 'ui_playback_page_indicator',
    'ui_pplaybar': 'ui_play_bar_panel',
    'ui_iconprev': 'ui_play_bar_prev',
    'ui_iconstop': 'ui_play_bar_stop',
    'ui_iconnext': 'ui_play_bar_next',
    'ui_PlayList': 'ui_playback_focus_list',

    # ---------- 自检页 ----------
    'ui_self_count': 'ui_self_check_panel',
    'ui_label_title': 'ui_self_check_title',
    'ui_self_item_cont': 'ui_self_check_items',
    'ui_self_item': 'ui_self_check_item_rows',
    'ui_self_item_label': 'ui_self_check_item_labels',
    'ui_self_button_label': 'ui_self_check_confirm_label',

    # ---------- 临时预览 ----------
    'ui_tempcontdistance': 'ui_temp_distance_box',
    'ui_tempdistancelabel': 'ui_temp_distance_label',

    # ---------- 截图提示 ----------
    'ui_snap': 'ui_snapshot_image',
}

# ---------------------------------------------------------------- event names
E = {
    'ui_event_rowlrf': 'ui_event_top_row_lrf',
    'ui_event_rowimagemode': 'ui_event_top_row_image_mode',
    'ui_event_rowbrightness': 'ui_event_top_row_brightness',
    'ui_event_rowcontrast': 'ui_event_top_row_contrast',
    'ui_event_rowsharpness': 'ui_event_top_row_sharpness',
    'ui_event_rowexpansion': 'ui_event_top_row_extend',
    'ui_event_rowpip': 'ui_event_top_row_pip',
    'ui_event_rowwifi': 'ui_event_top_row_wifi',
    'ui_event_rowtilt': 'ui_event_top_row_tilt',
    'ui_event_rowcompass': 'ui_event_top_row_compass',
    'ui_event_rowreticle': 'ui_event_top_row_reticle',
    'ui_event_rowballistic': 'ui_event_top_row_ballistic',
    'ui_event_rowmic': 'ui_event_top_row_microphone',
    'ui_event_rowrav': 'ui_event_top_row_rav',
    'ui_event_rowstandby': 'ui_event_top_row_standby',
    'ui_event_rowcompasscalibration': 'ui_event_top_row_compass_calib',
    'ui_event_rowdeadpixel': 'ui_event_top_row_bad_pixel',
    'ui_event_rowstatusbar': 'ui_event_top_row_status_bar',
    'ui_event_rowdeletefile': 'ui_event_top_row_playback',
    'ui_event_rowsetting': 'ui_event_top_row_settings',

    'ui_event_menu1row1': 'ui_event_lrf_switch',
    'ui_event_menu1row2': 'ui_event_lrf_single_measure',
    'ui_event_menu1row3': 'ui_event_lrf_continuous_measure',
    'ui_event_menu1row4': 'ui_event_lrf_unit',
    'ui_event_menu1row5': 'ui_event_lrf_return',

    'ui_event_rowitem21': 'ui_event_image_mode_white_hot',
    'ui_event_rowitem22': 'ui_event_image_mode_black_hot',
    'ui_event_rowitem23': 'ui_event_image_mode_iron_red',
    'ui_event_rowitem24': 'ui_event_image_mode_desert_yellow',
    'ui_event_rowitem25': 'ui_event_image_mode_green_hot',
    'ui_event_rowitem26': 'ui_event_image_mode_red_hot',
    'ui_event_rowitem27': 'ui_event_image_mode_highlight',
    'ui_event_rowitem28': 'ui_event_image_mode_outline',
    'ui_event_rowitem29': 'ui_event_image_mode_return',

    'ui_event_rowswitch1': 'ui_event_standby_switch',
    'ui_event_rowitem1': 'ui_event_standby_time',
    'ui_event_rowitem2': 'ui_event_standby_return',
    'ui_event_rowitem3': 'ui_event_compass_calib_start',
    'ui_event_rowitem4': 'ui_event_compass_calib_declination',
    'ui_event_rowitem5': 'ui_event_compass_calib_return',

    'ui_event_settingrow1': 'ui_event_settings_date',
    'ui_event_settingrow2': 'ui_event_settings_time',
    'ui_event_settingrow3': 'ui_event_settings_language',
    'ui_event_settingrow4': 'ui_event_settings_factory_reset',
    'ui_event_settingrow5': 'ui_event_settings_system_info',
    'ui_event_settingrow6': 'ui_event_settings_format_sd',

    'ui_event_rowitemyear': 'ui_event_date_year',
    'ui_event_rowitemmonth': 'ui_event_date_month',
    'ui_event_rowitemday': 'ui_event_date_day',
    'ui_event_rowitemback': 'ui_event_date_confirm',
    'ui_event_rowitemhour': 'ui_event_time_hour',
    'ui_event_rowitemmin': 'ui_event_time_minute',
    'ui_event_rowitemtimeback': 'ui_event_time_confirm',

    'ui_event_bad_pixel': 'ui_event_bad_pixel_open',
    'ui_event_pixel_return': 'ui_event_bad_pixel_menu_return',
    'ui_event_pixel_item2': 'ui_event_bad_pixel_threshold',
    'ui_event_pixel_item3': 'ui_event_bad_pixel_clear',
    'ui_event_pixel_item4': 'ui_event_bad_pixel_restore',
    'ui_event_pixel_item5': 'ui_event_bad_pixel_save',
    'ui_event_pixel_item6': 'ui_event_bad_pixel_return',

    'ui_event_DialogPixelClearOk': 'ui_event_dialog_pixel_clear_ok',
    'ui_event_DialogPixelClearCancel': 'ui_event_dialog_pixel_clear_cancel',
    'ui_event_DialogFormattingSdOk': 'ui_event_dialog_format_sd_ok',
    'ui_event_DialogFormattingSdCancel': 'ui_event_dialog_format_sd_cancel',
    'ui_event_powerOffOK': 'ui_event_dialog_power_off_ok',
    'ui_event_powerOffCancel': 'ui_event_dialog_power_off_cancel',
    'ui_event_resetOK': 'ui_event_dialog_factory_reset_ok',
    'ui_event_resetCANCEL': 'ui_event_dialog_factory_reset_cancel',
    'ui_event_infoOK': 'ui_event_dialog_info_ok',
    'ui_event_self_button': 'ui_event_self_check_confirm',
    'ui_event_CompassStart': 'ui_event_compass_start',
    'ui_event_CompassCancel': 'ui_event_compass_cancel',

    'ui_event_num1': 'ui_event_number_input_digit1',
    'ui_event_num2': 'ui_event_number_input_digit2',
    'ui_event_num3': 'ui_event_number_input_digit3',
    'ui_event_num4': 'ui_event_number_input_digit4',
    'ui_event_num5': 'ui_event_number_input_digit5',
    'ui_event_num6': 'ui_event_number_input_digit6',
    'ui_event_rowitemOK': 'ui_event_number_input_ok',
    'ui_event_rowitemCANCEL': 'ui_event_number_input_cancel',

    'ui_event_PlayList_1': 'ui_event_playback_filter_clear',
    'ui_event_PlayList_1_5': 'ui_event_playback_filter_field',
    'ui_event_PlayList_6': 'ui_event_playback_search',
    'ui_event_PlayList_7': 'ui_event_playback_mode_play',
    'ui_event_PlayList_8': 'ui_event_playback_mode_delete',
    'ui_event_PlayList_back': 'ui_event_playback_back',
    'ui_event_PlayList_prev': 'ui_event_playback_prev_page',
    'ui_event_PlayList_next': 'ui_event_playback_next_page',
    'ui_event_play_or_del': 'ui_event_playback_item_activate',
    'ui_event_video_play': 'ui_event_playbar_key',
}


def apply(path, mapping):
    src = io.open(path, encoding='utf-8').read()
    orig = src
    # 长名优先，避免 ui_BTN 抢在 ui_BTN1 前面
    for old in sorted(mapping, key=len, reverse=True):
        src = re.sub(r'\b' + re.escape(old) + r'\b', mapping[old], src)
    if src != orig:
        io.open(path, 'w', encoding='utf-8', newline='').write(src)
        return True
    return False


def main():
    mapping = dict(W)
    mapping.update(E)
    changed = 0
    for root, _, fs in os.walk('ui'):
        rp = root.replace('\\', '/')
        for f in fs:
            if f.endswith(('.c', '.h')):
                if apply(rp + '/' + f, mapping):
                    changed += 1
    print('rewrote', changed, 'file(s)')


if __name__ == '__main__':
    main()

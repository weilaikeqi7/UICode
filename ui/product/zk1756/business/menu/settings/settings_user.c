//
// Created by jinxing on 2026/1/8.
//

#include "reticle_feature.h"
#include "event_registry.h"
#include "event_internal.h"
#include <stdlib.h>
#include <string.h>
#include "notification_handler.h"
#include "request_sender.h"
#include "reticle_model.h"
#include "ui/core/language_manager.h"

void ui_rowswitch_set_checked(lv_obj_t * row, ROE_U8 checked)
{
    if(row == NULL) return;

    lv_obj_t * switch_obj = ui_comp_get_child(row, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    if(switch_obj == NULL) return;

    if(checked) {
        lv_obj_add_state(switch_obj, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(switch_obj, LV_STATE_CHECKED);
    }

    lv_obj_send_event(switch_obj, LV_EVENT_VALUE_CHANGED, NULL);
}

int standby_timeout_sec_to_ui_min(ROE_U16 sec)
{
    if(sec == 0) {
        return (UI_STATE_STANDBY_MINUTES > 0) ? UI_STATE_STANDBY_MINUTES : 5;
    }

    {
        int min = (sec + 59) / 60;
        if(min < 1) min = 1;
        if(min > 60) min = 60;
        return min;
    }
}

ROE_U16 ui_min_to_standby_timeout_sec(int min)
{
    if(min <= 0) min = 1;
    return (ROE_U16)(min * 60);
}

void send_user_common_config_partial(ROE_S8 showDateTime,
                                     ROE_S16 standbyTimeout,
                                     ROE_S16 shutdownTimeout,
                                     ROE_S8 distanceUnit,
                                     ROE_U8 saveFlag)
{
    UiRequestSetUserCommonConfig req;

    req.saveFlag = saveFlag;
    req.showDateTime = showDateTime;
    req.standbyTimeout = standbyTimeout;
    req.shutdownTimeout = shutdownTimeout;
    req.distanceUnit = distanceUnit;
    req.batteryLevel = -1;

    UiIpcSendSetUserCommonConfigRequest(global_parameters.send_msg_queue_id, &req);
}

void send_user_media_config_partial(ROE_S8 burstCount,
                                    ROE_S16 maxRecordDuration,
                                    ROE_S8 recoilPreRecordSwitch,
                                    ROE_S16 recoilPreRecordDuration,
                                    ROE_S8 micSwitch,
                                    ROE_U8 saveFlag)
{
    UiRequestSetUserMediaConfig req;

    req.saveFlag = saveFlag;
    req.burstCount = burstCount;
    req.maxRecordDuration = maxRecordDuration;
    req.recoilPreRecordSwitch = recoilPreRecordSwitch;
    req.recoilPreRecordDuration = recoilPreRecordDuration;
    req.micSwitch = micSwitch;

    UiIpcSendSetUserMediaConfigRequest(global_parameters.send_msg_queue_id, &req);
}

void ui_apply_user_common_config(void)
{
    UI_STATE_DISTANCE_UNIT.index = (UI_STATE_USER_COMMON.distanceUnit < UI_STATE_DISTANCE_UNIT.count) ? UI_STATE_USER_COMMON.distanceUnit : 0;

    UI_STATE_OSD.datetime = UI_STATE_USER_COMMON.showDateTime;

    if(UI_STATE_USER_COMMON.showDateTime) {
        if(ui_status_date_item) lv_obj_set_hidden(ui_status_date_item, false);
        if(ui_status_time_item) lv_obj_set_hidden(ui_status_time_item, false);
    } else {
        if(ui_status_date_item) lv_obj_set_hidden(ui_status_date_item, true);
        if(ui_status_time_item) lv_obj_set_hidden(ui_status_time_item, true);
    }

    if(ui_lrf_row_unit) {
        lv_label_set_text(ui_comp_get_child(ui_lrf_row_unit, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1),
                          UI_STATE_DISTANCE_UNIT.labels[UI_STATE_DISTANCE_UNIT.index]);
    }

    if(ui_range_readout_label) {
        switch_distance_label_unit(ui_range_readout_label, (target_unit_t)UI_STATE_DISTANCE_UNIT.index);
    }
    if(ui_temp_distance_label) {
        switch_distance_label_unit(ui_temp_distance_label, (target_unit_t)UI_STATE_DISTANCE_UNIT.index);
    }

    UI_STATE_STANDBY_SWITCH = (UI_STATE_USER_COMMON.standbyTimeout == 0) ? OFF : ON;
    UI_STATE_STANDBY_MINUTES = standby_timeout_sec_to_ui_min(UI_STATE_USER_COMMON.standbyTimeout);

    if(ui_standby_row_switch) {
        ui_rowswitch_set_checked(ui_standby_row_switch, UI_STATE_STANDBY_SWITCH);
    }

    if(ui_standby_row_time) {
        lv_label_set_text_fmt(ui_comp_get_child(ui_standby_row_time, UI_COMP_ROWITEM1_LABEL),
                              LanguageManager_TextOr("standbyMinutesFormat", "%d minutes"),
                              UI_STATE_STANDBY_MINUTES);
    }
}

void ui_apply_user_media_config(void)
{
    if(ui_rowmic) {
        ui_rowswitch_set_checked(ui_rowmic, UI_STATE_USER_MEDIA.micSwitch);
    }

    if(ui_rowrav) {
        ui_rowswitch_set_checked(ui_rowrav, UI_STATE_USER_MEDIA.recoilPreRecordSwitch);
    }
}

void usercfg_set_show_datetime(ROE_U8 show)
{
    UI_STATE_USER_COMMON.showDateTime = show ? 1 : 0;
    send_user_common_config_partial((ROE_S8)UI_STATE_USER_COMMON.showDateTime, -1, -1, -1, 1);
}

void usercfg_set_shutdown_timeout_sec(ROE_U16 sec)
{
    UI_STATE_USER_COMMON.shutdownTimeout = sec;
    send_user_common_config_partial(-1, -1, (ROE_S16)UI_STATE_USER_COMMON.shutdownTimeout, -1, 1);
}

void usermedia_set_burst_count(ROE_U8 count)
{
    UI_STATE_USER_MEDIA.burstCount = count;
    send_user_media_config_partial((ROE_S8)UI_STATE_USER_MEDIA.burstCount, -1, -1, -1, -1, 1);
}

void usermedia_set_max_record_duration_sec(ROE_U16 sec)
{
    UI_STATE_USER_MEDIA.maxRecordDuration = sec;
    send_user_media_config_partial(-1, (ROE_S16)UI_STATE_USER_MEDIA.maxRecordDuration, -1, -1, -1, 1);
}

void usermedia_set_recoil_pre_record_duration_sec(ROE_U16 sec)
{
    UI_STATE_USER_MEDIA.recoilPreRecordDuration = sec;
    send_user_media_config_partial(-1, -1, -1, (ROE_S16)UI_STATE_USER_MEDIA.recoilPreRecordDuration, -1, 1);
}

void switch_distance_label_unit(lv_obj_t * label, target_unit_t target_unit)
{
    if(label == NULL) return;

    // 1. 获取当前标签文本
    const char * current_text = lv_label_get_text(label);
    if(current_text == NULL || strlen(current_text) == 0) return;

    // 2. 判断是否为无数据状态 ("----Y" 或 "----M")
    if(strstr(current_text, "----") != NULL) {
        if(target_unit == TARGET_UNIT_METER) {
            lv_label_set_text(label, "----M");
        } else {
            lv_label_set_text(label, "----Y");
        }
        return; // 处理完毕，直接返回
    }

    // 3. 处理有数据的情况
    int len = strlen(current_text);
    char current_unit_char = current_text[len - 1]; // 获取最后一个字符 (M 或 Y)

    // 提取当前数值 (atof 会自动停止在非数字字符处，比如 'Y' 或 'M')
    double current_val = atof(current_text);
    double new_val = current_val;

    // 4. 执行转换逻辑
    if(current_unit_char == 'Y' && target_unit == TARGET_UNIT_METER) {
        // 码转米
        new_val = current_val * METERS_PER_YARD;
        lv_label_set_text_fmt(label, "%.1fM", new_val); // 保留1位小数
    } else if(current_unit_char == 'M' && target_unit == TARGET_UNIT_YARD) {
        // 米转码
        new_val = current_val * YARDS_PER_METER;
        lv_label_set_text_fmt(label, "%.1fY", new_val); // 保留1位小数
    }
    // 如果当前单位和目标单位相同，则不需要做任何处理
}

void restore_declination(void)
{
    float decl_value = UI_STATE_DECLINATION.value_deg;
    float abs_value = (decl_value < 0) ? -decl_value : decl_value;
    UI_STATE_DECLINATION.sign = (decl_value < 0) ? '-' : '+';
    UI_STATE_DECLINATION.deg_hundreds = (int)(abs_value / 100) % 10;
    UI_STATE_DECLINATION.deg_tens = (int)(abs_value / 10) % 10;
    UI_STATE_DECLINATION.deg_ones = (int)abs_value % 10;
    UI_STATE_DECLINATION.frac_tenths = (int)(abs_value * 10) % 10;
    UI_STATE_DECLINATION.frac_hundredths = (int)(abs_value * 100) % 10;
}

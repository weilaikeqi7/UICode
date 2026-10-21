//
// Created by jinxing on 2026/3/2.
//

#include "ui.h"
#include "lvgl/lvgl.h"
#include "notification_handler.h"
#include "notification_types.h"
#include "reticle_model.h"
#include "reticle_feature.h"
#include "event_registry.h"

// 函数：将米 (Meter) 转换为码 (Yard)
float meter_to_yard(float meters)
{
    return meters * YARDS_PER_METER;
}

// 函数：将码 (Yard) 转换为米 (Meter)
float yard_to_meter(float yards)
{
    return yards * METERS_PER_YARD;
}

static void refresh_global_zoom_ui(void)
{
    if(ui_status_zoom_label) {
        lv_label_set_text_fmt(ui_status_zoom_label, "%.*fX", g_app.video.zoom.precision, g_app.video.zoom.zoomValue);
    }

    if(ui_calibration_row_digital_zoom) {
        lv_obj_t * label = ui_comp_get_child(ui_calibration_row_digital_zoom, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
        if(label != NULL) {
            lv_label_set_text_fmt(label,
                                  "%.*f",
                                  g_app.video.zoom.precision,
                                  g_app.video.zoom.zoomValue);
        }
    }
}

static void refresh_global_freeze_ui(void)
{
    if(!ui_calibration_row_freeze) return;

    lv_obj_t * switch_obj = ui_comp_get_child(ui_calibration_row_freeze, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    if(switch_obj == NULL) return;
    if(UI_STATE_FREEZE_ON) {
        lv_obj_add_state(switch_obj, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(switch_obj, LV_STATE_CHECKED);
    }
    lv_obj_send_event(switch_obj, LV_EVENT_VALUE_CHANGED, NULL);
}

ROE_S32 UiIpcHandleNotificationRangeData(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_range_readout_label == NULL || ui_temp_distance_label == NULL) return ROE_FAILURE;
    UiNotificationRangeData * range_data = (UiNotificationRangeData *)msgData;
    if(range_data->targetCount != 0) {
        if(g_app.ui.distance_unit_item.index == TARGET_UNIT_METER) {
            lv_label_set_text_fmt(ui_range_readout_label, "%.1fM", range_data->firstDistance);
            lv_label_set_text_fmt(ui_temp_distance_label, "%.1fM", range_data->firstDistance);
        } else {
            lv_label_set_text_fmt(ui_range_readout_label, "%.1fY", meter_to_yard(range_data->firstDistance));
            lv_label_set_text_fmt(ui_temp_distance_label, "%.1fY", meter_to_yard(range_data->firstDistance));
        }
    } else {
        if(g_app.ui.distance_unit_item.index == 0) {
            lv_label_set_text(ui_range_readout_label, "----M");
            lv_label_set_text(ui_temp_distance_label, "----M");
        } else {
            lv_label_set_text(ui_range_readout_label, "----Y");
            lv_label_set_text(ui_temp_distance_label, "----Y");
        }
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationRangeCountdown(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[RANGE][NTF] countdown received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationCaptureStatus(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_snapshot_image == NULL) return ROE_FAILURE;
    UiNotificationCaptureStatus * capture_status = (UiNotificationCaptureStatus *)msgData;
    if(capture_status->action == 1) {
        lv_obj_set_hidden(ui_snapshot_image, false);
    } else {
        lv_obj_set_hidden(ui_snapshot_image, true);
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationRecordStatus(ROE_U8 * msgData)
{
    static int hidden_flag = 0;
    if(msgData == NULL || ui_record_indicator == NULL || ui_record_time_label == NULL) return ROE_FAILURE;
    UiNotificationRecordStatus * record_status = (UiNotificationRecordStatus *)msgData;
    if(record_status->countUpTime < 0) {
        lv_obj_set_hidden(ui_record_indicator, true);
        hidden_flag = 0;
    } else {
        int hours = record_status->countUpTime / 3600;
        int mins = record_status->countUpTime % 3600 / 60;
        int secs = record_status->countUpTime % 60;
        lv_label_set_text_fmt(ui_record_time_label, "%02d:%02d:%02d", hours, mins, secs);
        if(hidden_flag == 0) {
            lv_obj_set_hidden(ui_record_indicator, false);
            hidden_flag = 1;
        }
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationVideoZoomInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationVideoZoomInfo * zoom = (UiNotificationVideoZoomInfo *)msgData;
    g_app.video.zoom.zoomValue = zoom->zoomValue;
    g_app.video.zoom.precision = zoom->precision;
    refresh_global_zoom_ui();
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationRangeFinderStatus(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_lrf_row_switch == NULL || ui_lrf_row_continuous_measure == NULL || ui_rowlrf == NULL ||
       ui_range_readout == NULL || ui_temp_distance_box == NULL || ui_range_readout_label == NULL ||
       ui_temp_distance_label == NULL) {
        return ROE_FAILURE;
    }
    UiNotificationRangeFinderStatus * range_finder_status = (UiNotificationRangeFinderStatus *)msgData;
    lv_obj_t * rangefinder_switch = ui_comp_get_child(ui_lrf_row_switch, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    lv_obj_t * rangefinder_menu_switch = ui_comp_get_child(ui_lrf_row_continuous_measure, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    lv_obj_t * rangefinder_label = ui_comp_get_child(ui_rowlrf, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    if(rangefinder_switch == NULL || rangefinder_menu_switch == NULL || rangefinder_label == NULL) {
        LV_LOG_WARN("[VIDEO][NTF] rangefinder controls are not initialized");
        return ROE_FAILURE;
    }
    if(range_finder_status->state == 0) {
        lv_obj_set_state(rangefinder_switch, LV_STATE_CHECKED, false);
        lv_obj_send_event(rangefinder_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_set_state(rangefinder_menu_switch, LV_STATE_CHECKED, false);
        lv_obj_send_event(rangefinder_menu_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_label_set_text(rangefinder_label, "OFF");
        g_app.video.rangefinder_on = OFF;
        lv_obj_set_hidden(ui_range_readout, true);
        lv_obj_set_hidden(ui_temp_distance_box, true);
    } else if(range_finder_status->state == 1) {
        lv_obj_set_state(rangefinder_switch, LV_STATE_CHECKED, true);
        lv_obj_send_event(rangefinder_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_label_set_text(rangefinder_label, "ON");
        g_app.video.rangefinder_on = ON;
        if(g_app.ui.distance_unit_item.index == 0) {
            lv_label_set_text(ui_range_readout_label, "----M");
            lv_label_set_text(ui_temp_distance_label, "----M");
        } else {
            lv_label_set_text(ui_range_readout_label, "----Y");
            lv_label_set_text(ui_temp_distance_label, "----Y");
        }
        lv_obj_set_hidden(ui_range_readout, false);
        lv_obj_set_hidden(ui_temp_distance_box, false);
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationVideoInputDeviceStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[VIDEO][NTF] input device status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationAuxiliaryLighting(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[VIDEO][NTF] auxiliary lighting status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationVideoOutputFreezing(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationVideoOutputFreezing * freeze = (UiNotificationVideoOutputFreezing *)msgData;
    g_app.video.freeze_on = freeze->state;
    refresh_global_freeze_ui();

    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationVideoOutputMirrorFlip(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[VIDEO][NTF] mirror status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationVideoOutputRotating(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[VIDEO][NTF] rotate status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationMediaFilePlayOperate(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[MEDIA][NTF] play operation received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationOsdShowSwitch(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_status_date_item == NULL || ui_status_time_item == NULL) return ROE_FAILURE;
    UiNotificationOsdShowSwitch * osd_show_hide = (UiNotificationOsdShowSwitch *)msgData;
    g_app.video.osd.all = osd_show_hide->all;
    g_app.video.osd.datetime = osd_show_hide->datetime;
    if(g_app.video.osd.all == 1) {
        lv_screen_load(ui_main_page);
    } else if(g_app.video.osd.all == 0) {
        lv_screen_load(ui_temp_page);
    }
    if(g_app.video.osd.datetime == 1) {
        lv_obj_set_hidden(ui_status_date_item, false);
        lv_obj_set_hidden(ui_status_time_item, false);
    } else if(g_app.video.osd.datetime == 0) {
        lv_obj_set_hidden(ui_status_date_item, true);
        lv_obj_set_hidden(ui_status_time_item, true);
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDeviceStatus(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_rowwifi == NULL || ui_rowbluetooth == NULL || ui_status_wifi_icon == NULL) return ROE_FAILURE;
    UiNotificationDeviceStatus * device_status = (UiNotificationDeviceStatus *)msgData;
    if(device_status->bluetooth == -1 || device_status->bluetooth == OFF || device_status->bluetooth == ON) {
        if(device_status->bluetooth != -1) {
            g_app.video.device_switch.bluetooth = device_status->bluetooth;
        }
    }
    if(device_status->wifi == -1 || device_status->wifi == OFF || device_status->wifi == ON) {
        if(device_status->wifi != -1) {
            g_app.video.device_switch.wifi = device_status->wifi;
        }
    }
    if(device_status->sle == -1 || device_status->sle == OFF || device_status->sle == ON) {
        if(device_status->sle != -1) {
            g_app.video.device_switch.sle = device_status->sle;
        }
    }

    /* Update WiFi switch UI */
    lv_obj_t * wifi_switch = ui_comp_get_child(ui_rowwifi, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    if(wifi_switch == NULL) {
        LV_LOG_WARN("[VIDEO][NTF] wifi switch control is not initialized");
        return ROE_FAILURE;
    }
    if(g_app.video.device_switch.wifi == OFF) {
        lv_obj_set_state(wifi_switch, LV_STATE_CHECKED, false);
        lv_obj_send_event(wifi_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_set_style_image_recolor_opa(ui_status_wifi_icon, LV_OPA_30, LV_PART_MAIN);
    } else {
        lv_obj_set_state(wifi_switch, LV_STATE_CHECKED, true);
        lv_obj_send_event(wifi_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_set_style_image_recolor_opa(ui_status_wifi_icon, LV_OPA_0, LV_PART_MAIN);
    }

    /* Update Bluetooth switch UI */
    lv_obj_t * bluetooth_switch = ui_comp_get_child(ui_rowbluetooth, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    if(bluetooth_switch == NULL) {
        LV_LOG_WARN("[VIDEO][NTF] bluetooth switch control is not initialized");
        return ROE_FAILURE;
    }
    if(g_app.video.device_switch.bluetooth == OFF) {
        lv_obj_set_state(bluetooth_switch, LV_STATE_CHECKED, false);
        lv_obj_send_event(bluetooth_switch, LV_EVENT_VALUE_CHANGED, NULL);
    } else {
        lv_obj_set_state(bluetooth_switch, LV_STATE_CHECKED, true);
        lv_obj_send_event(bluetooth_switch, LV_EVENT_VALUE_CHANGED, NULL);
    }

    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredPseudoColorMode(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_rowimagemode == NULL || ui_status_polarity_icon == NULL) return ROE_FAILURE;
    UiNotificationInfraredPseudoColorMode * pseudo_color = (UiNotificationInfraredPseudoColorMode *)msgData;
    lv_obj_t * mode_label = ui_comp_get_child(ui_rowimagemode, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    if(mode_label == NULL) {
        LV_LOG_WARN("[VIDEO][NTF] pseudo-color mode label is not initialized");
        return ROE_FAILURE;
    }
    g_app.video.mode = pseudo_color->mode;
    switch(g_app.video.mode) {
    case 0:
        lv_label_set_text(mode_label, "White Hot");
        lv_image_set_src(ui_status_polarity_icon, IMAGES_PATH "HOT-W.png");
        break;
    case 1:
        lv_label_set_text(mode_label, "Black Hot");
        lv_image_set_src(ui_status_polarity_icon, IMAGES_PATH "HOT-B.png");
        break;
    case 2:
        lv_label_set_text(mode_label, "Iron Red");
        lv_image_set_src(ui_status_polarity_icon, IMAGES_PATH "HOT-I.png");
        break;
    case 3:
        lv_label_set_text(mode_label, "Desert Yellow");
        lv_image_set_src(ui_status_polarity_icon, IMAGES_PATH "HOT-Y.png");
        break;
    case 4:
        lv_label_set_text(mode_label, "Green Hot");
        lv_image_set_src(ui_status_polarity_icon, IMAGES_PATH "HOT-G.png");
        break;
    case 5:
        lv_label_set_text(mode_label, "Red Hot");
        lv_image_set_src(ui_status_polarity_icon, IMAGES_PATH "HOT-R.png");
        break;
    case 6:
        lv_label_set_text(mode_label, "Highlight");
        lv_image_set_src(ui_status_polarity_icon, IMAGES_PATH "HOT-H.png");
        break;
    case 7:
        lv_label_set_text(mode_label, "Outline");
        lv_image_set_src(ui_status_polarity_icon, IMAGES_PATH "HOT-O.png");
        break;
    default:
        break;
    }
    return ROE_SUCCESS;
}

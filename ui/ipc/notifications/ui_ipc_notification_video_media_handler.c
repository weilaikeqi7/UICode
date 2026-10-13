//
// Created by jinxing on 2026/3/2.
//

#include "ui.h"
#include "lvgl/lvgl.h"
#include "ui_ipc_notification_handler.h"
#include "ui_ipc_notification_types.h"
#include "reticle_model.h"
#include "reticle_feature.h"
#include "menu_event_registry.h"

// 函数：将米 (Meter) 转换为码 (Yard)
float meterToYard(float meters)
{
    return meters * YARDS_PER_METER;
}

// 函数：将码 (Yard) 转换为米 (Meter)
float yardToMeter(float yards)
{
    return yards * METERS_PER_YARD;
}

static void refresh_global_zoom_ui(void)
{
    if(ui_labelzoom) {
        lv_label_set_text_fmt(ui_labelzoom, "%.*fX", g_app.video.zoom.precision, g_app.video.zoom.zoomValue);
    }

    if(ui_calibrationrow4) {
        lv_obj_t * label = ui_comp_get_child(ui_calibrationrow4, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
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
    if(!ui_calibrationrow5) return;

    lv_obj_t * sw = ui_comp_get_child(ui_calibrationrow5, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    if(sw == NULL) return;
    if(g_freeze_switch) {
        lv_obj_add_state(sw, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(sw, LV_STATE_CHECKED);
    }
    lv_obj_send_event(sw, LV_EVENT_VALUE_CHANGED, NULL);
}

ROE_S32 UiIpcHandleNotificationRangeData(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_distancelabel == NULL || ui_tempdistancelabel == NULL) return ROE_FAILURE;
    UiNotificationRangeData * rangeData = (UiNotificationRangeData *)msgData;
    if(rangeData->targetCount != 0) {
        if(g_app.ui.distance_unit_item.index == TARGET_UNIT_METER) {
            lv_label_set_text_fmt(ui_distancelabel, "%.1fM", rangeData->firstDistance);
            lv_label_set_text_fmt(ui_tempdistancelabel, "%.1fM", rangeData->firstDistance);
        } else {
            lv_label_set_text_fmt(ui_distancelabel, "%.1fY", meterToYard(rangeData->firstDistance));
            lv_label_set_text_fmt(ui_tempdistancelabel, "%.1fY", meterToYard(rangeData->firstDistance));
        }
    } else {
        if(g_app.ui.distance_unit_item.index == 0) {
            lv_label_set_text(ui_distancelabel, "----M");
            lv_label_set_text(ui_tempdistancelabel, "----M");
        } else {
            lv_label_set_text(ui_distancelabel, "----Y");
            lv_label_set_text(ui_tempdistancelabel, "----Y");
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
    if(msgData == NULL || ui_snap == NULL) return ROE_FAILURE;
    UiNotificationCaptureStatus * captureStatus = (UiNotificationCaptureStatus *)msgData;
    if(captureStatus->action == 1) {
        lv_obj_set_hidden(ui_snap, false);
    } else {
        lv_obj_set_hidden(ui_snap, true);
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationRecordStatus(ROE_U8 * msgData)
{
    static int hidden_flag = 0;
    if(msgData == NULL || ui_contrecord == NULL || ui_recordtimelabel == NULL) return ROE_FAILURE;
    UiNotificationRecordStatus * recordStatus = (UiNotificationRecordStatus *)msgData;
    if(recordStatus->countUpTime < 0) {
        lv_obj_set_hidden(ui_contrecord, true);
        hidden_flag = 0;
    } else {
        int hours = recordStatus->countUpTime / 3600;
        int mins = recordStatus->countUpTime % 3600 / 60;
        int secs = recordStatus->countUpTime % 60;
        lv_label_set_text_fmt(ui_recordtimelabel, "%02d:%02d:%02d", hours, mins, secs);
        if(hidden_flag == 0) {
            lv_obj_set_hidden(ui_contrecord, false);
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
    if(msgData == NULL || ui_menu1row1 == NULL || ui_menu1row3 == NULL || ui_rowlrf == NULL ||
       ui_contdistance == NULL || ui_tempcontdistance == NULL || ui_distancelabel == NULL ||
       ui_tempdistancelabel == NULL) {
        return ROE_FAILURE;
    }
    UiNotificationRangeFinderStatus * rangeFinderStatus = (UiNotificationRangeFinderStatus *)msgData;
    lv_obj_t * rangefinder_switch = ui_comp_get_child(ui_menu1row1, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    lv_obj_t * rangefinder_menu_switch = ui_comp_get_child(ui_menu1row3, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    lv_obj_t * rangefinder_label = ui_comp_get_child(ui_rowlrf, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    if(rangefinder_switch == NULL || rangefinder_menu_switch == NULL || rangefinder_label == NULL) {
        LV_LOG_WARN("[VIDEO][NTF] rangefinder controls are not initialized");
        return ROE_FAILURE;
    }
    if(rangeFinderStatus->state == 0) {
        lv_obj_set_state(rangefinder_switch, LV_STATE_CHECKED, false);
        lv_obj_send_event(rangefinder_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_set_state(rangefinder_menu_switch, LV_STATE_CHECKED, false);
        lv_obj_send_event(rangefinder_menu_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_label_set_text(rangefinder_label, "OFF");
        g_app.video.rangefinder_on = OFF;
        lv_obj_set_hidden(ui_contdistance, true);
        lv_obj_set_hidden(ui_tempcontdistance, true);
    } else if(rangeFinderStatus->state == 1) {
        lv_obj_set_state(rangefinder_switch, LV_STATE_CHECKED, true);
        lv_obj_send_event(rangefinder_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_label_set_text(rangefinder_label, "ON");
        g_app.video.rangefinder_on = ON;
        if(g_app.ui.distance_unit_item.index == 0) {
            lv_label_set_text(ui_distancelabel, "----M");
            lv_label_set_text(ui_tempdistancelabel, "----M");
        } else {
            lv_label_set_text(ui_distancelabel, "----Y");
            lv_label_set_text(ui_tempdistancelabel, "----Y");
        }
        lv_obj_set_hidden(ui_contdistance, false);
        lv_obj_set_hidden(ui_tempcontdistance, false);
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
    if(msgData == NULL || ui_contitemdate == NULL || ui_contitemtime == NULL) return ROE_FAILURE;
    UiNotificationOsdShowSwitch * osdShowHide = (UiNotificationOsdShowSwitch *)msgData;
    g_app.video.osd.all = osdShowHide->all;
    g_app.video.osd.datetime = osdShowHide->datetime;
    if(g_app.video.osd.all == 1) {
        lv_screen_load(ui_MainPage);
    } else if(g_app.video.osd.all == 0) {
        lv_screen_load(ui_Temp);
    }
    if(g_app.video.osd.datetime == 1) {
        lv_obj_set_hidden(ui_contitemdate, false);
        lv_obj_set_hidden(ui_contitemtime, false);
    } else if(g_app.video.osd.datetime == 0) {
        lv_obj_set_hidden(ui_contitemdate, true);
        lv_obj_set_hidden(ui_contitemtime, true);
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDeviceStatus(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_rowwifi == NULL || ui_imgwifi == NULL) return ROE_FAILURE;
    UiNotificationDeviceStatus * deviceSwitch = (UiNotificationDeviceStatus *)msgData;
    if(deviceSwitch->bluetooth == -1 || deviceSwitch->bluetooth == OFF || deviceSwitch->bluetooth == ON) {
        if(deviceSwitch->bluetooth != -1) {
            g_app.video.dev_switch.bluetooth = deviceSwitch->bluetooth;
        }
    }
    if(deviceSwitch->wifi == -1 || deviceSwitch->wifi == OFF || deviceSwitch->wifi == ON) {
        if(deviceSwitch->wifi != -1) {
            g_app.video.dev_switch.wifi = deviceSwitch->wifi;
        }
    }
    if(deviceSwitch->sle == -1 || deviceSwitch->sle == OFF || deviceSwitch->sle == ON) {
        if(deviceSwitch->sle != -1) {
            g_app.video.dev_switch.sle = deviceSwitch->sle;
        }
    }
    lv_obj_t * wifi_switch = ui_comp_get_child(ui_rowwifi, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    if(wifi_switch == NULL) {
        LV_LOG_WARN("[VIDEO][NTF] wifi switch control is not initialized");
        return ROE_FAILURE;
    }
    LV_LOG_USER("device switch: bluetooth=%d wifi=%d sle=%d",
                g_app.video.dev_switch.bluetooth,
                g_app.video.dev_switch.wifi,
                g_app.video.dev_switch.sle);
    if(g_app.video.dev_switch.wifi == OFF) {
        lv_obj_set_state(wifi_switch, LV_STATE_CHECKED, false);
        lv_obj_send_event(wifi_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_set_style_image_recolor_opa(ui_imgwifi, LV_OPA_30, LV_PART_MAIN);
    } else {
        lv_obj_set_state(wifi_switch, LV_STATE_CHECKED, true);
        lv_obj_send_event(wifi_switch, LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_set_style_image_recolor_opa(ui_imgwifi, LV_OPA_0, LV_PART_MAIN);
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredPseudoColorMode(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_rowimagemode == NULL || ui_imgpolarity == NULL) return ROE_FAILURE;
    UiNotificationInfraredPseudoColorMode * pseudoColor = (UiNotificationInfraredPseudoColorMode *)msgData;
    lv_obj_t * mode_label = ui_comp_get_child(ui_rowimagemode, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    if(mode_label == NULL) {
        LV_LOG_WARN("[VIDEO][NTF] pseudo-color mode label is not initialized");
        return ROE_FAILURE;
    }
    g_app.video.mode = pseudoColor->mode;
    switch(g_app.video.mode) {
    case 0:
        lv_label_set_text(mode_label, "White Hot");
        lv_image_set_src(ui_imgpolarity, IMAGES_PATH "HOT-W.png");
        break;
    case 1:
        lv_label_set_text(mode_label, "Black Hot");
        lv_image_set_src(ui_imgpolarity, IMAGES_PATH "HOT-B.png");
        break;
    case 2:
        lv_label_set_text(mode_label, "Iron Red");
        lv_image_set_src(ui_imgpolarity, IMAGES_PATH "HOT-I.png");
        break;
    case 3:
        lv_label_set_text(mode_label, "Desert Yellow");
        lv_image_set_src(ui_imgpolarity, IMAGES_PATH "HOT-Y.png");
        break;
    case 4:
        lv_label_set_text(mode_label, "Green Hot");
        lv_image_set_src(ui_imgpolarity, IMAGES_PATH "HOT-G.png");
        break;
    case 5:
        lv_label_set_text(mode_label, "Red Hot");
        lv_image_set_src(ui_imgpolarity, IMAGES_PATH "HOT-R.png");
        break;
    case 6:
        lv_label_set_text(mode_label, "Highlight");
        lv_image_set_src(ui_imgpolarity, IMAGES_PATH "HOT-H.png");
        break;
    case 7:
        lv_label_set_text(mode_label, "Outline");
        lv_image_set_src(ui_imgpolarity, IMAGES_PATH "HOT-O.png");
        break;
    default:
        break;
    }
    return ROE_SUCCESS;
}

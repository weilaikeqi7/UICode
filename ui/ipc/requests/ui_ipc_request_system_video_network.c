//
// Created by jinxing on 2026/2/11.
//

#include "ui_ipc_request_sender.h"
#include "ui_ipc_request_internal.h"

ROE_S32 UiIpcSendRegisterRequest(ROE_S32 msg_queue_id, UiRequestRegister * register_type)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_LOG_IN_OUT, register_type, sizeof(UiRequestRegister), ROE_NULL);
}

ROE_S32 UiIpcSendExitMenuRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_EXIT_MENU_MODE, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendTimeRequest(ROE_S32 msg_queue_id, UiRequestSetSystemTime * set_time)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_SET_SYSTEM_TIME, set_time, sizeof(UiRequestSetSystemTime), ROE_NULL);
}

ROE_S32 UiIpcSendObserveModeRequest(ROE_S32 msg_queue_id, UiRequestSwitchMainObserveMode * request)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING,
        request,
        sizeof(UiRequestSwitchMainObserveMode),
        ROE_NULL);
}

ROE_S32 UiIpcSendPipObserveModeRequest(ROE_S32 msg_queue_id, UiRequestSwitchPipObserveMode * request)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING,
        request,
        sizeof(UiRequestSwitchPipObserveMode),
        ROE_NULL);
}

ROE_S32 UiIpcSendDayNightRequest(ROE_S32 msg_queue_id, UiRequestAdjustDayNight * set_day_night)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING,
        set_day_night,
        sizeof(UiRequestAdjustDayNight),
        ROE_NULL);
}

ROE_S32 UiIpcSendRecognitionSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustRecognitionSwitch * set_recognition_switch)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH,
                         set_recognition_switch,
                         sizeof(UiRequestAdjustRecognitionSwitch),
                         ROE_NULL);
}

ROE_S32 UiIpcSendCameraBrightnessRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraBrightness * camera_brightness)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST,
                         camera_brightness,
                         sizeof(UiRequestAdjustCameraBrightness),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredBrightnessRequest(ROE_S32 msg_queue_id, UiRequestAdjustInfraredBrightness * infrared_brightness_req)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST,
                         infrared_brightness_req,
                         sizeof(UiRequestAdjustInfraredBrightness),
                         ROE_NULL);
}

ROE_S32 UiIpcSendCameraContrastRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraContrast * camera_contrast)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST,
                         camera_contrast,
                         sizeof(UiRequestAdjustCameraContrast),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredContrastRequest(ROE_S32 msg_queue_id, UiRequestAdjustInfraredContrast * infrared_contrast)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST,
                         infrared_contrast,
                         sizeof(UiRequestAdjustInfraredContrast),
                         ROE_NULL);
}

ROE_S32 UiIpcSendFogSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustFogSwitch * fog_switch)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH,
        fog_switch,
        sizeof(UiRequestAdjustFogSwitch),
        ROE_NULL);
}

ROE_S32 UiIpcSendFogIntensityRequest(ROE_S32 msg_queue_id, UiRequestAdjustFogIntensity * fog_intensity)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST,
        fog_intensity,
        sizeof(UiRequestAdjustFogIntensity),
        ROE_NULL);
}

ROE_S32 UiIpcSendCompassSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustCompassSwitch * compass_switch)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_COMPASS_SWITCH,
                         compass_switch,
                         sizeof(UiRequestAdjustCompassSwitch),
                         ROE_NULL);
}

ROE_S32 UiIpcSendStartCompassCalibrationRequest(ROE_S32 msg_queue_id, UiRequestStartCompassCalibration * compass_calibration)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_COMPASS_START_CALIBRATION,
                         compass_calibration,
                         sizeof(UiRequestStartCompassCalibration),
                         ROE_NULL);
}

ROE_S32 UiIpcSendStopCompassCalibrationRequest(ROE_S32 msg_queue_id, UiRequestStopCompassCalibration * compass_calibration)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION,
                         compass_calibration,
                         sizeof(UiRequestStopCompassCalibration),
                         ROE_NULL);
}

ROE_S32 UiIpcSendSetCompassDeclinationRequest(ROE_S32 msg_queue_id, UiRequestSetCompassDeclination * set_compass_declination)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION,
                         set_compass_declination,
                         sizeof(UiRequestSetCompassDeclination),
                         ROE_NULL);
}

ROE_S32 UiIpcSendSaveCompassConfigRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_COMPASS_SAVE_CONFIG, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendGnssSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustGnssSwitch * gnss_switch)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_GNSS_SWITCH,
        gnss_switch,
        sizeof(UiRequestAdjustGnssSwitch),
        ROE_NULL);
}

ROE_S32 UiIpcSendGnssSystemRequest(ROE_S32 msg_queue_id, UiRequestAdjustGnssSystem * gnss_system)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING,
        gnss_system,
        sizeof(UiRequestAdjustGnssSystem),
        ROE_NULL);
}

ROE_S32 UiIpcSendCoordinateSystemRequest(ROE_S32 msg_queue_id, UiRequestAdjustCoordinateSystem * coordinate_system)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING,
                         coordinate_system,
                         sizeof(UiRequestAdjustCoordinateSystem),
                         ROE_NULL);
}

ROE_S32 UiIpcSendRestoreFactoryRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_RESTORE_FACTORY_SETTING, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendFormatDiskRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_FORMAT_DISK_PARTITION, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendWifiSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustWifiSwitch * wifi_switch_req)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_WIFI_SWITCH,
        wifi_switch_req,
        sizeof(UiRequestAdjustWifiSwitch),
        ROE_NULL);
}

ROE_S32 UiIpcSendGetWifiInfoRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_GET_WIFI_INFO, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendBluetoothSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustBluetoothSwitch * bluetooth_switch)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_BLUETOOTH_SWITCH,
        bluetooth_switch,
        sizeof(UiRequestAdjustBluetoothSwitch),
        ROE_NULL);
}

ROE_S32 UiIpcSendStarFlashSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustStarFlashSwitch * star_flash_switch)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_STAR_FLASH_SWITCH,
        star_flash_switch,
        sizeof(UiRequestAdjustStarFlashSwitch),
        ROE_NULL);
}

ROE_S32 UiIpcSendGetAppVersionRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_GET_VERSION_INFO, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendInfraredPseudoColorRequest(ROE_S32 msg_queue_id, UiRequestAdjustInfraredPseudoColor * infrared_pseudo_color)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING,
                         infrared_pseudo_color,
                         sizeof(UiRequestAdjustInfraredPseudoColor),
                         ROE_NULL);
}

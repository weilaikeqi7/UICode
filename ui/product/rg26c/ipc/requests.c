/*
 * ipcMsgQue4UiSndRequest.c
 *
 *  Created on: 2025年8月4日
 *      Author: 55
 */

#ifndef ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UISNDREQUEST_C_
#define ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UISNDREQUEST_C_

#include "rg26c_requests.h"
#include "ipcMsgQue4UiTransmission.h"
#include "ipcMsgQue4UiTypeRequest.h"
#include "rg26c_msgque.h"

#include "lvgl/logging/lv_log.h"

static inline ROE_S32
SendMsg4UiReq(ROE_S32 msgQueId, ROE_S32 msgType, void* arg, ROE_S32 argSize, StringData_st* pStrData) {
    return SendMsg4UiConcreteType(msgQueId, msgType, MSG_4_REQ_RES_INIT, arg, argSize, pStrData);
}

static inline ROE_S32
SendMsg4UiWithTimeInfoReq(ROE_S32 msgQueId, ROE_S32 msgType, RequestFileList_st* timeInfo) {
    return timeInfo ? SendMsg4UiReq(msgQueId, msgType, timeInfo, sizeof(*timeInfo), ROE_NULL) : ROE_FAILURE;
}

static inline ROE_S32
SendMsg4UiWithTimeInfo1Req(ROE_S32 msgQueId, ROE_S32 msgType, TimeInfo_st* timeInfo) {
    return timeInfo ? SendMsg4UiReq(msgQueId, msgType, timeInfo, sizeof(*timeInfo), ROE_NULL) : ROE_FAILURE;
}

ROE_S32
SendMsg4UiRegisterReq(ROE_S32 msgQueId, ROE_U8 registerType) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_LOG_IN_OUT, &registerType, sizeof(registerType), ROE_NULL);
}

ROE_S32
SendMsg4UiModeAdjustReq(ROE_S32 msgQueId, ROE_U8 mode) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING, &mode, sizeof(mode), ROE_NULL);
}

ROE_S32
SendMsg4UiZoomAdjustReq(ROE_S32 msgQueId, ROE_U8 direction) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_VIDEO_ZOOM, &direction, sizeof(direction), ROE_NULL);
}

ROE_S32
SendMsg4UiDayNightAdjustReq(ROE_S32 msgQueId, ROE_U8 direction) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING, &direction, sizeof(direction), ROE_NULL);
}

ROE_S32
SendMsg4UiRecognitionSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 direction) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH, &direction, sizeof(direction),
                         ROE_NULL);
}

ROE_S32
SendMsg4UiCameraBrightnessAdjustReq(ROE_S32 msgQueId, ROE_U8 direction) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST, &direction, sizeof(direction), ROE_NULL);
}

ROE_S32
SendMsg4UiInfraredBrightnessAdjustReq(ROE_S32 msgQueId, ROE_U8 direction) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST, &direction, sizeof(direction),
                         ROE_NULL);
}

ROE_S32
SendMsg4UiCameraContrastAdjustReq(ROE_S32 msgQueId, ROE_U8 direction) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST, &direction, sizeof(direction), ROE_NULL);
}

ROE_S32
SendMsg4UiInfraredContrastAdjustReq(ROE_S32 msgQueId, ROE_U8 direction) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST, &direction, sizeof(direction), ROE_NULL);
}

ROE_S32
SendMsg4UiFogSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH, &status, sizeof(status), ROE_NULL);
}

ROE_S32
SendMsg4UiFogIntensityAdjustReq(ROE_S32 msgQueId, ROE_U8 intensity) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST, &intensity, sizeof(intensity), ROE_NULL);
}

ROE_S32
SendMsg4UiCompassSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_COMPASS_SWITCH, &status, sizeof(status), ROE_NULL);
}

ROE_S32
SendMsg4UiCompassStartCalibrationReq(ROE_S32 msgQueId, RequestCompassStartCali_st* compassStartCali) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_COMPASS_START_CALIBRATION, &compassStartCali->method,
                         sizeof(compassStartCali->method) + sizeof(compassStartCali->number), ROE_NULL);
}

ROE_S32
SendMsg4UiCompassStopCalibrationReq(ROE_S32 msgQueId, ROE_U8 ifsave) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION, &ifsave, sizeof(ifsave), ROE_NULL);
}

ROE_S32
SendMsg4UiReqSetMagneticDeclination(ROE_S32 msgQueId, ROE_FLOAT angle) {
    LV_LOG_USER("SendMsg4UiReqSetMagneticDeclination angle = %f", angle);
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION, &angle, sizeof(angle), ROE_NULL);
}

ROE_S32
SendMsg4UiCompassSaveCfgReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_COMPASS_SAVE_CONFIG, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiGnssSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_GNSS_SWITCH, &status, sizeof(status), ROE_NULL);
}

ROE_S32
SendMsg4UiGnssSystemAdjustReq(ROE_S32 msgQueId, ROE_U8 system) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING, &system, sizeof(system), ROE_NULL);
}

ROE_S32
SendMsg4UiCoordinateSystemAdjustReq(ROE_S32 msgQueId, ROE_U8 system) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING, &system, sizeof(system), ROE_NULL);
}

ROE_S32
SendMsg4UiResetReq(ROE_S32 msgQueId) { return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_RESTORE_FACTORY_SETTING, ROE_NULL, 0, ROE_NULL); }

ROE_S32
SendMsg4UiFormatReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_FORMAT_DISK_PARTITION, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiWifiSwitchReq(ROE_S32 msgQueId, ROE_U8 status) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_WIFI_SWITCH, &status, sizeof(status), ROE_NULL);
}

ROE_S32
SendMsg4UiWifiInfoReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_GET_WIFI_INFO, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiAppVersionReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_GET_VERSION_INFO, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiPseudocolorAdjustReq(ROE_S32 msgQueId, ROE_U8 mode) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING, &mode, sizeof(mode), ROE_NULL);
}

//获取媒体文件列表的秒应为-1
ROE_S32
SendMsg4UiGainMediaListReq(ROE_S32 msgQueId, RequestFileList_st* timeInfo) {
    return SendMsg4UiWithTimeInfoReq(msgQueId, MSG_4_REQ_RES_GET_MEDIA_FILE_LIST, timeInfo);
}

// ROE_S32
// SendMsg4UiMediaListPageTurnReq(ROE_S32 msgQueId, ROE_U8 direction) {
//     return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_GET_MEDIA_FILE_LIST_PAGE, &direction, sizeof(direction), ROE_NULL);
// }

static inline ROE_S32
SendMsg4UiDelOrPlayMediaFileReq(ROE_S32 msgQueId, ROE_S32 concreteType, ROE_S8* filename) {
    StringData_st strData = {.stringNum = 1, .pStringList = {filename}};
    return SendMsg4UiReq(msgQueId, concreteType, ROE_NULL, 0, &strData);
}

ROE_S32
SendMsg4UiMediaFileDelReq(ROE_S32 msgQueId, ROE_S8* filename) {
    return SendMsg4UiDelOrPlayMediaFileReq(msgQueId, MSG_4_REQ_RES_DEL_MEDIA_FILE, filename);
}

ROE_S32
SendMsg4UiMediaFilePlayReq(ROE_S32 msgQueId, ROE_S8* filename) {
    return SendMsg4UiDelOrPlayMediaFileReq(msgQueId, MSG_4_REQ_RES_PLAY_MEDIA_FILE, filename);
}

ROE_S32
SendMsg4UiNextOrPriorMediaFilePlayReq(ROE_S32 msgQueId, ROE_U8 direction) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE, &direction, sizeof(direction),
                         ROE_NULL);
}

ROE_S32
SendMsg4UiMediaFilePlayExitReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiRangeSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_RANGE_FINDER_OPERATE, &status, sizeof(status), ROE_NULL);
}

ROE_S32
SendMsg4UiRangeFrequencyAdjustReq(ROE_S32 msgQueId, ROE_U8 frequency) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST, &frequency, sizeof(frequency), ROE_NULL);
}

ROE_S32
SendMsg4UiRangeTimeSetAdjustReq(ROE_S32 msgQueId, ROE_U8 timeSet) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST, &timeSet, sizeof(timeSet), ROE_NULL);
}

ROE_S32
SendMsg4UiPipSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_PIP_SWITCH, &status, sizeof(status), ROE_NULL);
}

ROE_S32
SendMsg4UiExtendDisplaySwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH, &status, sizeof(status),
                         ROE_NULL);
}

ROE_S32
SendMsg4UiBrightnessOledAdjustReq(ROE_S32 msgQueId, ROE_U8 brightness) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST, &brightness, sizeof(brightness), ROE_NULL);
}

ROE_S32
SendMsg4UiContrastOledAdjustReq(ROE_S32 msgQueId, ROE_U8 contrast) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST, &contrast, sizeof(contrast), ROE_NULL);
}

ROE_S32
SendMsg4UiMenuExitReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_EXIT_MENU_MODE, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiSetSystemTimeReq(ROE_S32 msgQueId, TimeInfo_st* timeInfo) {
    return SendMsg4UiWithTimeInfo1Req(msgQueId, MSG_4_REQ_RES_SET_SYSTEM_TIME, timeInfo);
}

ROE_S32
SendMsg4UiShutdownReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_SHUTDOWN, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiDialogBoxExitReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_EXIT_DIALOG_BOX, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiPlayBackExitReq(ROE_S32 msgQueId) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST, ROE_NULL, 0, ROE_NULL);
}

ROE_S32
SendMsg4UiHolderRunStatusReq(ROE_S32 msgQueId, RequestHolderRunStatus_st* requestHolderRunStatus) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_PANTILT_MOVING_CONTROL, &requestHolderRunStatus->dir,
                         sizeof(requestHolderRunStatus->dir) + sizeof(requestHolderRunStatus->type), ROE_NULL);
}

ROE_S32
SendMsg4UiHolderRunSpeedReq(ROE_S32 msgQueId, RequestHolderRunSpeed_st* requestHolderSpeedStatus) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST, &requestHolderSpeedStatus->dir,
                         sizeof(requestHolderSpeedStatus->dir) + sizeof(requestHolderSpeedStatus->speed), ROE_NULL);
}

ROE_S32
SendMsg4UiRequestThresholdReq(ROE_S32 msgQueId, RequestThreshold_st* requestThreshold) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD, &requestThreshold->threshold,
                         sizeof(requestThreshold->threshold), ROE_NULL);
}

ROE_S32
SendMsg4UiRequestTypeReq(ROE_S32 msgQueId, RequestType_st* requestType) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE, &requestType->type, sizeof(requestType->type),
                         ROE_NULL);
}

ROE_S32
SendMsg4UiRequestLanguageReq(ROE_S32 msgQueId, RequestType_st* requestType) {
    return SendMsg4UiReq(msgQueId, MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG, &requestType->type, sizeof(requestType->type),
                         ROE_NULL);
}

#endif /* ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UISNDREQUEST_C_ */

/*
 * ipcMsgQue4UiRcvNotify.c
 *
 *  Created on: 2025年8月4日
 *      Author: 55
 */

#include "rg26c_recv.h"
#include <string.h>
#include "ipcMsgQue4UiTypeNotify.h"
#include "ipcMsgQue4UiTypeResponse.h"
#include "msgNotify.h"
#include "msgRes.h"
#include "ui_playlist.h"

ReticleInfo_st reticle[UI_RETICLE_NUM];

/*                     处理通知信息                        */
ROE_S32
handleMagneticDeclinationData4Notify(ROE_U8* msgData) {
    NotifyMagneticDeclination_st* angle = (NotifyMagneticDeclination_st*)msgData;
    /* 具体操作 */
    set_Magnetic(angle->magneticDeclination);
    return ROE_SUCCESS;
}

ROE_S32
handleModeNotify(ROE_U8* msgData) {
    NotifyMode_st* mode = (NotifyMode_st*)msgData;

    set_curmode(mode->modeStatus);
    return ROE_SUCCESS;
}

ROE_S32
handleSelfTestDataNotify(ROE_U8* msgData) {
    NotifySelTest_st* selfTest = (NotifySelTest_st*)msgData;
    /* 具体操作 */
    set_self_data(&selfTest->selfTestData);
    return ROE_SUCCESS;
}

ROE_S32
handleCompassDataNotify(ROE_U8* msgData) {
    NotifyCompass_st* compassData = (NotifyCompass_st*)msgData;
    /* 具体操作 */
    set_roll_angle(compassData->compassData.roll);
    set_pitch_angle(compassData->compassData.pitch);
    set_Azimuth_angle(compassData->compassData.azimuth);
    return ROE_SUCCESS;
}

ROE_S32
handleGnssDataNotify(ROE_U8* msgData) {
    NotifyGnss_st* gnssData = (NotifyGnss_st*)msgData;
    /* 具体操作 */
    set_gnss_data(&gnssData->gnssData);
    return ROE_SUCCESS;
}

ROE_S32
handleRangeDataNotify(ROE_U8* msgData) {
    NotifyRange_st* rangeData = (NotifyRange_st*)msgData;
    /* 具体操作 */
    LV_LOG_USER("rangeData->rangeData.objNum = %d", rangeData->rangeData.objNum);
    set_range_data(&rangeData->rangeData);
    return ROE_SUCCESS;
}

ROE_S32
handleVccVolDataNotify(ROE_U8* msgData) {
    NotifyVccVol_st* vccVolData = (NotifyVccVol_st*)msgData;
    /* 具体操作 */
    set_state_data(&vccVolData->vccVolData);
    return ROE_SUCCESS;
}

ROE_S32
handleCountdownDataNotify(ROE_U8* msgData) {
    NotifyRangeCountDown_st* countdownData = (NotifyRangeCountDown_st*)msgData;
    /* 具体操作 */
    set_range_countdown(countdownData->countDownTime);
    return ROE_SUCCESS;
}

ROE_S32
handleSnapDataNotify(ROE_U8* msgData) {
    NotifySnap_st* snapData = (NotifySnap_st*)msgData;
    /* 具体操作 */
    set_snap_data(snapData->snapStatus);
    return ROE_SUCCESS;
}

ROE_S32
handleRecordDataNotify(ROE_U8* msgData) {
    NotifyRecord_st* recordData = (NotifyRecord_st*)msgData;
    /* 具体操作 */
    set_record_data(recordData->countUpTime);
    return ROE_SUCCESS;
}

ROE_S32
handleCameraZoomDataNotify(ROE_U8* msgData) {
    NotifyZoom_st* zoomRatio = (NotifyZoom_st*)msgData;
    /* 具体操作 */
    set_zoom_data(zoomRatio);
    return ROE_SUCCESS;
}

ROE_S32
handleCalibrationDataNotify(ROE_U8* msgData) {
    NotifyCalibrationInfo_st* calibrationData = (NotifyCalibrationInfo_st*)msgData;
    /* 具体操作 */
    set_calibration_info(&calibrationData->calibrationInfo);
    return ROE_SUCCESS;
}

ROE_S32
handleDialogBoxDataNotify(ROE_U8* msgData) {
    NotifyDialogBox_st* dialogBoxStatus = (NotifyDialogBox_st*)msgData;
    /* 具体操作 */
    set_DialogBox_data(dialogBoxStatus);
    return ROE_SUCCESS;
}

ROE_S32
handleMenuDataNotify(ROE_U8* msgData) {
    NotifyMenu_st* recordMenuData = (NotifyMenu_st*)msgData;
    /* 具体操作 */
    set_menu_display(recordMenuData);
    return ROE_SUCCESS;
}

ROE_S32
handleButtonDataNotify(ROE_U8* msgData) {
    NotifyButton_st* buttonData = (NotifyButton_st*)msgData;
    /* 具体操作 */
    if (buttonData->event.mode == 1) {
        //LV_LOG_USER("mode = %d, code = %d, value = %d", buttonData->event.mode, buttonData->event.code, buttonData->event.value);
        set_button_data(buttonData->event.code, buttonData->event.value);
    } else {
        //LV_LOG_USER("mode = %d, code = %d, value = %d", buttonData->event.mode, buttonData->event.code, buttonData->event.value);
        set_button_status(buttonData);
    }
    return ROE_SUCCESS;
}

ROE_S32
handleRangeStatusDataNotify(ROE_U8* msgData) {
    NotifyRangeStatus_st* rangeStatus = (NotifyRangeStatus_st*)msgData;
    /* 具体操作 */
    set_range_status(rangeStatus->rangeStatus);
    return ROE_SUCCESS;
}

ROE_S32
handlePathDataNotify(ROE_U8* msgData) {
    NotifyPath_st* pathData = (NotifyPath_st*)msgData;
    msgData += sizeof(NotifyPath_st);
    ROE_U8 curStrSize = *msgData;
    ROE_CHAR* mediaFilePath = (ROE_CHAR*)(++msgData);
    msgData += curStrSize;
    ROE_CHAR* reticleFilePath = (ROE_CHAR*)(++msgData);

    set_path_data(mediaFilePath);
    /* 具体操作 */
    return ROE_SUCCESS;
}

ROE_S32
handleModeAndReticleDataNotify(ROE_U8* msgData) {
    NotifyReticle_st* modeAndReticle = (NotifyReticle_st*)msgData;
    msgData += sizeof(NotifyReticle_st);

    ROE_U8 curStrLen;

    for (ROE_U8 index = 0; index < UI_RETICLE_NUM; index++) {
        memcpy(&reticle[index].posAndSize, modeAndReticle->sizeAndPos + index, sizeof(ReticleSizeAndPos_st));
        curStrLen = *msgData;
        reticle[index].filename = (ROE_S8*)(++msgData);
        msgData += curStrLen;
    }
    // LV_LOG_USER("x = %d, y = %d, w = %d, h = %d", reticle[0].posAndSize.showPos.posX,
    //             reticle[0].posAndSize.showPos.posY, reticle[0].posAndSize.size.width,
    //             reticle[0].posAndSize.size.height);
    /* 具体操作 */
    return ROE_SUCCESS;
}

ROE_S32
handlePantiltHorizontalAngle(ROE_U8* msgData) {
    NotifyHolderAngle_st* HolderAngle = (NotifyHolderAngle_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

ROE_S32
handlePantiltVerticalAngle(ROE_U8* msgData) {
    NotifyHolderAngle_st* HolderAngle = (NotifyHolderAngle_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

ROE_S32
handlePantiltHorizontalRun(ROE_U8* msgData) {
    NotifyHolderRun_st* HolderRun = (NotifyHolderRun_st*)msgData;
    /* 具体操作 */
    set_pantiltHorizontalRun_data(HolderRun);
    return ROE_SUCCESS;
}

ROE_S32
handlePantiltVerticalRun(ROE_U8* msgData) {
    NotifyHolderRun_st* HolderRun = (NotifyHolderRun_st*)msgData;
    /* 具体操作 */
    set_pantiltVerticalRun_data(HolderRun);
    return ROE_SUCCESS;
}

ROE_S32
handlePeripheralsAbility(ROE_U8* msgData) {
    NotifyPeripherals_st* Peripherals = (NotifyPeripherals_st*)msgData;
    /* 具体操作 */
    set_perpheral_data(Peripherals);
    return ROE_SUCCESS;
}

ROE_S32
handleBadPointThreshold(ROE_U8* msgData) {
    NotifyBadPointTh_st* BadPointThreshold = (NotifyBadPointTh_st*)msgData;
    /* 具体操作 */
    set_bad_point_th(BadPointThreshold);
    return ROE_SUCCESS;
}

ROE_S32
handleBadPointNum(ROE_U8* msgData) {
    NotifyBadPointNum_st* BadPointNum = (NotifyBadPointNum_st*)msgData;
    /* 具体操作 */
    set_bad_point_num(BadPointNum);
    return ROE_SUCCESS;
}

ROE_S32
handleGpsSystem(ROE_U8* msgData) {
    NotifyGpsIndex_st* gpsIndex = (NotifyGpsIndex_st*)msgData;

    set_gps_index(gpsIndex);

    return ROE_SUCCESS;
}

ROE_S32
handleBtyInformation(ROE_U8* msgData) {
    NotifyBtyInfo_st* bty_info = (NotifyBtyInfo_st*)msgData;
    set_bty_info(bty_info);

    return ROE_SUCCESS;
}

ROE_S32
handleTerminalGimbalInformation(ROE_U8* msgDat) {
    NotifyGimbal_st* gimbal_info = (NotifyGimbal_st*)msgDat;
    set_gimbal_status(gimbal_info);

    return ROE_SUCCESS;
}

ROE_S32
handleOledScreenInformation(ROE_U8* msgDat) {
    NotifyOLedIInfo_st* oled_info = (NotifyOLedIInfo_st*)msgDat;
    set_oled_status(oled_info);

    return ROE_SUCCESS;
}

/*                     处理响应信息                        */

ROE_S32
handleModeAndReticleDataRes(ROE_U8* msgData) {
    ResponseModeAdjust_st* result = (ResponseModeAdjust_st*)msgData;

    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleRegisterResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleZoomAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleShutdownResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleDialogBoxExitResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handlePlayBackExitResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleDayNightAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleRecognitionSwitchAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleCameraBrightnessAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleInfraredBrightnessAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleCameraContrastAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleInfraredContrastAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleFogSwitchAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleFogIntensityAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleCompassSwitchAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleCompassStartCalibrationResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleCompassStopCalibrationResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleCompassSetMagneticDeclinationResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleCompassSaveConfigResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleGnssSwitchAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleGnssSystemAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleCoordinateSystemAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleResetResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    set_reset_res(result->result);
    return ROE_SUCCESS;
}

static ROE_S32
handleFormatResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    set_format_res(result->result);
    return ROE_SUCCESS;
}

static ROE_S32
handleWifiSwitchAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    set_wifi_switch(result->result);
    return ROE_SUCCESS;
}

static ROE_S32
handleGainWifiInfoResponse(ROE_U8* msgData) {
    ResponseWifiInfo_st* result = (ResponseWifiInfo_st*)msgData;
    ROE_S8* wifiInfo[3] = {ROE_NULL}; //0:ssid, 1: key 2:rtspServerAddr
    LV_LOG_USER("wifi %d", result->result);
    if (result->result == 0) {
        msgData += sizeof(ResponseWifiInfo_st);
        ROE_U8 curLen;

        for (ROE_U8 index = 0; index < 3; index++) {
            curLen = *msgData;
            wifiInfo[index] = (ROE_S8*)(++msgData);
            msgData += curLen;
        }
        LV_LOG_USER("wifi %s", wifiInfo[0]);
        LV_LOG_USER("wifi %s", wifiInfo[1]);
        LV_LOG_USER("wifi %s", wifiInfo[2]);
        set_wifi_info(wifiInfo);
    } else {
    }

    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleGainVersionResponse(ROE_U8* msgData) {
    ResponseAppVersion_st* result = (ResponseAppVersion_st*)msgData;
    ROE_S8* appVersion = ROE_NULL;
    LV_LOG_USER("version %d", result->result);
    if (result->result == 0) {
        msgData += sizeof(ResponseAppVersion_st);
        appVersion = (ROE_S8*)(++msgData);
        set_version_info(appVersion);
        LV_LOG_USER("version %s", appVersion);
    } else {
    }

    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handlePseudcolorModeAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    set_PseudcolorModeAdjust(result);
    return ROE_SUCCESS;
}

static ROE_S32
handleGainMediaFileListResponse(ROE_U8* msgData) {
    ResponseGainMeidaFileList_st* fileInfo = (ResponseGainMeidaFileList_st*)msgData;
    ResponseFileInfo_st fileList[UI_MAX_MEDIA_FILE_NUM_ONE_PAGE];
    LV_LOG_USER("file result = %d", fileInfo->commonRes.result);
    // if (fileInfo->commonRes.result == 0) //操作成功失败
    // {
    LV_LOG_USER("fileTotalNum %d, fileCurrentNum %d", fileInfo->totalFileSize, fileInfo->currentFileNum);
    msgData += sizeof(ResponseGainMeidaFileList_st);
    for (ROE_U8 i = 0; i < fileInfo->currentFileNum; i++) {
        fileList[i].fileType = *msgData;
        msgData += sizeof(ROE_U8);
        fileList[i].fileSize = *(ROE_S64*)msgData;
        msgData += sizeof(ROE_S64);
        fileList[i].fileDuration = *(ROE_U32*)msgData;
        msgData += sizeof(ROE_U32);
        fileList[i].fileCreateTime = *(ROE_U32*)msgData;
        msgData += sizeof(ROE_U32);
        fileList[i].fileNameLength = *msgData;
        msgData += sizeof(ROE_U8);
        fileList[i].fileName = (ROE_S8*)msgData;
        msgData += fileList[i].fileNameLength;
        // LV_LOG_USER("fileType %d, fileSize %d, fileDuration %d, fileCreateTime %d, fileName %s", fileList[i].fileType,
        //             fileList[i].fileSize, fileList[i].fileDuration, fileList[i].fileCreateTime, fileList[i].fileName);
    }
    play_list_display(fileInfo, fileList);
    // } else {
    // un_play_list_display();
    // }

    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleDeleteMediaFileResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;

    LV_LOG_USER("delete result %d", result->result);
    if (result->result == 0) {
        set_del_ok();
    }
    return ROE_SUCCESS;
}

static ROE_S32
handlePlayMediaFileResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    LV_LOG_USER("Play result = %d", result->result);
    if (result->result == 0) {
        set_play_ok();
    }
    return ROE_SUCCESS;
}

static ROE_S32
handlePlayNextPriorMediaFileResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleExitPlayMediaFileResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    LV_LOG_USER("ExitPlay result = %d", result->result);
    if (result->result == 0) {
        set_exit_play_ok();
    }
    return ROE_SUCCESS;
}

static ROE_S32
handleRangeSwitchAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    if (result->result == 0) {
        set_range_power();
    }
    return ROE_SUCCESS;
}

static ROE_S32
handleRangeFrequencyAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleRangeTimeSetAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handlePipSwitchAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;

    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleExtendDisplaySwitchAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleOledBrightnessAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleOledContrastAdjustResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleExitMenuResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handleSetSystemTimeResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handlePantiltMoveControlResponse(ROE_U8* msgData) {
    MoveControlResponse_t* result = (MoveControlResponse_t*)msgData;
    //set_pantilt_Response(result);

    /* 具体操作 */
    return ROE_SUCCESS;
}

static ROE_S32
handlePantiltSpeedControlResponse(ROE_U8* msgData) {
    ResponseSuccOrFail_st* result = (ResponseSuccOrFail_st*)msgData;
    /* 具体操作 */
    return ROE_SUCCESS;
}

ROE_S32
ParseNotifyAndResMsg(ROE_SL msgType, RoeIpcMsgQueRawData_st* rawData) {
    ROE_U8* msgData = (ROE_U8*)(rawData->data);
    switch ((RoeIpcMsgQue4Type_e)msgType) {
        /*  接收通知信息   */
        case MSG_4_NOTIFY_MAGNETIC_DECLINATION: return handleMagneticDeclinationData4Notify(msgData);

        case MSG_4_NOTIFY_OBSERVE_MODE: return handleModeNotify(msgData);

        case MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO: return handleSelfTestDataNotify(msgData);

        case MSG_4_NOTIFY_COMPASS_DATA: return handleCompassDataNotify(msgData);

        case MSG_4_NOTIFY_GNSS_DATA: return handleGnssDataNotify(msgData);

        case MSG_4_NOTIFY_RANGE_DATA: return handleRangeDataNotify(msgData);

        case MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO: return handleVccVolDataNotify(msgData);

        case MSG_4_NOTIFY_RANGE_COUNT_DOWN: return handleCountdownDataNotify(msgData);

        case MSG_4_NOTIFY_CAPTURE_STATUS: return handleSnapDataNotify(msgData);

        case MSG_4_NOTIFY_RECORD_STATUS: return handleRecordDataNotify(msgData);

        case MSG_4_NOTIFY_VIDEO_ZOOM_INFO: return handleCameraZoomDataNotify(msgData);

        case MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE: return handleCalibrationDataNotify(msgData);

        case MSG_4_NOTIFY_DIALOG_BOX_DISP: return handleDialogBoxDataNotify(msgData);

        case MSG_4_NOTIFY_MAIN_MENU_OPERATE: return handleMenuDataNotify(msgData);

        case MSG_4_NOTIFY_KEY_EVENT_INFO: return handleButtonDataNotify(msgData);

        case MSG_4_NOTIFY_RANGE_FINDER_STATUS: return handleRangeStatusDataNotify(msgData);

        case MSG_4_NOTIFY_RESOURCE_PATH_INFO: return handlePathDataNotify(msgData);

        case MSG_4_NOTIFY_RETICLE_OVERALL_INFO: return handleModeAndReticleDataNotify(msgData);

        case MSG_4_NOTIFY_PANTILT_HORIZONTAL_ANGLE: return handlePantiltHorizontalAngle(msgData);

        case MSG_4_NOTIFY_PANTILT_VERTICAL_ANGLE: return handlePantiltVerticalAngle(msgData);

        case MSG_4_NOTIFY_PANTILT_HORIZONTAL_RUNNING_STATUS: return handlePantiltHorizontalRun(msgData);

        case MSG_4_NOTIFY_PANTILT_VERTICAL_RUNNING_STATUS: return handlePantiltVerticalRun(msgData);

        case MSG_4_NOTIFY_DEVICE_ABILITY: return handlePeripheralsAbility(msgData);

        case MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD: return handleBadPointThreshold(msgData);

        case MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM: return handleBadPointNum(msgData);

        case MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO: return handleGpsSystem(msgData);

        case MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO: return handleBtyInformation(msgData);

        case MSG_4_NOTIFY_PANTILT_OPERATE_INFO: return handleTerminalGimbalInformation(msgData);

        case MSG_4_NOTIFY_MAIN_DISPLAY_STATUS: return handleOledScreenInformation(msgData);

        /*  接收响应信息   */
        case MSG_4_REQ_RES_LOG_IN_OUT: return handleRegisterResponse(msgData);

        case MSG_4_REQ_RES_EXIT_MENU_MODE: return handleExitMenuResponse(msgData);

        case MSG_4_REQ_RES_SET_SYSTEM_TIME: return handleSetSystemTimeResponse(msgData);

        case MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING: return handleModeAndReticleDataRes(msgData);

        case MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING: return handleDayNightAdjustResponse(msgData);

        case MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH: return handleRecognitionSwitchAdjustResponse(msgData);

        case MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST: return handleCameraBrightnessAdjustResponse(msgData);

        case MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST: return handleInfraredBrightnessAdjustResponse(msgData);

        case MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST: return handleCameraContrastAdjustResponse(msgData);

        case MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST: return handleInfraredContrastAdjustResponse(msgData);

        case MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH: return handleFogSwitchAdjustResponse(msgData);

        case MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST: return handleFogIntensityAdjustResponse(msgData);

        case MSG_4_REQ_RES_COMPASS_SWITCH: return handleCompassSwitchAdjustResponse(msgData);

        case MSG_4_REQ_RES_COMPASS_START_CALIBRATION: return handleCompassStartCalibrationResponse(msgData);

        case MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION: return handleCompassStopCalibrationResponse(msgData);

        case MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION:
            return handleCompassSetMagneticDeclinationResponse(msgData);

        case MSG_4_REQ_RES_COMPASS_SAVE_CONFIG: return handleCompassSaveConfigResponse(msgData);

        case MSG_4_REQ_RES_GNSS_SWITCH: return handleGnssSwitchAdjustResponse(msgData);

        case MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING: return handleGnssSystemAdjustResponse(msgData);

        case MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING: return handleCoordinateSystemAdjustResponse(msgData);

        case MSG_4_REQ_RES_RESTORE_FACTORY_SETTING: return handleResetResponse(msgData);

        case MSG_4_REQ_RES_FORMAT_DISK_PARTITION: return handleFormatResponse(msgData);

        case MSG_4_REQ_RES_WIFI_SWITCH: return handleWifiSwitchAdjustResponse(msgData);

        case MSG_4_REQ_RES_GET_WIFI_INFO: return handleGainWifiInfoResponse(msgData);

        case MSG_4_REQ_RES_GET_VERSION_INFO: return handleGainVersionResponse(msgData);

        case MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING: return handlePseudcolorModeAdjustResponse(msgData);

        case MSG_4_REQ_RES_GET_MEDIA_FILE_LIST: return handleGainMediaFileListResponse(msgData);
        //case MSG_4_REQ_RES_GET_MEDIA_FILE_LIST_PAGE: return handleGainMediaFileListResponse(msgData);
        case MSG_4_REQ_RES_DEL_MEDIA_FILE: return handleDeleteMediaFileResponse(msgData);

        case MSG_4_REQ_RES_PLAY_MEDIA_FILE: return handlePlayMediaFileResponse(msgData);

        case MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE: return handlePlayNextPriorMediaFileResponse(msgData);

        case MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY: return handleExitPlayMediaFileResponse(msgData);

        case MSG_4_REQ_RES_RANGE_FINDER_OPERATE: return handleRangeSwitchAdjustResponse(msgData);

        case MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST: return handleRangeFrequencyAdjustResponse(msgData);

        case MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST: return handleRangeTimeSetAdjustResponse(msgData);

        case MSG_4_REQ_RES_PIP_SWITCH: return handlePipSwitchAdjustResponse(msgData);

        case MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH: return handleExtendDisplaySwitchAdjustResponse(msgData);

        case MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST: return handleOledBrightnessAdjustResponse(msgData);

        case MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST: return handleOledContrastAdjustResponse(msgData);

        case MSG_4_REQ_RES_VIDEO_ZOOM: return handleZoomAdjustResponse(msgData);

        case MSG_4_REQ_RES_SHUTDOWN: return handleShutdownResponse(msgData);

        case MSG_4_REQ_RES_EXIT_DIALOG_BOX: return handleDialogBoxExitResponse(msgData);

        case MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST: return handlePlayBackExitResponse(msgData);

        case MSG_4_REQ_RES_PANTILT_MOVING_CONTROL: return handlePantiltMoveControlResponse(msgData);

        case MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST: return handlePantiltSpeedControlResponse(msgData);
        case MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD: return ROE_SUCCESS;
        case MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE: return ROE_SUCCESS;
        case MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG: return ROE_SUCCESS;
        default: break;
    }
    return ROE_FAILURE;
}

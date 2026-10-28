/*
 * ipcMsgQue4UiTypeResponse.h
 *
 *  Created on: 2025年8月4日
 *      Author: 55
 */

#ifndef ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPERESPONSE_H_
#define ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPERESPONSE_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include "ipcMsgQue4UiTypeCommon.h"
#pragma pack(push, 1)

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 result;
} ResponseSuccOrFail_st;

typedef ResponseSuccOrFail_st ResponseRegister_st;
typedef ResponseSuccOrFail_st ResponseExitMenu_st;
typedef ResponseSuccOrFail_st ResponseSetSystemTime_st;
typedef ResponseSuccOrFail_st ResponseDayNightAdjust_st;
typedef ResponseSuccOrFail_st ResponseRecognitionSwicthAdjust_st;
typedef ResponseSuccOrFail_st ResponseCameraBrightnessAdjust_st;
typedef ResponseSuccOrFail_st ResponseInfraredBrightnessAdjust_st;
typedef ResponseSuccOrFail_st ResponseCameraContrastAdjust_st;
typedef ResponseSuccOrFail_st ResponseInfraredContrastAdjust_st;
typedef ResponseSuccOrFail_st ResponseOledContrastAdjust_st;
typedef ResponseSuccOrFail_st ResponseOledContrastAdjust_st;
typedef ResponseSuccOrFail_st ResponseCameraZoomAdjust_st;
typedef ResponseSuccOrFail_st ResponseInfraredZoomAdjust_st;

typedef ResponseSuccOrFail_st ResponseFogSwitchAdjust_st;
typedef ResponseSuccOrFail_st ResponseFogIntensityAdjust_st;
typedef ResponseSuccOrFail_st ResponseCompassSwitchAdjust_st;
typedef ResponseSuccOrFail_st ResponseCompassStartCalibration_st;
typedef ResponseSuccOrFail_st ResponseCompassStopCalibration_st;
typedef ResponseSuccOrFail_st ResponseCompassSetMagneticDeclination_st;
typedef ResponseSuccOrFail_st ResponseCompassSaveConfig_st;
typedef ResponseSuccOrFail_st ResponseReste_st;
typedef ResponseSuccOrFail_st ResponseFormat_st;
typedef ResponseSuccOrFail_st ResponsePlayMediaFile_st;
typedef ResponseSuccOrFail_st ResponsePlayPriorNextMediaFile_st;
typedef ResponseSuccOrFail_st ResponseExitPlayMediaFile_st;

typedef ResponseSuccOrFail_st ResponseCompassSwicthAdjust_st;
typedef ResponseSuccOrFail_st ResponseGnssSwicthAdjust_st;
typedef ResponseSuccOrFail_st ResponseRangeSwicthAdjust_st;
typedef ResponseSuccOrFail_st ResponseWifiSwicthAdjust_st;

typedef ResponseSuccOrFail_st ResponseExtendDisplaySwicthAdjust_st;

typedef ResponseSuccOrFail_st ResponseGnssSystemTypeAdjust_st;
typedef ResponseSuccOrFail_st ResponseCoordinateSystemTypeAdjust_st;

typedef ResponseSuccOrFail_st ResponseRangeFrequencyAdjust_st;
typedef ResponseSuccOrFail_st ResponseRangeTimeSetAdjust_st;

typedef ResponseSuccOrFail_st ResponseExtendDisplaySwicth_st;

typedef ResponseSuccOrFail_st ResponseWifiInfo_st;
typedef ResponseSuccOrFail_st ResponseAppVersion_st;

typedef ResponseSuccOrFail_st ResponseModeAdjust_st;
typedef ResponseSuccOrFail_st ResponsePipSwitchAdjust_st;
typedef ResponseSuccOrFail_st ResponsePseudocolorAdjust_st;
typedef ResponseSuccOrFail_st ResponseDelMediaFile_st;

typedef struct {
    ResponseSuccOrFail_st commonRes;
    ROE_U32 totalFileSize;
    ROE_U8 currentFileNum;
} ResponseGainMeidaFileList_st, ResponseTurnPageMeidaFileList_st;

typedef struct {
    ROE_U8 fileType;
    ROE_S64 fileSize;
    ROE_U32 fileDuration;
    ROE_U32 fileCreateTime;
    ROE_U8 fileNameLength;
    ROE_S8* fileName;
} ResponseFileInfo_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 dir;
    ROE_U8 type;
    ROE_U8 result;
} MoveControlResponse_t;

#pragma pack(pop)

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPERESPONSE_H_ */

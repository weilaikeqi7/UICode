/*
 * ipcMsgQue4UiSndRequest.h
 *
 *  Created on: 2025年8月4日
 *      Author: 55
 */

#ifndef ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UISNDREQUEST_H_
#define ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UISNDREQUEST_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include "ipcMsgQue4UiTypeRequest.h"
#include "rg26c_msgque.h"
#include "ui/core/roe_types.h"

/* 所有接口成功返回0（ROE_SUCCESS），失败返回非0值 */
ROE_S32 SendMsg4UiRegisterReq(ROE_S32 msgQueId, ROE_U8 registerType);
ROE_S32 SendMsg4UiModeAdjustReq(ROE_S32 msgQueId, ROE_U8 mode);
ROE_S32 SendMsg4UiZoomAdjustReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiDayNightAdjustReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiRecognitionSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiCameraBrightnessAdjustReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiInfraredBrightnessAdjustReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiCameraContrastAdjustReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiInfraredContrastAdjustReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiFogSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status);
ROE_S32 SendMsg4UiFogIntensityAdjustReq(ROE_S32 msgQueId, ROE_U8 intensity);
ROE_S32 SendMsg4UiCompassSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status);
ROE_S32 SendMsg4UiCompassStartCalibrationReq(ROE_S32 msgQueId, RequestCompassStartCali_st* compassStartCali);
ROE_S32 SendMsg4UiCompassStopCalibrationReq(ROE_S32 msgQueId, ROE_U8 ifsave);
ROE_S32 SendMsg4UiReqSetMagneticDeclination(ROE_S32 msgQueId, ROE_FLOAT angle);
ROE_S32 SendMsg4UiCompassSaveCfgReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiGnssSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status);
ROE_S32 SendMsg4UiGnssSystemAdjustReq(ROE_S32 msgQueId, ROE_U8 system);
ROE_S32 SendMsg4UiCoordinateSystemAdjustReq(ROE_S32 msgQueId, ROE_U8 system);
ROE_S32 SendMsg4UiResetReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiFormatReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiWifiSwitchReq(ROE_S32 msgQueId, ROE_U8 status);
ROE_S32 SendMsg4UiWifiInfoReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiAppVersionReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiPseudocolorAdjustReq(ROE_S32 msgQueId, ROE_U8 mode);
//获取媒体文件列表的秒应为-1
ROE_S32 SendMsg4UiGainMediaListReq(ROE_S32 msgQueId, RequestFileList_st* timeInfo);
//ROE_S32 SendMsg4UiMediaListPageTurnReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiMediaFileDelReq(ROE_S32 msgQueId, ROE_S8* filename);
ROE_S32 SendMsg4UiMediaFilePlayReq(ROE_S32 msgQueId, ROE_S8* filename);
ROE_S32 SendMsg4UiNextOrPriorMediaFilePlayReq(ROE_S32 msgQueId, ROE_U8 direction);
ROE_S32 SendMsg4UiMediaFilePlayExitReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiRangeSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status);
ROE_S32 SendMsg4UiRangeFrequencyAdjustReq(ROE_S32 msgQueId, ROE_U8 frequency);
ROE_S32 SendMsg4UiRangeTimeSetAdjustReq(ROE_S32 msgQueId, ROE_U8 timeSet);
ROE_S32 SendMsg4UiPipSwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status);
ROE_S32 SendMsg4UiExtendDisplaySwitchAdjustReq(ROE_S32 msgQueId, ROE_U8 status);
ROE_S32 SendMsg4UiBrightnessOledAdjustReq(ROE_S32 msgQueId, ROE_U8 brightness);
ROE_S32 SendMsg4UiContrastOledAdjustReq(ROE_S32 msgQueId, ROE_U8 contrast);
ROE_S32 SendMsg4UiMenuExitReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiSetSystemTimeReq(ROE_S32 msgQueId, TimeInfo_st* timeInfo);
ROE_S32 SendMsg4UiShutdownReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiDialogBoxExitReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiPlayBackExitReq(ROE_S32 msgQueId);
ROE_S32 SendMsg4UiHolderRunStatusReq(ROE_S32 msgQueId, RequestHolderRunStatus_st* requestHolderRunStatus);
ROE_S32 SendMsg4UiHolderRunSpeedReq(ROE_S32 msgQueId, RequestHolderRunSpeed_st* requestHolderSpeedStatus);
ROE_S32 SendMsg4UiRequestThresholdReq(ROE_S32 msgQueId, RequestThreshold_st* requestThreshold);
ROE_S32 SendMsg4UiRequestTypeReq(ROE_S32 msgQueId, RequestType_st* requestType);
ROE_S32 SendMsg4UiRequestLanguageReq(ROE_S32 msgQueId, RequestType_st* requestType);
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* ROEAPP_RG26A_IPCMSGQUE4UI_UI_IPCMSGQUE4UISNDREQUEST_H_ */

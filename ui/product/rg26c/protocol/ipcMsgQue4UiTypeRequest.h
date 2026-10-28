/*
 * ipcMsgQue4UiTypeRequest.h
 *
 *  Created on: 2025年8月4日
 *      Author: 55
 */

#ifndef ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPEREQUEST_H_
#define ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPEREQUEST_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include "ipcMsgQue4UiTypeCommon.h"

#pragma pack(push, 1)
typedef struct
{
	ROE_S16                     year;
	ROE_S8                      month;
	ROE_S8                      day;
	ROE_S8                      hour;
	ROE_S8                      minute;
	ROE_S8                      second;
} TimeInfo_st;

typedef struct
{
    TimeInfo_st timeInfo;
    ROE_U32 fileNo;
    ROE_U8 fileNum;
    ROE_S8 reqFileType; //-1:全部 0:照片 1:视频 2:音频
} RequestFileList_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              regType;
} RequestRegister_st;

typedef MsgQueHeader4Ui_st RequestExitMenu_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	TimeInfo_st                         timeInfo;
} RequestGainMediaFileList_st, RequestSetSystemTime_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              mode;
} RequestMode_st, RequestPseudocolorAdjust_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              ratio;
} RequestCameraZoom_st , RequestInfraredZoom_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              dayNight;
}RequestDayNightAdjust_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              switchInfo;
} RequestSwitch_st;

typedef RequestSwitch_st RequestRecognitionSwitchAdjust_st;
typedef RequestSwitch_st RequestFogSwitchAdjust_st;
typedef RequestSwitch_st RequestCompassSwicthAdjust_st;
typedef RequestSwitch_st RequestGnssSwicthAdjust_st;
typedef RequestSwitch_st RequestRangeSwicthAdjust_st;
typedef RequestSwitch_st RequestWifiSwitchAdjust_st;
typedef RequestSwitch_st RequestPipSwicthAdjust_st;
typedef RequestSwitch_st RequestExtendDisplaySwitchAdjust_st;


typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              brightness;
}RequestBrightness_st;

typedef RequestBrightness_st RequestCameraBrightness_st;
typedef RequestBrightness_st RequestInfraredBrightness_st;
typedef RequestBrightness_st RequestOledBrightness_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              contrast;
}RequestContrast_st;

typedef RequestContrast_st RequestCameraContrast_st;
typedef RequestContrast_st RequestInfraredContrast_st;
typedef RequestContrast_st RequestOledContrast_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              intensity;
} RequestFogIntensityAdjust_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              system;
} RequestSystem_st;

typedef RequestSystem_st RequestGnssSystemAdjust_st;
typedef RequestSystem_st RequestCoordinateSystemAdjust_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              direction;
} RequestMediaFileListTurnPage_st, RequestPlayPriorNextMediaFile_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_U8                              frequency;
} RequestRangeFrequency_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_S8                              timeSet;
} RequestRangeTimeSetAdjust_st;

typedef struct
{
	MsgQueHeader4Ui_st                  head;
	ROE_FLOAT                           magneticDeclination;
} RequestCompassSetMagneticDeclination_st;

typedef struct
{
    MsgQueHeader4Ui_st                  head;
    ROE_U8                              dir;
    ROE_U8                              type;
} RequestHolderRunStatus_st;

typedef struct
{
    MsgQueHeader4Ui_st                  head;
    ROE_U8                              dir;
    ROE_U8                              speed;
} RequestHolderRunSpeed_st;

typedef struct {
    MsgQueHeader4Ui_st                  head;
    ROE_U32                             threshold;
} RequestThreshold_st;

typedef struct {
    MsgQueHeader4Ui_st                  head;
    ROE_U8                              type;
}RequestType_st;

typedef struct {
    MsgQueHeader4Ui_st                  head;
    ROE_U8                              method;
    ROE_S16                             number;
}RequestCompassStartCali_st;

typedef MsgQueHeader4Ui_st RequestCompassStartCalibration_st;

typedef MsgQueHeader4Ui_st RequestCompassStopCalibration_st;

typedef MsgQueHeader4Ui_st RequestCompassSaveConfig_st;

typedef MsgQueHeader4Ui_st RequestReset_st;

typedef MsgQueHeader4Ui_st RequestFormat_st;

typedef MsgQueHeader4Ui_st RequestWifiInfo_st;

typedef MsgQueHeader4Ui_st RequestAppversion_st;

typedef MsgQueHeader4Ui_st RequestExitPlayMediaFile_st;

typedef MsgQueHeader4Ui_st RequestDelMediaFile_st;

typedef MsgQueHeader4Ui_st RequestPlayMediaFile_st;
#pragma pack(pop)

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPEREQUEST_H_ */

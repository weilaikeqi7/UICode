/*
 * ipcMsgQue4UiTypeNotify.h
 *
 *  Created on: 2025年8月4日
 *      Author: 55
 */

#ifndef ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPENOTIFY_H_
#define ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPENOTIFY_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include "ipcMsgQue4UiTypeCommon.h"

#pragma pack(push, 1)

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_FLOAT magneticDeclination;
} NotifyMagneticDeclination_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 modeStatus;
} NotifyMode_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    SelfTestInfo_st selfTestData;
} NotifySelTest_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    CompassData_st compassData;
} NotifyCompass_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    GnssCompletedData_st gnssData;
} NotifyGnss_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    RangeCompletedData_st rangeData;
} NotifyRange_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    VccVolData_st vccVolData;
} NotifyVccVol_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U16 countDownTime;
} NotifyRangeCountDown_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 snapStatus;
} NotifySnap_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_S32 countUpTime;
} NotifyRecord_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_FLOAT curRatio;
    ROE_U8 accuracy;
} NotifyZoom_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    CalibrationInfo_st calibrationInfo;
} NotifyCalibrationInfo_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 dialogBoxStatus;
    ROE_U8 dialogBoxItem;
} NotifyDialogBox_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 menuStatus;
    ROE_U8 menuItem;
} NotifyMenu_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ButtonEvent_st event;
} NotifyButton_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ReticleSizeAndPos_st sizeAndPos[UI_RETICLE_NUM];
} NotifyReticle_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 rangeStatus;
} NotifyRangeStatus_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 modeStatus;
} NotifyModeStatus_st;

typedef MsgQueHeader4Ui_st NotifyPath_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_FLOAT angle;
} NotifyHolderAngle_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 runStatus;
} NotifyHolderRun_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 cameraViNum;
    ROE_U8 lowLigthViNum;
    ROE_U8 infraredViNum;
    ROE_U8 remoteViNum;
    ROE_U8 fusionStatus;

    ROE_U8 mainDisplayNum;
    ROE_U8 extendDisplayNum;
    ROE_U8 remoteDisplayNum;

    ROE_U8 audioInputNum;
    ROE_U8 audioOutputNum;

    ROE_U8 usbNum;
    ROE_U8 wifiNum;
    ROE_U8 bleNum;
    ROE_U8 sleNum;

    ROE_U8 compassNum;
    ROE_U8 gns;
    ROE_U8 rangeFinderNum;
    ROE_U8 holder;
} NotifyPeripherals_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U32 badPoint_min;
    ROE_U32 badPoint_max;
    ROE_U32 badPoint;
} NotifyBadPointTh_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U32 badPoint_num;
} NotifyBadPointNum_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 gps_index;
    ROE_U8 language;
    ROE_U8 hotTrackSwitch;
    ROE_U8 targetRecognitionSwitch;
} NotifyGpsIndex_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 type;
    ROE_U8 No;
    ROE_U8 bty;
} NotifyBtyInfo_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 dir;
    ROE_U8 status;
} NotifyGimbal_st;

typedef struct {
    MsgQueHeader4Ui_st head;
    ROE_U8 status;
} NotifyOLedIInfo_st;

#pragma pack(pop)

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* ROEAPP_RG26A_IPCMSGQUE4UI_IPCMSGQUE4UITYPENOTIFY_H_ */

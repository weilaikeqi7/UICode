/*
 * 【协议层｜编译期护栏】不参与运行链路，专防"结构体布局漂移"：
 * wire 结构体是直接 memcpy/强转收发的，任何字段增删、类型改宽、
 * 编译器填充变化都会造成与对端固件的字节流错位——本文件把协议文档
 * 规定的每条报文字节数固化为静态断言，让这类错误在编译期爆炸而非
 * 运行时错位解析。下方魔数全部来自 9341 协议文档，不得"顺手修正"。
 *
 * 覆盖范围：18B 帧头、40 条通知、63 条有载荷请求、95 条响应；
 * 变长结构体（柔性数组结尾）只断言其定长头尺寸。
 * 由 codec/validator.c 与单测包含校验，任何构建路径都会触发检查。
 */
#ifndef UI_IPC_PROTOCOL_STATIC_ASSERTS_H
#define UI_IPC_PROTOCOL_STATIC_ASSERTS_H

/* 无循环包含：仅由 codec/validator.c 与单测包含校验。 */
#include "ui/ipc/protocol/message.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_requests.h"
#include "ui/ipc/protocol/wire_responses.h"

/* C11 _Static_assert 与 C++ static_assert 双兼容包装（单测可能以 C++ 编译）。 */
#if defined(__cplusplus)
#define UI_IPC_STATIC_ASSERT(expr, msg) static_assert((expr), msg)
#else
#define UI_IPC_STATIC_ASSERT(expr, msg) _Static_assert((expr), msg)
#endif

/* 基础头与满页容量 */
UI_IPC_STATIC_ASSERT(sizeof(UiIpcTimestamp) == 16, "UiIpcTimestamp size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiIpcMessageHeader) == 18, "UiIpcMessageHeader size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiMediaFileInfo) == 18, "UiMediaFileInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiReticleEntry) == 18, "UiReticleEntry size drift");
/* 满页媒体列表必须装得进 636B 数据区——这是 MAX_ROE_IPC_DATA_LENGTH
 * 取值的依据，改动分页大小/文件名上限时此断言会先报错。 */
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetMediaFileList) +
                         (ROE_SIZE)UI_MAX_MEDIA_FILE_NUM_ONE_PAGE *
                             (sizeof(UiMediaFileInfo) + (ROE_SIZE)UI_MAX_MEDIA_FILE_NAME_LENGTH) <=
                         (ROE_SIZE)MAX_ROE_IPC_DATA_LENGTH,
                     "full media list page exceeds MAX_ROE_IPC_DATA_LENGTH");

/* 40 条通知载荷 */
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationAuxiliaryLighting) == 20, "AuxiliaryLighting size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationCaptureStatus) == 19, "CaptureStatus size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationCompassCalibrationScore) == 27, "CompassCalibrationScore size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationCompassData) == 30, "CompassData size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationDeviceAbility) == 36, "DeviceAbility size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationDeviceInitConfig) == 22, "DeviceInitConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationDeviceStatus) == 21, "DeviceStatus size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationDialogBoxDisplay) == 20, "DialogBoxDisplay size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationGnssData) == 49, "GnssData size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationInfraredBadPixelCount) == 22, "InfraredBadPixelCount size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationInfraredBadPixelThreshold) == 30, "InfraredBadPixelThreshold size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationInfraredHotPixelRepairCorrection) == 22, "HotPixelRepairCorrection size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationInfraredPseudoColorMode) == 19, "InfraredPseudoColorMode size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationInitialMagneticDeclination) == 22, "InitialMagneticDeclination size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationKeyEventInfo) == 21, "KeyEventInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationMainDisplayStatus) == 19, "MainDisplayStatus size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationMainMenuOperate) == 20, "MainMenuOperate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationMediaFilePlayOperate) == 19, "MediaFilePlayOperate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationObserveMode) == 20, "ObserveMode size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationOsdShowSwitch) == 20, "OsdShowSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationPanTiltHorizontalAngle) == 22, "PanTiltHorizontalAngle size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationPanTiltHorizontalRunningStatus) == 19, "PanTiltHorizontalRunningStatus size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationPanTiltOperateInfo) == 20, "PanTiltOperateInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationPanTiltVerticalAngle) == 22, "PanTiltVerticalAngle size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationPanTiltVerticalRunningStatus) == 19, "PanTiltVerticalRunningStatus size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationPeripheralBatteryInfo) == 21, "PeripheralBatteryInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationPeripheralRealTimeInfo) == 25, "PeripheralRealTimeInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationPeripheralSelfTestInfo) == 27, "PeripheralSelfTestInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationRangeCountdown) == 20, "RangeCountdown size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationRangeData) == 86, "RangeData size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationRangeFinderStatus) == 19, "RangeFinderStatus size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationRecordStatus) == 22, "RecordStatus size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationResourcePathInfo) == 18, "ResourcePathInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationReticleInfoUpdate) == 19, "ReticleInfoUpdate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationReticleOverallInfo) == 30, "ReticleOverallInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationVideoInputDeviceStatus) == 20, "VideoInputDeviceStatus size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationVideoOutputFreezing) == 19, "VideoOutputFreezing size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationVideoOutputMirrorFlip) == 20, "VideoOutputMirrorFlip size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationVideoOutputRotating) == 20, "VideoOutputRotating size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiNotificationVideoZoomInfo) == 23, "VideoZoomInfo size drift");

/* 63 条有载荷请求（含 2 条变长定长头及修正后的 1B PlayAdjacentMediaFile） */
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustBluetoothSwitch) == 1, "AdjustBluetoothSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustCameraBrightness) == 1, "AdjustCameraBrightness size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustCameraContrast) == 1, "AdjustCameraContrast size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustCameraExposure) == 8, "AdjustCameraExposure size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustCameraHue) == 1, "AdjustCameraHue size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustCameraImageEnhance) == 2, "AdjustCameraImageEnhance size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustCameraSaturation) == 1, "AdjustCameraSaturation size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustCompassSwitch) == 1, "AdjustCompassSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustCoordinateSystem) == 1, "AdjustCoordinateSystem size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustDayNight) == 1, "AdjustDayNight size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustExtendDisplaySwitch) == 1, "AdjustExtendDisplaySwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustFogIntensity) == 1, "AdjustFogIntensity size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustFogSwitch) == 1, "AdjustFogSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustGnssSwitch) == 1, "AdjustGnssSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustGnssSystem) == 1, "AdjustGnssSystem size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustInfraredBrightness) == 1, "AdjustInfraredBrightness size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustInfraredContrast) == 1, "AdjustInfraredContrast size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustInfraredPseudoColor) == 1, "AdjustInfraredPseudoColor size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustMainDisplayBrightness) == 1, "AdjustMainDisplayBrightness size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustMainDisplayContrast) == 1, "AdjustMainDisplayContrast size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustPipSwitch) == 1, "AdjustPipSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustRangeDuration) == 1, "AdjustRangeDuration size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustRangeFrequency) == 1, "AdjustRangeFrequency size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustRecognitionSwitch) == 1, "AdjustRecognitionSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustStarFlashSwitch) == 1, "AdjustStarFlashSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustVideoZoom) == 1, "AdjustVideoZoom size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestAdjustWifiSwitch) == 1, "AdjustWifiSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestDeleteMediaFile) == 1, "DeleteMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestFreezeVideoInput) == 1, "FreezeVideoInput size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestGetMediaFileList) == 13, "GetMediaFileList size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestInfraredBadPixelOperate) == 1, "InfraredBadPixelOperate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestInfraredEnhanceImage) == 1, "InfraredEnhanceImage size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestInfraredHotPixelRepair) == 1, "InfraredHotPixelRepair size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestInfraredHotspotTrackingSwitch) == 1, "InfraredHotspotTrackingSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestInfraredManualRemoveBadPixel) == 4, "InfraredManualRemoveBadPixel size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestInfraredScenarioMode) == 1, "InfraredScenarioMode size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestInfraredSdNuc) == 1, "InfraredSdNuc size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestInfraredSetBadPixelThreshold) == 4, "InfraredSetBadPixelThreshold size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestPanTiltMoveControl) == 2, "PanTiltMoveControl size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestPanTiltSpeedControl) == 2, "PanTiltSpeedControl size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestPlayAdjacentMediaFile) == 1, "PlayAdjacentMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestPlayMediaFile) == 1, "PlayMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestRangeFinderOperate) == 2, "RangeFinderOperate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestRecordMediaFile) == 1, "RecordMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestRegister) == 1, "Register size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestSaveLanguageConfig) == 1, "SaveLanguageConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestSetCompassDeclination) == 4, "SetCompassDeclination size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestSetReticleCommonConfig) == 5, "SetReticleCommonConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestSetSystemTime) == 7, "SetSystemTime size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestSetUserCommonConfig) == 8, "SetUserCommonConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestSetUserMediaConfig) == 8, "SetUserMediaConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestStartCompassCalibration) == 3, "StartCompassCalibration size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestStopCompassCalibration) == 1, "StopCompassCalibration size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestSwitchMainObserveMode) == 1, "SwitchMainObserveMode size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestSwitchPipObserveMode) == 1, "SwitchPipObserveMode size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestWeaponMarkConfigOperate) == 3, "WeaponMarkConfigOperate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestWeaponOperateShootDistance) == 7, "WeaponOperateShootDistance size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestWeaponSetDefaultShootDistance) == 3, "WeaponSetDefaultShootDistance size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestWeaponSetReticleBrightness) == 1, "WeaponSetReticleBrightness size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestWeaponSetReticleColor) == 3, "WeaponSetReticleColor size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestWeaponSetReticleStyle) == 3, "WeaponSetReticleStyle size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestWeaponSetShootPosition) == 4, "WeaponSetShootPosition size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiRequestWeaponSetShootZero) == 4, "WeaponSetShootZero size drift");

/* 95 条响应载荷 */
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustBluetoothSwitch) == 19, "Resp AdjustBluetoothSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustCameraBrightness) == 19, "Resp AdjustCameraBrightness size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustCameraContrast) == 19, "Resp AdjustCameraContrast size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustCameraExposure) == 19, "Resp AdjustCameraExposure size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustCameraHue) == 19, "Resp AdjustCameraHue size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustCameraImageEnhance) == 19, "Resp AdjustCameraImageEnhance size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustCameraSaturation) == 19, "Resp AdjustCameraSaturation size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustCompassSwitch) == 19, "Resp AdjustCompassSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustCoordinateSystem) == 19, "Resp AdjustCoordinateSystem size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustDayNight) == 19, "Resp AdjustDayNight size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustExtendDisplaySwitch) == 19, "Resp AdjustExtendDisplaySwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustFogIntensity) == 19, "Resp AdjustFogIntensity size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustFogSwitch) == 19, "Resp AdjustFogSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustGnssSwitch) == 19, "Resp AdjustGnssSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustGnssSystem) == 19, "Resp AdjustGnssSystem size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustInfraredBrightness) == 19, "Resp AdjustInfraredBrightness size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustInfraredContrast) == 19, "Resp AdjustInfraredContrast size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustInfraredPseudoColor) == 19, "Resp AdjustInfraredPseudoColor size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustMainDisplayBrightness) == 19, "Resp AdjustMainDisplayBrightness size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustMainDisplayContrast) == 19, "Resp AdjustMainDisplayContrast size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustPipSwitch) == 19, "Resp AdjustPipSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustRangeDuration) == 19, "Resp AdjustRangeDuration size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustRangeFrequency) == 19, "Resp AdjustRangeFrequency size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustRecognitionSwitch) == 19, "Resp AdjustRecognitionSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustStarFlashSwitch) == 19, "Resp AdjustStarFlashSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustVideoZoom) == 19, "Resp AdjustVideoZoom size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseAdjustWifiSwitch) == 19, "Resp AdjustWifiSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseCaptureMediaFile) == 19, "Resp CaptureMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseDeleteMediaFile) == 19, "Resp DeleteMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseExitDialogBox) == 19, "Resp ExitDialogBox size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseExitMenu) == 19, "Resp ExitMenu size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseExitPlaybackList) == 19, "Resp ExitPlaybackList size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseFormatDisk) == 19, "Resp FormatDisk size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseFreezeVideoInput) == 19, "Resp FreezeVideoInput size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetAppVersion) == 20, "Resp GetAppVersion size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetAudioParameters) == 19, "Resp GetAudioParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetCameraExposureInfo) == 39, "Resp GetCameraExposureInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetMediaFileList) == 24, "Resp GetMediaFileList size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralCameraModuleParameters) == 19, "Resp GetPeripheralCameraModuleParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralCompassParameters) == 22, "Resp GetPeripheralCompassParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralGnssParameters) == 19, "Resp GetPeripheralGnssParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralInfraredModuleParameters) == 25, "Resp GetPeripheralInfraredModuleParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralLowLightModuleParameters) == 19, "Resp GetPeripheralLowLightModuleParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralNetworkParameters) == 19, "Resp GetPeripheralNetworkParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralPanTiltParameters) == 19, "Resp GetPeripheralPanTiltParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralRangeFinderParameters) == 19, "Resp GetPeripheralRangeFinderParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralRemoteVideoModuleParameters) == 19, "Resp GetPeripheralRemoteVideoModuleParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetPeripheralUsbParameters) == 19, "Resp GetPeripheralUsbParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetUserCommonConfig) == 26, "Resp GetUserCommonConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetUserMediaConfig) == 26, "Resp GetUserMediaConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetVideoInputCameraParameters) == 27, "Resp GetVideoInputCameraParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetVideoInputInfraredParameters) == 21, "Resp GetVideoInputInfraredParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetVideoInputLowLightParameters) == 19, "Resp GetVideoInputLowLightParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetVideoInputParameters) == 19, "Resp GetVideoInputParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetVideoInputRemoteParameters) == 20, "Resp GetVideoInputRemoteParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetVideoOutputParameters) == 19, "Resp GetVideoOutputParameters size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseGetWifiInfo) == 19, "Resp GetWifiInfo size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseInfraredBadPixelOperate) == 20, "Resp InfraredBadPixelOperate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseInfraredEnhanceImage) == 19, "Resp InfraredEnhanceImage size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseInfraredHotPixelRepair) == 20, "Resp InfraredHotPixelRepair size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseInfraredHotspotTrackingSwitch) == 19, "Resp InfraredHotspotTrackingSwitch size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseInfraredManualRemoveBadPixel) == 19, "Resp InfraredManualRemoveBadPixel size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseInfraredScenarioMode) == 19, "Resp InfraredScenarioMode size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseInfraredSdNuc) == 19, "Resp InfraredSdNuc size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseInfraredSetBadPixelThreshold) == 19, "Resp InfraredSetBadPixelThreshold size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponsePanTiltMoveControl) == 21, "Resp PanTiltMoveControl size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponsePanTiltSpeedControl) == 21, "Resp PanTiltSpeedControl size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponsePlayAdjacentMediaFile) == 19, "Resp PlayAdjacentMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponsePlayMediaFile) == 19, "Resp PlayMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseRangeFinderOperate) == 19, "Resp RangeFinderOperate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseRecordMediaFile) == 20, "Resp RecordMediaFile size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseRegister) == 19, "Resp Register size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseRestoreFactory) == 19, "Resp RestoreFactory size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSaveCompassConfig) == 19, "Resp SaveCompassConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSaveLanguageConfig) == 19, "Resp SaveLanguageConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSetCompassDeclination) == 19, "Resp SetCompassDeclination size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSetReticleCommonConfig) == 23, "Resp SetReticleCommonConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSetSystemTime) == 19, "Resp SetSystemTime size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSetUserCommonConfig) == 26, "Resp SetUserCommonConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSetUserMediaConfig) == 26, "Resp SetUserMediaConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseShutdown) == 19, "Resp Shutdown size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseStartCompassCalibration) == 19, "Resp StartCompassCalibration size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseStopCompassCalibration) == 19, "Resp StopCompassCalibration size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseStopMediaFilePlay) == 19, "Resp StopMediaFilePlay size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSwitchMainObserveMode) == 19, "Resp SwitchMainObserveMode size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseSwitchPipObserveMode) == 19, "Resp SwitchPipObserveMode size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponMarkConfigOperate) == 66, "Resp WeaponMarkConfigOperate size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponOperateShootDistance) == 74, "Resp WeaponOperateShootDistance size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponSaveConfig) == 19, "Resp WeaponSaveConfig size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponSetDefaultShootDistance) == 32, "Resp WeaponSetDefaultShootDistance size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponSetReticleBrightness) == 19, "Resp WeaponSetReticleBrightness size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponSetReticleColor) == 22, "Resp WeaponSetReticleColor size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponSetReticleStyle) == 22, "Resp WeaponSetReticleStyle size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponSetShootPosition) == 32, "Resp WeaponSetShootPosition size drift");
UI_IPC_STATIC_ASSERT(sizeof(UiResponseWeaponSetShootZero) == 32, "Resp WeaponSetShootZero size drift");

#endif /* UI_IPC_PROTOCOL_STATIC_ASSERTS_H */

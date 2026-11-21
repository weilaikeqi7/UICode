#ifndef UI_IPC_PROTOCOL_STATIC_ASSERTS_H
#define UI_IPC_PROTOCOL_STATIC_ASSERTS_H

/* 协议结构体尺寸护栏：断言值 = 现状 sizeof（pack(1)，与平台无关），
 * 由 tools/tests/ipc_frame/size_assert_test.c 实测生成。
 * 改动任何协议结构体字段都会在此编译失败——这是有意的：
 * 线上报文布局变更必须先对照《9341平台进程间通信协议》评审，再同步更新断言。
 * 本头被三个 types 头在 pack(pop) 后包含；include guard 保证重入安全。 */

#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/protocol/notification_types.h"
#include "ui/ipc/protocol/response_types.h"
#include "ui/ipc/protocol/request_types.h"


/* 基础类型 */
_Static_assert(sizeof(UiMediaFileInfo) == 18, "UiMediaFileInfo size drift"); /* 柔性数组：断言的是定长头 */

/* 通知载荷 */
_Static_assert(sizeof(UiNotificationAuxiliaryLighting) == 20, "UiNotificationAuxiliaryLighting size drift");
_Static_assert(sizeof(UiNotificationCaptureStatus) == 19, "UiNotificationCaptureStatus size drift");
_Static_assert(sizeof(UiNotificationCompassCalibrationScore) == 27, "UiNotificationCompassCalibrationScore size drift");
_Static_assert(sizeof(UiNotificationCompassData) == 30, "UiNotificationCompassData size drift");
_Static_assert(sizeof(UiNotificationDeviceAbility) == 36, "UiNotificationDeviceAbility size drift");
_Static_assert(sizeof(UiNotificationDeviceInitConfig) == 22, "UiNotificationDeviceInitConfig size drift");
_Static_assert(sizeof(UiNotificationDeviceStatus) == 21, "UiNotificationDeviceStatus size drift");
_Static_assert(sizeof(UiNotificationDialogBoxDisplay) == 20, "UiNotificationDialogBoxDisplay size drift");
_Static_assert(sizeof(UiNotificationGnssData) == 49, "UiNotificationGnssData size drift");
_Static_assert(sizeof(UiNotificationInfraredBadPixelCount) == 22, "UiNotificationInfraredBadPixelCount size drift");
_Static_assert(sizeof(UiNotificationInfraredBadPixelThreshold) == 30, "UiNotificationInfraredBadPixelThreshold size drift");
_Static_assert(sizeof(UiNotificationInfraredHotPixelRepairCorrection) == 22, "UiNotificationInfraredHotPixelRepairCorrection size drift");
_Static_assert(sizeof(UiNotificationInfraredPseudoColorMode) == 19, "UiNotificationInfraredPseudoColorMode size drift");
_Static_assert(sizeof(UiNotificationInitialMagneticDeclination) == 22, "UiNotificationInitialMagneticDeclination size drift");
_Static_assert(sizeof(UiNotificationKeyEventInfo) == 21, "UiNotificationKeyEventInfo size drift");
_Static_assert(sizeof(UiNotificationMainDisplayStatus) == 19, "UiNotificationMainDisplayStatus size drift");
_Static_assert(sizeof(UiNotificationMainMenuOperate) == 20, "UiNotificationMainMenuOperate size drift");
_Static_assert(sizeof(UiNotificationMediaFilePlayOperate) == 19, "UiNotificationMediaFilePlayOperate size drift");
_Static_assert(sizeof(UiNotificationObserveMode) == 20, "UiNotificationObserveMode size drift");
_Static_assert(sizeof(UiNotificationOsdShowSwitch) == 20, "UiNotificationOsdShowSwitch size drift");
_Static_assert(sizeof(UiNotificationPanTiltHorizontalAngle) == 22, "UiNotificationPanTiltHorizontalAngle size drift");
_Static_assert(sizeof(UiNotificationPanTiltHorizontalRunningStatus) == 19, "UiNotificationPanTiltHorizontalRunningStatus size drift");
_Static_assert(sizeof(UiNotificationPanTiltOperateInfo) == 20, "UiNotificationPanTiltOperateInfo size drift");
_Static_assert(sizeof(UiNotificationPanTiltVerticalAngle) == 22, "UiNotificationPanTiltVerticalAngle size drift");
_Static_assert(sizeof(UiNotificationPanTiltVerticalRunningStatus) == 19, "UiNotificationPanTiltVerticalRunningStatus size drift");
_Static_assert(sizeof(UiNotificationPeripheralBatteryInfo) == 21, "UiNotificationPeripheralBatteryInfo size drift");
_Static_assert(sizeof(UiNotificationPeripheralRealTimeInfo) == 25, "UiNotificationPeripheralRealTimeInfo size drift");
_Static_assert(sizeof(UiNotificationPeripheralSelfTestInfo) == 27, "UiNotificationPeripheralSelfTestInfo size drift");
_Static_assert(sizeof(UiNotificationRangeCountdown) == 20, "UiNotificationRangeCountdown size drift");
_Static_assert(sizeof(UiNotificationRangeData) == 86, "UiNotificationRangeData size drift");
_Static_assert(sizeof(UiNotificationRangeFinderStatus) == 19, "UiNotificationRangeFinderStatus size drift");
_Static_assert(sizeof(UiNotificationRecordStatus) == 22, "UiNotificationRecordStatus size drift");
_Static_assert(sizeof(UiNotificationResourcePathInfo) == 18, "UiNotificationResourcePathInfo size drift"); /* 柔性数组：断言的是定长头 */
_Static_assert(sizeof(UiNotificationReticleInfoUpdate) == 19, "UiNotificationReticleInfoUpdate size drift"); /* 柔性数组：断言的是定长头 */
_Static_assert(sizeof(UiNotificationReticleOverallInfo) == 30, "UiNotificationReticleOverallInfo size drift"); /* 柔性数组：断言的是定长头 */
_Static_assert(sizeof(UiNotificationVideoInputDeviceStatus) == 20, "UiNotificationVideoInputDeviceStatus size drift");
_Static_assert(sizeof(UiNotificationVideoOutputFreezing) == 19, "UiNotificationVideoOutputFreezing size drift");
_Static_assert(sizeof(UiNotificationVideoOutputMirrorFlip) == 20, "UiNotificationVideoOutputMirrorFlip size drift");
_Static_assert(sizeof(UiNotificationVideoOutputRotating) == 20, "UiNotificationVideoOutputRotating size drift");
_Static_assert(sizeof(UiNotificationVideoZoomInfo) == 23, "UiNotificationVideoZoomInfo size drift");

/* 请求载荷 */
_Static_assert(sizeof(UiRequestAdjustBluetoothSwitch) == 1, "UiRequestAdjustBluetoothSwitch size drift");
_Static_assert(sizeof(UiRequestAdjustCameraBrightness) == 1, "UiRequestAdjustCameraBrightness size drift");
_Static_assert(sizeof(UiRequestAdjustCameraContrast) == 1, "UiRequestAdjustCameraContrast size drift");
_Static_assert(sizeof(UiRequestAdjustCameraExposure) == 8, "UiRequestAdjustCameraExposure size drift");
_Static_assert(sizeof(UiRequestAdjustCameraHue) == 1, "UiRequestAdjustCameraHue size drift");
_Static_assert(sizeof(UiRequestAdjustCameraSaturation) == 1, "UiRequestAdjustCameraSaturation size drift");
_Static_assert(sizeof(UiRequestAdjustCompassSwitch) == 1, "UiRequestAdjustCompassSwitch size drift");
_Static_assert(sizeof(UiRequestAdjustCoordinateSystem) == 1, "UiRequestAdjustCoordinateSystem size drift");
_Static_assert(sizeof(UiRequestAdjustDayNight) == 1, "UiRequestAdjustDayNight size drift");
_Static_assert(sizeof(UiRequestAdjustExtendDisplaySwitch) == 1, "UiRequestAdjustExtendDisplaySwitch size drift");
_Static_assert(sizeof(UiRequestAdjustFogIntensity) == 1, "UiRequestAdjustFogIntensity size drift");
_Static_assert(sizeof(UiRequestAdjustFogSwitch) == 1, "UiRequestAdjustFogSwitch size drift");
_Static_assert(sizeof(UiRequestAdjustGnssSwitch) == 1, "UiRequestAdjustGnssSwitch size drift");
_Static_assert(sizeof(UiRequestAdjustGnssSystem) == 1, "UiRequestAdjustGnssSystem size drift");
_Static_assert(sizeof(UiRequestAdjustInfraredBrightness) == 1, "UiRequestAdjustInfraredBrightness size drift");
_Static_assert(sizeof(UiRequestAdjustInfraredContrast) == 1, "UiRequestAdjustInfraredContrast size drift");
_Static_assert(sizeof(UiRequestAdjustInfraredPseudoColor) == 1, "UiRequestAdjustInfraredPseudoColor size drift");
_Static_assert(sizeof(UiRequestAdjustMainDisplayBrightness) == 1, "UiRequestAdjustMainDisplayBrightness size drift");
_Static_assert(sizeof(UiRequestAdjustMainDisplayContrast) == 1, "UiRequestAdjustMainDisplayContrast size drift");
_Static_assert(sizeof(UiRequestAdjustPipSwitch) == 1, "UiRequestAdjustPipSwitch size drift");
_Static_assert(sizeof(UiRequestAdjustRangeDuration) == 1, "UiRequestAdjustRangeDuration size drift");
_Static_assert(sizeof(UiRequestAdjustRangeFrequency) == 1, "UiRequestAdjustRangeFrequency size drift");
_Static_assert(sizeof(UiRequestAdjustRecognitionSwitch) == 1, "UiRequestAdjustRecognitionSwitch size drift");
_Static_assert(sizeof(UiRequestAdjustStarFlashSwitch) == 1, "UiRequestAdjustStarFlashSwitch size drift");
_Static_assert(sizeof(UiRequestAdjustVideoZoom) == 1, "UiRequestAdjustVideoZoom size drift");
_Static_assert(sizeof(UiRequestAdjustWifiSwitch) == 1, "UiRequestAdjustWifiSwitch size drift");
_Static_assert(sizeof(UiRequestCaptureMediaFile) == 0, "UiRequestCaptureMediaFile size drift");
_Static_assert(sizeof(UiRequestDeleteMediaFile) == 1, "UiRequestDeleteMediaFile size drift"); /* 柔性数组：断言的是定长头 */
_Static_assert(sizeof(UiRequestExitDialogBox) == 0, "UiRequestExitDialogBox size drift");
_Static_assert(sizeof(UiRequestExitMenu) == 0, "UiRequestExitMenu size drift");
_Static_assert(sizeof(UiRequestExitPlaybackList) == 0, "UiRequestExitPlaybackList size drift");
_Static_assert(sizeof(UiRequestFormatDisk) == 0, "UiRequestFormatDisk size drift");
_Static_assert(sizeof(UiRequestFreezeVideoInput) == 1, "UiRequestFreezeVideoInput size drift");
_Static_assert(sizeof(UiRequestGetAppVersion) == 0, "UiRequestGetAppVersion size drift");
_Static_assert(sizeof(UiRequestGetAudioParameters) == 0, "UiRequestGetAudioParameters size drift");
_Static_assert(sizeof(UiRequestGetMediaFileList) == 13, "UiRequestGetMediaFileList size drift");
_Static_assert(sizeof(UiRequestGetPeripheralCameraModuleParameters) == 0, "UiRequestGetPeripheralCameraModuleParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralCompassParameters) == 0, "UiRequestGetPeripheralCompassParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralGnssParameters) == 0, "UiRequestGetPeripheralGnssParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralInfraredModuleParameters) == 0, "UiRequestGetPeripheralInfraredModuleParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralLowLightModuleParameters) == 0, "UiRequestGetPeripheralLowLightModuleParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralNetworkParameters) == 0, "UiRequestGetPeripheralNetworkParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralPanTiltParameters) == 0, "UiRequestGetPeripheralPanTiltParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralRangeFinderParameters) == 0, "UiRequestGetPeripheralRangeFinderParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralRemoteVideoModuleParameters) == 0, "UiRequestGetPeripheralRemoteVideoModuleParameters size drift");
_Static_assert(sizeof(UiRequestGetPeripheralUsbParameters) == 0, "UiRequestGetPeripheralUsbParameters size drift");
_Static_assert(sizeof(UiRequestGetUserCommonConfig) == 0, "UiRequestGetUserCommonConfig size drift");
_Static_assert(sizeof(UiRequestGetUserMediaConfig) == 0, "UiRequestGetUserMediaConfig size drift");
_Static_assert(sizeof(UiRequestGetVideoInputCameraParameters) == 0, "UiRequestGetVideoInputCameraParameters size drift");
_Static_assert(sizeof(UiRequestGetVideoInputInfraredParameters) == 0, "UiRequestGetVideoInputInfraredParameters size drift");
_Static_assert(sizeof(UiRequestGetVideoInputLowLightParameters) == 0, "UiRequestGetVideoInputLowLightParameters size drift");
_Static_assert(sizeof(UiRequestGetVideoInputParameters) == 0, "UiRequestGetVideoInputParameters size drift");
_Static_assert(sizeof(UiRequestGetVideoInputRemoteParameters) == 0, "UiRequestGetVideoInputRemoteParameters size drift");
_Static_assert(sizeof(UiRequestGetVideoOutputParameters) == 0, "UiRequestGetVideoOutputParameters size drift");
_Static_assert(sizeof(UiRequestGetWifiInfo) == 0, "UiRequestGetWifiInfo size drift");
_Static_assert(sizeof(UiRequestInfraredBadPixelOperate) == 1, "UiRequestInfraredBadPixelOperate size drift");
_Static_assert(sizeof(UiRequestInfraredEnhanceImage) == 1, "UiRequestInfraredEnhanceImage size drift");
_Static_assert(sizeof(UiRequestInfraredHotPixelRepair) == 1, "UiRequestInfraredHotPixelRepair size drift");
_Static_assert(sizeof(UiRequestInfraredHotspotTrackingSwitch) == 1, "UiRequestInfraredHotspotTrackingSwitch size drift");
_Static_assert(sizeof(UiRequestInfraredManualRemoveBadPixel) == 4, "UiRequestInfraredManualRemoveBadPixel size drift");
_Static_assert(sizeof(UiRequestInfraredScenarioMode) == 1, "UiRequestInfraredScenarioMode size drift");
_Static_assert(sizeof(UiRequestInfraredSdNuc) == 1, "UiRequestInfraredSdNuc size drift");
_Static_assert(sizeof(UiRequestInfraredSetBadPixelThreshold) == 4, "UiRequestInfraredSetBadPixelThreshold size drift");
_Static_assert(sizeof(UiRequestPanTiltMoveControl) == 2, "UiRequestPanTiltMoveControl size drift");
_Static_assert(sizeof(UiRequestPanTiltSpeedControl) == 2, "UiRequestPanTiltSpeedControl size drift");
_Static_assert(sizeof(UiRequestPlayAdjacentMediaFile) == 0, "UiRequestPlayAdjacentMediaFile size drift");
_Static_assert(sizeof(UiRequestPlayMediaFile) == 1, "UiRequestPlayMediaFile size drift"); /* 柔性数组：断言的是定长头 */
_Static_assert(sizeof(UiRequestRangeFinderOperate) == 2, "UiRequestRangeFinderOperate size drift");
_Static_assert(sizeof(UiRequestRecordMediaFile) == 1, "UiRequestRecordMediaFile size drift");
_Static_assert(sizeof(UiRequestRegister) == 1, "UiRequestRegister size drift");
_Static_assert(sizeof(UiRequestRestoreFactory) == 0, "UiRequestRestoreFactory size drift");
_Static_assert(sizeof(UiRequestSaveCompassConfig) == 0, "UiRequestSaveCompassConfig size drift");
_Static_assert(sizeof(UiRequestSaveLanguageConfig) == 1, "UiRequestSaveLanguageConfig size drift");
_Static_assert(sizeof(UiRequestSetCompassDeclination) == 4, "UiRequestSetCompassDeclination size drift");
_Static_assert(sizeof(UiRequestSetReticleCommonConfig) == 5, "UiRequestSetReticleCommonConfig size drift");
_Static_assert(sizeof(UiRequestSetSystemTime) == 7, "UiRequestSetSystemTime size drift");
_Static_assert(sizeof(UiRequestSetUserCommonConfig) == 8, "UiRequestSetUserCommonConfig size drift");
_Static_assert(sizeof(UiRequestSetUserMediaConfig) == 8, "UiRequestSetUserMediaConfig size drift");
_Static_assert(sizeof(UiRequestShutdown) == 0, "UiRequestShutdown size drift");
_Static_assert(sizeof(UiRequestStartCompassCalibration) == 3, "UiRequestStartCompassCalibration size drift");
_Static_assert(sizeof(UiRequestStopCompassCalibration) == 1, "UiRequestStopCompassCalibration size drift");
_Static_assert(sizeof(UiRequestStopMediaFilePlay) == 0, "UiRequestStopMediaFilePlay size drift");
_Static_assert(sizeof(UiRequestSwitchMainObserveMode) == 1, "UiRequestSwitchMainObserveMode size drift");
_Static_assert(sizeof(UiRequestSwitchPipObserveMode) == 1, "UiRequestSwitchPipObserveMode size drift");
_Static_assert(sizeof(UiRequestWeaponMarkConfigOperate) == 3, "UiRequestWeaponMarkConfigOperate size drift");
_Static_assert(sizeof(UiRequestWeaponOperateShootDistance) == 7, "UiRequestWeaponOperateShootDistance size drift");
_Static_assert(sizeof(UiRequestWeaponSaveConfig) == 0, "UiRequestWeaponSaveConfig size drift");
_Static_assert(sizeof(UiRequestWeaponSetDefaultShootDistance) == 3, "UiRequestWeaponSetDefaultShootDistance size drift");
_Static_assert(sizeof(UiRequestWeaponSetReticleBrightness) == 1, "UiRequestWeaponSetReticleBrightness size drift");
_Static_assert(sizeof(UiRequestWeaponSetReticleColor) == 3, "UiRequestWeaponSetReticleColor size drift");
_Static_assert(sizeof(UiRequestWeaponSetReticleStyle) == 3, "UiRequestWeaponSetReticleStyle size drift");
_Static_assert(sizeof(UiRequestWeaponSetShootPosition) == 4, "UiRequestWeaponSetShootPosition size drift");
_Static_assert(sizeof(UiRequestWeaponSetShootZero) == 4, "UiRequestWeaponSetShootZero size drift");

/* 响应载荷 */
_Static_assert(sizeof(UiResponseAdjustBluetoothSwitch) == 19, "UiResponseAdjustBluetoothSwitch size drift");
_Static_assert(sizeof(UiResponseAdjustCameraBrightness) == 19, "UiResponseAdjustCameraBrightness size drift");
_Static_assert(sizeof(UiResponseAdjustCameraContrast) == 19, "UiResponseAdjustCameraContrast size drift");
_Static_assert(sizeof(UiResponseAdjustCameraExposure) == 19, "UiResponseAdjustCameraExposure size drift");
_Static_assert(sizeof(UiResponseAdjustCameraHue) == 19, "UiResponseAdjustCameraHue size drift");
_Static_assert(sizeof(UiResponseAdjustCameraSaturation) == 19, "UiResponseAdjustCameraSaturation size drift");
_Static_assert(sizeof(UiResponseAdjustCompassSwitch) == 19, "UiResponseAdjustCompassSwitch size drift");
_Static_assert(sizeof(UiResponseAdjustCoordinateSystem) == 19, "UiResponseAdjustCoordinateSystem size drift");
_Static_assert(sizeof(UiResponseAdjustDayNight) == 19, "UiResponseAdjustDayNight size drift");
_Static_assert(sizeof(UiResponseAdjustExtendDisplaySwitch) == 19, "UiResponseAdjustExtendDisplaySwitch size drift");
_Static_assert(sizeof(UiResponseAdjustFogIntensity) == 19, "UiResponseAdjustFogIntensity size drift");
_Static_assert(sizeof(UiResponseAdjustFogSwitch) == 19, "UiResponseAdjustFogSwitch size drift");
_Static_assert(sizeof(UiResponseAdjustGnssSwitch) == 19, "UiResponseAdjustGnssSwitch size drift");
_Static_assert(sizeof(UiResponseAdjustGnssSystem) == 19, "UiResponseAdjustGnssSystem size drift");
_Static_assert(sizeof(UiResponseAdjustInfraredBrightness) == 19, "UiResponseAdjustInfraredBrightness size drift");
_Static_assert(sizeof(UiResponseAdjustInfraredContrast) == 19, "UiResponseAdjustInfraredContrast size drift");
_Static_assert(sizeof(UiResponseAdjustInfraredPseudoColor) == 19, "UiResponseAdjustInfraredPseudoColor size drift");
_Static_assert(sizeof(UiResponseAdjustMainDisplayBrightness) == 19, "UiResponseAdjustMainDisplayBrightness size drift");
_Static_assert(sizeof(UiResponseAdjustMainDisplayContrast) == 19, "UiResponseAdjustMainDisplayContrast size drift");
_Static_assert(sizeof(UiResponseAdjustPipSwitch) == 19, "UiResponseAdjustPipSwitch size drift");
_Static_assert(sizeof(UiResponseAdjustRangeDuration) == 19, "UiResponseAdjustRangeDuration size drift");
_Static_assert(sizeof(UiResponseAdjustRangeFrequency) == 19, "UiResponseAdjustRangeFrequency size drift");
_Static_assert(sizeof(UiResponseAdjustRecognitionSwitch) == 19, "UiResponseAdjustRecognitionSwitch size drift");
_Static_assert(sizeof(UiResponseAdjustStarFlashSwitch) == 19, "UiResponseAdjustStarFlashSwitch size drift");
_Static_assert(sizeof(UiResponseAdjustVideoZoom) == 19, "UiResponseAdjustVideoZoom size drift");
_Static_assert(sizeof(UiResponseAdjustWifiSwitch) == 19, "UiResponseAdjustWifiSwitch size drift");
_Static_assert(sizeof(UiResponseCaptureMediaFile) == 19, "UiResponseCaptureMediaFile size drift");
_Static_assert(sizeof(UiResponseDeleteMediaFile) == 19, "UiResponseDeleteMediaFile size drift");
_Static_assert(sizeof(UiResponseExitDialogBox) == 19, "UiResponseExitDialogBox size drift");
_Static_assert(sizeof(UiResponseExitMenu) == 19, "UiResponseExitMenu size drift");
_Static_assert(sizeof(UiResponseExitPlaybackList) == 19, "UiResponseExitPlaybackList size drift");
_Static_assert(sizeof(UiResponseFormatDisk) == 19, "UiResponseFormatDisk size drift");
_Static_assert(sizeof(UiResponseFreezeVideoInput) == 19, "UiResponseFreezeVideoInput size drift");
_Static_assert(sizeof(UiResponseGetAppVersion) == 20, "UiResponseGetAppVersion size drift"); /* 柔性数组：断言的是定长头 */
_Static_assert(sizeof(UiResponseGetAudioParameters) == 19, "UiResponseGetAudioParameters size drift");
_Static_assert(sizeof(UiResponseGetMediaFileList) == 24, "UiResponseGetMediaFileList size drift"); /* 柔性数组：断言的是定长头 */
_Static_assert(sizeof(UiResponseGetPeripheralCameraModuleParameters) == 19, "UiResponseGetPeripheralCameraModuleParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralCompassParameters) == 22, "UiResponseGetPeripheralCompassParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralGnssParameters) == 19, "UiResponseGetPeripheralGnssParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralInfraredModuleParameters) == 25, "UiResponseGetPeripheralInfraredModuleParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralLowLightModuleParameters) == 19, "UiResponseGetPeripheralLowLightModuleParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralNetworkParameters) == 19, "UiResponseGetPeripheralNetworkParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralPanTiltParameters) == 19, "UiResponseGetPeripheralPanTiltParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralRangeFinderParameters) == 19, "UiResponseGetPeripheralRangeFinderParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralRemoteVideoModuleParameters) == 19, "UiResponseGetPeripheralRemoteVideoModuleParameters size drift");
_Static_assert(sizeof(UiResponseGetPeripheralUsbParameters) == 19, "UiResponseGetPeripheralUsbParameters size drift");
_Static_assert(sizeof(UiResponseGetUserCommonConfig) == 26, "UiResponseGetUserCommonConfig size drift");
_Static_assert(sizeof(UiResponseGetUserMediaConfig) == 26, "UiResponseGetUserMediaConfig size drift");
_Static_assert(sizeof(UiResponseGetVideoInputCameraParameters) == 27, "UiResponseGetVideoInputCameraParameters size drift");
_Static_assert(sizeof(UiResponseGetVideoInputInfraredParameters) == 20, "UiResponseGetVideoInputInfraredParameters size drift");
_Static_assert(sizeof(UiResponseGetVideoInputLowLightParameters) == 19, "UiResponseGetVideoInputLowLightParameters size drift");
_Static_assert(sizeof(UiResponseGetVideoInputParameters) == 19, "UiResponseGetVideoInputParameters size drift");
_Static_assert(sizeof(UiResponseGetVideoInputRemoteParameters) == 20, "UiResponseGetVideoInputRemoteParameters size drift");
_Static_assert(sizeof(UiResponseGetVideoOutputParameters) == 19, "UiResponseGetVideoOutputParameters size drift");
_Static_assert(sizeof(UiResponseGetWifiInfo) == 19, "UiResponseGetWifiInfo size drift"); /* 柔性数组：断言的是定长头 */
_Static_assert(sizeof(UiResponseInfraredBadPixelOperate) == 20, "UiResponseInfraredBadPixelOperate size drift");
_Static_assert(sizeof(UiResponseInfraredEnhanceImage) == 19, "UiResponseInfraredEnhanceImage size drift");
_Static_assert(sizeof(UiResponseInfraredHotPixelRepair) == 20, "UiResponseInfraredHotPixelRepair size drift");
_Static_assert(sizeof(UiResponseInfraredHotspotTrackingSwitch) == 19, "UiResponseInfraredHotspotTrackingSwitch size drift");
_Static_assert(sizeof(UiResponseInfraredManualRemoveBadPixel) == 19, "UiResponseInfraredManualRemoveBadPixel size drift");
_Static_assert(sizeof(UiResponseInfraredScenarioMode) == 19, "UiResponseInfraredScenarioMode size drift");
_Static_assert(sizeof(UiResponseInfraredSdNuc) == 19, "UiResponseInfraredSdNuc size drift");
_Static_assert(sizeof(UiResponseInfraredSetBadPixelThreshold) == 19, "UiResponseInfraredSetBadPixelThreshold size drift");
_Static_assert(sizeof(UiResponsePanTiltMoveControl) == 21, "UiResponsePanTiltMoveControl size drift");
_Static_assert(sizeof(UiResponsePanTiltSpeedControl) == 21, "UiResponsePanTiltSpeedControl size drift");
_Static_assert(sizeof(UiResponsePlayAdjacentMediaFile) == 19, "UiResponsePlayAdjacentMediaFile size drift");
_Static_assert(sizeof(UiResponsePlayMediaFile) == 19, "UiResponsePlayMediaFile size drift");
_Static_assert(sizeof(UiResponseRangeFinderOperate) == 19, "UiResponseRangeFinderOperate size drift");
_Static_assert(sizeof(UiResponseRecordMediaFile) == 20, "UiResponseRecordMediaFile size drift");
_Static_assert(sizeof(UiResponseRegister) == 19, "UiResponseRegister size drift");
_Static_assert(sizeof(UiResponseRestoreFactory) == 19, "UiResponseRestoreFactory size drift");
_Static_assert(sizeof(UiResponseSaveCompassConfig) == 19, "UiResponseSaveCompassConfig size drift");
_Static_assert(sizeof(UiResponseSaveLanguageConfig) == 19, "UiResponseSaveLanguageConfig size drift");
_Static_assert(sizeof(UiResponseSetCompassDeclination) == 19, "UiResponseSetCompassDeclination size drift");
_Static_assert(sizeof(UiResponseSetReticleCommonConfig) == 23, "UiResponseSetReticleCommonConfig size drift");
_Static_assert(sizeof(UiResponseSetSystemTime) == 19, "UiResponseSetSystemTime size drift");
_Static_assert(sizeof(UiResponseSetUserCommonConfig) == 26, "UiResponseSetUserCommonConfig size drift");
_Static_assert(sizeof(UiResponseSetUserMediaConfig) == 26, "UiResponseSetUserMediaConfig size drift");
_Static_assert(sizeof(UiResponseShutdown) == 19, "UiResponseShutdown size drift");
_Static_assert(sizeof(UiResponseStartCompassCalibration) == 19, "UiResponseStartCompassCalibration size drift");
_Static_assert(sizeof(UiResponseStopCompassCalibration) == 19, "UiResponseStopCompassCalibration size drift");
_Static_assert(sizeof(UiResponseStopMediaFilePlay) == 19, "UiResponseStopMediaFilePlay size drift");
_Static_assert(sizeof(UiResponseSwitchMainObserveMode) == 19, "UiResponseSwitchMainObserveMode size drift");
_Static_assert(sizeof(UiResponseSwitchPipObserveMode) == 19, "UiResponseSwitchPipObserveMode size drift");
_Static_assert(sizeof(UiResponseWeaponMarkConfigOperate) == 66, "UiResponseWeaponMarkConfigOperate size drift");
_Static_assert(sizeof(UiResponseWeaponOperateShootDistance) == 74, "UiResponseWeaponOperateShootDistance size drift");
_Static_assert(sizeof(UiResponseWeaponSaveConfig) == 19, "UiResponseWeaponSaveConfig size drift");
_Static_assert(sizeof(UiResponseWeaponSetDefaultShootDistance) == 32, "UiResponseWeaponSetDefaultShootDistance size drift");
_Static_assert(sizeof(UiResponseWeaponSetReticleBrightness) == 19, "UiResponseWeaponSetReticleBrightness size drift");
_Static_assert(sizeof(UiResponseWeaponSetReticleColor) == 22, "UiResponseWeaponSetReticleColor size drift");
_Static_assert(sizeof(UiResponseWeaponSetReticleStyle) == 22, "UiResponseWeaponSetReticleStyle size drift");
_Static_assert(sizeof(UiResponseWeaponSetShootPosition) == 32, "UiResponseWeaponSetShootPosition size drift");
_Static_assert(sizeof(UiResponseWeaponSetShootZero) == 32, "UiResponseWeaponSetShootZero size drift");

/* 基础类型 */
_Static_assert(sizeof(UiReticleEntry) == 18, "UiReticleEntry size drift");
_Static_assert(sizeof(UiIpcTimestamp) == 16, "UiIpcTimestamp size drift");
_Static_assert(sizeof(UiIpcMessageHeader) == 18, "UiIpcMessageHeader size drift");

#endif /* UI_IPC_PROTOCOL_STATIC_ASSERTS_H */

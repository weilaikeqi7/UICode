#ifndef ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H
#define ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H

#include "ui_ipc_request_types.h"

ROE_S32 UiIpcSendRegisterRequest(ROE_S32 msg_queue_id, UiRequestRegister * register_type);

ROE_S32 UiIpcSendExitMenuRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendTimeRequest(ROE_S32 msg_queue_id, UiRequestSetSystemTime * set_time);

ROE_S32 UiIpcSendObserveModeRequest(ROE_S32 msg_queue_id, UiRequestSwitchMainObserveMode * request);

ROE_S32 UiIpcSendPipObserveModeRequest(ROE_S32 msg_queue_id, UiRequestSwitchPipObserveMode * request);

ROE_S32 UiIpcSendDayNightRequest(ROE_S32 msg_queue_id, UiRequestAdjustDayNight * set_day_night);

ROE_S32 UiIpcSendRecognitionSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustRecognitionSwitch * set_recognition_switch);

ROE_S32 UiIpcSendCameraBrightnessRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraBrightness * camera_brightness);

ROE_S32 UiIpcSendInfraredBrightnessRequest(ROE_S32 msg_queue_id, UiRequestAdjustInfraredBrightness * infrared_brightness_req);

ROE_S32 UiIpcSendCameraContrastRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraContrast * camera_contrast);

ROE_S32 UiIpcSendInfraredContrastRequest(ROE_S32 msg_queue_id, UiRequestAdjustInfraredContrast * infrared_contrast);

ROE_S32 UiIpcSendFogSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustFogSwitch * fog_switch);

ROE_S32 UiIpcSendFogIntensityRequest(ROE_S32 msg_queue_id, UiRequestAdjustFogIntensity * fog_intensity);

ROE_S32 UiIpcSendCompassSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustCompassSwitch * compass_switch);

ROE_S32 UiIpcSendStartCompassCalibrationRequest(ROE_S32 msg_queue_id, UiRequestStartCompassCalibration * compass_calibration);

ROE_S32 UiIpcSendStopCompassCalibrationRequest(ROE_S32 msg_queue_id, UiRequestStopCompassCalibration * compass_calibration);

ROE_S32 UiIpcSendSetCompassDeclinationRequest(ROE_S32 msg_queue_id, UiRequestSetCompassDeclination * set_compass_declination);

ROE_S32 UiIpcSendSaveCompassConfigRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendGnssSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustGnssSwitch * gnss_switch);

ROE_S32 UiIpcSendGnssSystemRequest(ROE_S32 msg_queue_id, UiRequestAdjustGnssSystem * gnss_system);

ROE_S32 UiIpcSendCoordinateSystemRequest(ROE_S32 msg_queue_id, UiRequestAdjustCoordinateSystem * coordinate_system);

ROE_S32 UiIpcSendRestoreFactoryRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendFormatDiskRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendWifiSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustWifiSwitch * wifi_switch_req);

ROE_S32 UiIpcSendGetWifiInfoRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendBluetoothSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustBluetoothSwitch * bluetooth_switch);

ROE_S32 UiIpcSendStarFlashSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustStarFlashSwitch * star_flash_switch);

ROE_S32 UiIpcSendGetAppVersionRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendInfraredPseudoColorRequest(ROE_S32 msg_queue_id, UiRequestAdjustInfraredPseudoColor * infrared_pseudo_color);

ROE_S32 UiIpcSendGetMediaFileListRequest(ROE_S32 msg_queue_id, UiRequestGetMediaFileList * get_media_file_list);

ROE_S32 UiIpcSendDeleteMediaFileRequest(ROE_S32 msg_queue_id, const ROE_S8 * filename);

ROE_S32 UiIpcSendPlayMediaFileRequest(ROE_S32 msg_queue_id, const ROE_S8 * filename);

ROE_S32 UiIpcSendPlayAdjacentMediaFileRequest(ROE_S32 msg_queue_id, ROE_U8 direction);

ROE_S32 UiIpcSendStopMediaFilePlayRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendRangeFinderOperateRequest(ROE_S32 msg_queue_id, UiRequestRangeFinderOperate * range_finder_operation);

ROE_S32 UiIpcSendRangeFrequencyRequest(ROE_S32 msg_queue_id, UiRequestAdjustRangeFrequency * range_frequency);

ROE_S32 UiIpcSendAdjustRangeDurationRequest(ROE_S32 msg_queue_id, UiRequestAdjustRangeDuration * range_duration);

ROE_S32 UiIpcSendPipSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustPipSwitch * pip_switch);

ROE_S32 UiIpcSendExtendDisplaySwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustExtendDisplaySwitch * extend_display_switch);

ROE_S32 UiIpcSendMainDisplayBrightnessRequest(ROE_S32 msg_queue_id, UiRequestAdjustMainDisplayBrightness * main_display_brightness);

ROE_S32 UiIpcSendMainDisplayContrastRequest(ROE_S32 msg_queue_id, UiRequestAdjustMainDisplayContrast * main_display_contrast);

ROE_S32 UiIpcSendVideoZoomRequest(ROE_S32 msg_queue_id, UiRequestAdjustVideoZoom * adjust_video_zoom);

ROE_S32 UiIpcSendShutdownRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendExitDialogBoxRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendExitPlaybackListRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendPanTiltMoveControlRequest(ROE_S32 msg_queue_id, UiRequestPanTiltMoveControl * pan_tilt_move_control);

ROE_S32 UiIpcSendPanTiltSpeedControlRequest(ROE_S32 msg_queue_id, UiRequestPanTiltSpeedControl * pan_tilt_speed_control);

ROE_S32 UiIpcSendInfraredSetBadPixelThresholdRequest(ROE_S32 msg_queue_id,
                                                  UiRequestInfraredSetBadPixelThreshold * infrared_set_bad_pixel_threshold);

ROE_S32 UiIpcSendInfraredBadPixelOperateRequest(ROE_S32 msg_queue_id, UiRequestInfraredBadPixelOperate * infrared_bad_pixel_operate);

ROE_S32 UiIpcSendSaveLanguageConfigRequest(ROE_S32 msg_queue_id, UiRequestSaveLanguageConfig * save_language_config);

ROE_S32 UiIpcSendInfraredHotPixelRepairRequest(ROE_S32 msg_queue_id, UiRequestInfraredHotPixelRepair * infrared_hot_pixel_repair);

ROE_S32 UiIpcSendInfraredHotspotTrackingSwitchRequest(ROE_S32 msg_queue_id,
                                                   UiRequestInfraredHotspotTrackingSwitch * infrared_hotspot_tracking_switch);

ROE_S32 UiIpcSendInfraredScenarioModeRequest(ROE_S32 msg_queue_id, UiRequestInfraredScenarioMode * infrared_scenario_mode);

ROE_S32 UiIpcSendInfraredEnhanceImageRequest(ROE_S32 msg_queue_id, UiRequestInfraredEnhanceImage * infrared_enhance_image);

ROE_S32 UiIpcSendCameraSaturationRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraSaturation * camera_saturation);

ROE_S32 UiIpcSendCameraHueRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraHue * camera_hue);

ROE_S32 UiIpcSendFreezeVideoInputRequest(ROE_S32 msg_queue_id, UiRequestFreezeVideoInput * freeze_video_input);

ROE_S32 UiIpcSendGetUserCommonConfigRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendSetUserCommonConfigRequest(ROE_S32 msg_queue_id, UiRequestSetUserCommonConfig * set_user_common_config);

ROE_S32 UiIpcSendGetUserMediaConfigRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendSetUserMediaConfigRequest(ROE_S32 msg_queue_id, UiRequestSetUserMediaConfig * set_user_media_config);

ROE_S32 UiIpcSendSetReticleCommonConfigRequest(ROE_S32 msg_queue_id, UiRequestSetReticleCommonConfig * set_reticle_common_config);

ROE_S32 UiIpcSendWeaponMarkConfigOperateRequest(ROE_S32 msg_queue_id, UiRequestWeaponMarkConfigOperate * weapon_mark_config_operate);

ROE_S32 UiIpcSendWeaponSetReticleStyleRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetReticleStyle * weapon_set_reticle_style);

ROE_S32 UiIpcSendWeaponSetReticleColorRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetReticleColor * weapon_set_reticle_color);

ROE_S32 UiIpcSendWeaponSetDefaultShootDistanceRequest(ROE_S32 msg_queue_id,
                                              UiRequestWeaponSetDefaultShootDistance * weapon_set_default_shoot_distance);

ROE_S32 UiIpcSendWeaponSetReticleBrightnessRequest(ROE_S32 msg_queue_id,
                                                   UiRequestWeaponSetReticleBrightness * weapon_set_brightness);

ROE_S32 UiIpcSendWeaponOperateShootDistanceRequest(ROE_S32 msg_queue_id, UiRequestWeaponOperateShootDistance * weapon_set_shoot_distance);

ROE_S32 UiIpcSendWeaponSetShootPositionRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetShootPosition * weapon_set_shoot_position);

ROE_S32 UiIpcSendWeaponSetShootZeroRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetShootZero * weapon_set_shoot_zero);

ROE_S32 UiIpcSendWeaponSaveConfigRequest(ROE_S32 msg_queue_id);

ROE_S32 UiIpcSendGetVideoOutputParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetVideoInputParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetVideoInputCameraParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetVideoInputLowLightParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetVideoInputInfraredParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetVideoInputRemoteParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendCameraExposureRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraExposure * camera_exposure);
ROE_S32 UiIpcSendGetAudioParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendCaptureMediaFileRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendRecordMediaFileRequest(ROE_S32 msg_queue_id, UiRequestRecordMediaFile * record_media_file);
ROE_S32 UiIpcSendGetPeripheralUsbParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralNetworkParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralCameraModuleParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralLowLightModuleParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralInfraredModuleParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralRemoteVideoModuleParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralCompassParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralGnssParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralRangeFinderParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendGetPeripheralPanTiltParametersRequest(ROE_S32 msg_queue_id);
ROE_S32 UiIpcSendInfraredManualRemoveBadPixelRequest(
    ROE_S32 msg_queue_id,
    UiRequestInfraredManualRemoveBadPixel * manual_remove_bad_pixel);
ROE_S32 UiIpcSendInfraredSdNucRequest(ROE_S32 msg_queue_id, UiRequestInfraredSdNuc * infrared_sd_nuc);

#endif // ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H

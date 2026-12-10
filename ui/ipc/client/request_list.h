/*
 * 【客户端层｜请求清单】出站链路的"单一真源"：本清单四处展开——
 * client.h 生成枚举与函数声明，client.c 生成描述表与函数体。
 * flags 列：0 = 不校验；UI_IPC_REQF_VALIDATE = 发送前调用
 * ui_ipc_validate_<snake>（须与 snake 名严格一致，宏拼接依赖此约定）。
 * 行序可重排（描述表用指定初始化器对齐枚举），但消息号/载荷类型
 * 必须与 wire_requests.h、protocol.h 及固件协议文档一致。
 * 新增请求-响应需同步改动：protocol.h、protocol_static_asserts.h、
 * wire_requests.h / wire_responses.h、request_list.h、validator.c、handlers.h、dispatcher.c。
 */
/*
 * 9341 协议 95 条出站请求单一真源清单（X-Macro，故意不设 include guard）。
 *
 *   UI_REQ(snake_name, PascalName, msgType, flags, PayloadType)  // 61 条定长载荷
 *   UI_REQ_EMPTY(snake_name, PascalName, msgType)                // 32 条无载荷
 *   UI_REQ_VAR(snake_name, PascalName, msgType)                  //  2 条变长文件名
 */

/*
 * 编辑器/索引工具（clangd）把本文件当主文件单独解析时，三个宏尚未由包含方
 * 定义，整份清单会被当成非法 C 代码。真实编译时宏一定在 #include 之前定义，
 * 所以下面的空替身只在显式注入 UI_IPC_XMACRO_STUB 时才存在（见 UICode/.clangd
 * 第 4 段）；真实构建不定义它，忘写宏仍会照常报错。
 */
#ifdef UI_IPC_XMACRO_STUB
#define UI_REQ(snake, pascal, msg_type, flags, payload_t)
#define UI_REQ_EMPTY(snake, pascal, msg_type)
#define UI_REQ_VAR(snake, pascal, msg_type)
#endif

/* ---- 系统、视频与网络 ---- */
UI_REQ(register, Register, MSG_4_REQ_RES_LOG_IN_OUT, 0, UiRequestRegister)
UI_REQ_EMPTY(exit_menu, ExitMenu, MSG_4_REQ_RES_EXIT_MENU_MODE)
UI_REQ(set_system_time, Time, MSG_4_REQ_RES_SET_SYSTEM_TIME, 0, UiRequestSetSystemTime)
UI_REQ(observe_mode, ObserveMode, MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING, 0, UiRequestSwitchMainObserveMode)
UI_REQ(pip_observe_mode, PipObserveMode, MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING, 0, UiRequestSwitchPipObserveMode)
UI_REQ(day_night, DayNight, MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING, 0, UiRequestAdjustDayNight)
UI_REQ(recognition_switch, RecognitionSwitch, MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH, 0, UiRequestAdjustRecognitionSwitch)
UI_REQ(camera_brightness, CameraBrightness, MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST, 0, UiRequestAdjustCameraBrightness)
UI_REQ(infrared_brightness, InfraredBrightness, MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST, 0, UiRequestAdjustInfraredBrightness)
UI_REQ(camera_contrast, CameraContrast, MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST, 0, UiRequestAdjustCameraContrast)
UI_REQ(infrared_contrast, InfraredContrast, MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST, 0, UiRequestAdjustInfraredContrast)
UI_REQ(fog_switch, FogSwitch, MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH, 0, UiRequestAdjustFogSwitch)
UI_REQ(fog_intensity, FogIntensity, MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST, 0, UiRequestAdjustFogIntensity)
UI_REQ(compass_switch, CompassSwitch, MSG_4_REQ_RES_COMPASS_SWITCH, 0, UiRequestAdjustCompassSwitch)
UI_REQ(start_compass_calibration, StartCompassCalibration, MSG_4_REQ_RES_COMPASS_START_CALIBRATION, 0, UiRequestStartCompassCalibration)
UI_REQ(stop_compass_calibration, StopCompassCalibration, MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION, 0, UiRequestStopCompassCalibration)
UI_REQ(set_compass_declination, SetCompassDeclination, MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION, 0, UiRequestSetCompassDeclination)
UI_REQ_EMPTY(save_compass_config, SaveCompassConfig, MSG_4_REQ_RES_COMPASS_SAVE_CONFIG)
UI_REQ(gnss_switch, GnssSwitch, MSG_4_REQ_RES_GNSS_SWITCH, 0, UiRequestAdjustGnssSwitch)
UI_REQ(gnss_system, GnssSystem, MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING, 0, UiRequestAdjustGnssSystem)
UI_REQ(coordinate_system, CoordinateSystem, MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING, 0, UiRequestAdjustCoordinateSystem)
UI_REQ_EMPTY(restore_factory, RestoreFactory, MSG_4_REQ_RES_RESTORE_FACTORY_SETTING)
UI_REQ_EMPTY(format_disk, FormatDisk, MSG_4_REQ_RES_FORMAT_DISK_PARTITION)
UI_REQ(wifi_switch, WifiSwitch, MSG_4_REQ_RES_WIFI_SWITCH, 0, UiRequestAdjustWifiSwitch)
UI_REQ_EMPTY(get_wifi_info, GetWifiInfo, MSG_4_REQ_RES_GET_WIFI_INFO)
UI_REQ(bluetooth_switch, BluetoothSwitch, MSG_4_REQ_RES_BLUETOOTH_SWITCH, 0, UiRequestAdjustBluetoothSwitch)
UI_REQ(star_flash_switch, StarFlashSwitch, MSG_4_REQ_RES_STAR_FLASH_SWITCH, 0, UiRequestAdjustStarFlashSwitch)
UI_REQ_EMPTY(get_app_version, GetAppVersion, MSG_4_REQ_RES_GET_VERSION_INFO)
UI_REQ(infrared_pseudo_color, InfraredPseudoColor, MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING, 0, UiRequestAdjustInfraredPseudoColor)

/* ---- 视频、外设与系统操作 ---- */
UI_REQ(range_finder_operate, RangeFinderOperate, MSG_4_REQ_RES_RANGE_FINDER_OPERATE, 0, UiRequestRangeFinderOperate)
UI_REQ(range_frequency, RangeFrequency, MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST, 0, UiRequestAdjustRangeFrequency)
UI_REQ(adjust_range_duration, AdjustRangeDuration, MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST, 0, UiRequestAdjustRangeDuration)
UI_REQ(pip_switch, PipSwitch, MSG_4_REQ_RES_PIP_SWITCH, 0, UiRequestAdjustPipSwitch)
UI_REQ(extend_display_switch, ExtendDisplaySwitch, MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH, 0, UiRequestAdjustExtendDisplaySwitch)
UI_REQ(main_display_brightness, MainDisplayBrightness, MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST, 0, UiRequestAdjustMainDisplayBrightness)
UI_REQ(main_display_contrast, MainDisplayContrast, MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST, 0, UiRequestAdjustMainDisplayContrast)
UI_REQ(video_zoom, VideoZoom, MSG_4_REQ_RES_VIDEO_ZOOM, 0, UiRequestAdjustVideoZoom)
UI_REQ_EMPTY(shutdown, Shutdown, MSG_4_REQ_RES_SHUTDOWN)
UI_REQ_EMPTY(exit_dialog_box, ExitDialogBox, MSG_4_REQ_RES_EXIT_DIALOG_BOX)
UI_REQ_EMPTY(exit_playback_list, ExitPlaybackList, MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST)
UI_REQ(pantilt_move_control, PanTiltMoveControl, MSG_4_REQ_RES_PANTILT_MOVING_CONTROL, 0, UiRequestPanTiltMoveControl)
UI_REQ(pantilt_speed_control, PanTiltSpeedControl, MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST, 0, UiRequestPanTiltSpeedControl)
UI_REQ(infrared_set_bad_pixel_threshold, InfraredSetBadPixelThreshold, MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD, 0, UiRequestInfraredSetBadPixelThreshold)
UI_REQ(infrared_bad_pixel_operate, InfraredBadPixelOperate, MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE, 0, UiRequestInfraredBadPixelOperate)
UI_REQ(save_language_config, SaveLanguageConfig, MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG, 0, UiRequestSaveLanguageConfig)
UI_REQ(infrared_hot_pixel_repair, InfraredHotPixelRepair, MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE, 0, UiRequestInfraredHotPixelRepair)
UI_REQ(infrared_hotspot_tracking_switch, InfraredHotspotTrackingSwitch, MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH, 0, UiRequestInfraredHotspotTrackingSwitch)
UI_REQ(infrared_scenario_mode, InfraredScenarioMode, MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING, 0, UiRequestInfraredScenarioMode)
UI_REQ(infrared_enhance_image, InfraredEnhanceImage, MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST, 0, UiRequestInfraredEnhanceImage)
UI_REQ(camera_saturation, CameraSaturation, MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST, 0, UiRequestAdjustCameraSaturation)
UI_REQ(camera_hue, CameraHue, MSG_4_REQ_RES_CAMERA_HUE_ADJUST, 0, UiRequestAdjustCameraHue)
UI_REQ(camera_image_enhance, CameraImageEnhance, MSG_4_REQ_RES_CAMERA_IMAGE_ENHANCE_ADJUST, 0, UiRequestAdjustCameraImageEnhance)
UI_REQ(freeze_video_input, FreezeVideoInput, MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE, 0, UiRequestFreezeVideoInput)

/* ---- 查询与带业务校验操作 ---- */
UI_REQ_EMPTY(get_video_output_parameters, GetVideoOutputParameters, MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA)
UI_REQ_EMPTY(get_video_input_parameters, GetVideoInputParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA)
UI_REQ_EMPTY(get_video_input_camera_parameters, GetVideoInputCameraParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA)
UI_REQ_EMPTY(get_camera_exposure_info, GetCameraExposureInfo, MSG_4_REQ_RES_GET_CAMERA_EXPOSURE_INFO)
UI_REQ_EMPTY(get_video_input_low_light_parameters, GetVideoInputLowLightParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA)
UI_REQ_EMPTY(get_video_input_infrared_parameters, GetVideoInputInfraredParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA)
UI_REQ_EMPTY(get_video_input_remote_parameters, GetVideoInputRemoteParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_REMOTE_PARA)
UI_REQ_EMPTY(get_audio_parameters, GetAudioParameters, MSG_4_REQ_RES_GET_AUDIO_PARA)
UI_REQ_EMPTY(capture_media_file, CaptureMediaFile, MSG_4_REQ_RES_CAPTURE_MEDIA_FILE)
UI_REQ_EMPTY(get_peripheral_usb_parameters, GetPeripheralUsbParameters, MSG_4_REQ_RES_GET_PERIPHERAL_USB_PARA)
UI_REQ_EMPTY(get_peripheral_network_parameters, GetPeripheralNetworkParameters, MSG_4_REQ_RES_GET_PERIPHERAL_NETWORK_PARA)
UI_REQ_EMPTY(get_peripheral_camera_module_parameters, GetPeripheralCameraModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_CAMERA_MODULE_PARA)
UI_REQ_EMPTY(get_peripheral_low_light_module_parameters, GetPeripheralLowLightModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA)
UI_REQ_EMPTY(get_peripheral_infrared_module_parameters, GetPeripheralInfraredModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA)
UI_REQ_EMPTY(get_peripheral_remote_video_module_parameters, GetPeripheralRemoteVideoModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_REMOTE_VIDEO_MODULE_PARA)
UI_REQ_EMPTY(get_peripheral_compass_parameters, GetPeripheralCompassParameters, MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA)
UI_REQ_EMPTY(get_peripheral_gnss_parameters, GetPeripheralGnssParameters, MSG_4_REQ_RES_GET_PERIPHERAL_GNSS_PARA)
UI_REQ_EMPTY(get_peripheral_range_finder_parameters, GetPeripheralRangeFinderParameters, MSG_4_REQ_RES_GET_PERIPHERAL_RANGE_FINDER_PARA)
UI_REQ_EMPTY(get_peripheral_pantilt_parameters, GetPeripheralPanTiltParameters, MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA)
UI_REQ(camera_exposure, CameraExposure, MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST, UI_IPC_REQF_VALIDATE, UiRequestAdjustCameraExposure)
UI_REQ(record_media_file, RecordMediaFile, MSG_4_REQ_RES_RECORD_MEDIA_FILE, UI_IPC_REQF_VALIDATE, UiRequestRecordMediaFile)
UI_REQ(infrared_manual_remove_bad_pixel, InfraredManualRemoveBadPixel, MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL, UI_IPC_REQF_VALIDATE, UiRequestInfraredManualRemoveBadPixel)
UI_REQ(infrared_sd_nuc, InfraredSdNuc, MSG_4_REQ_RES_INFRARED_SD_NUC, UI_IPC_REQF_VALIDATE, UiRequestInfraredSdNuc)

/* ---- 用户配置 ---- */
UI_REQ_EMPTY(get_user_common_config, GetUserCommonConfig, MSG_4_REQ_RES_GET_USER_COMMON_CONFIG)
UI_REQ(set_user_common_config, SetUserCommonConfig, MSG_4_REQ_RES_SET_USER_COMMON_CONFIG, 0, UiRequestSetUserCommonConfig)
UI_REQ_EMPTY(get_user_media_config, GetUserMediaConfig, MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG)
UI_REQ(set_user_media_config, SetUserMediaConfig, MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG, 0, UiRequestSetUserMediaConfig)

/* ---- 媒体文件 ---- */
UI_REQ_EMPTY(stop_media_file_play, StopMediaFilePlay, MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY)
UI_REQ(get_media_file_list, GetMediaFileList, MSG_4_REQ_RES_GET_MEDIA_FILE_LIST, UI_IPC_REQF_VALIDATE, UiRequestGetMediaFileList)
UI_REQ(play_adjacent_media_file, PlayAdjacentMediaFile, MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE, 0, UiRequestPlayAdjacentMediaFile)
UI_REQ_VAR(delete_media_file, DeleteMediaFile, MSG_4_REQ_RES_DEL_MEDIA_FILE)
UI_REQ_VAR(play_media_file, PlayMediaFile, MSG_4_REQ_RES_PLAY_MEDIA_FILE)

/* ---- 分划板与武器配置 ---- */
UI_REQ(set_reticle_common_config, SetReticleCommonConfig, MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG, 0, UiRequestSetReticleCommonConfig)
UI_REQ(weapon_mark_config_operate, WeaponMarkConfigOperate, MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG, 0, UiRequestWeaponMarkConfigOperate)
UI_REQ(weapon_set_reticle_style, WeaponSetReticleStyle, MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE, 0, UiRequestWeaponSetReticleStyle)
UI_REQ(weapon_set_reticle_color, WeaponSetReticleColor, MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR, 0, UiRequestWeaponSetReticleColor)
UI_REQ(weapon_set_reticle_brightness, WeaponSetReticleBrightness, MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA, 0, UiRequestWeaponSetReticleBrightness)
UI_REQ(weapon_set_default_shoot_distance, WeaponSetDefaultShootDistance, MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE, 0, UiRequestWeaponSetDefaultShootDistance)
UI_REQ(weapon_operate_shoot_distance, WeaponOperateShootDistance, MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE, 0, UiRequestWeaponOperateShootDistance)
UI_REQ(weapon_set_shoot_position, WeaponSetShootPosition, MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION, 0, UiRequestWeaponSetShootPosition)
UI_REQ(weapon_set_shoot_zero, WeaponSetShootZero, MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO, 0, UiRequestWeaponSetShootZero)
UI_REQ_EMPTY(weapon_save_config, WeaponSaveConfig, MSG_4_REQ_RES_WEAPON_SAVE_CONFIG)

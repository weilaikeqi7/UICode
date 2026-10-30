/*
 * 请求协议总清单 —— X-Macro，本文件故意没有 include guard。
 *
 * 使用前先 #define 下面几个宏，再 #include 本文件，用完 #undef。
 * 同一份清单生成：枚举、函数声明、函数定义、协议描述表，
 * 因此「消息类型码」与「载荷大小」永远出自同一行，不可能写岔。
 *
 * 宏的名字描述的是「载荷形态 + 谁来组帧」，不是「有没有业务逻辑」：
 *
 *   UI_REQ(name, msgType, PayloadType)
 *       定长载荷，函数由清单生成。参数是指向 PayloadType 的指针。
 *
 *   UI_REQ_EMPTY(name, msgType)
 *       无载荷，只有 18 字节头，函数由清单生成。
 *
 *   UI_REQ_CHECKED(name, msgType, PayloadType)
 *       同样是定长载荷，但发送前要过业务校验（取值范围、枚举合法性），
 *       函数手写。描述表里的载荷大小由 sizeof(PayloadType) 得出，
 *       与 UI_REQ 一样是准确的定长值。
 *
 *   UI_REQ_STRING(name, msgType)
 *       没有定长载荷，载荷全部是可变长的文件名（长度前缀 + 内容），
 *       函数手写。描述表载荷大小为 0，因为长度要到发送时才知道。
 *
 *   UI_REQ_VALUE(name, msgType, PayloadType)
 *       定长载荷，但参数按值传递而非指针（历史签名如此），函数手写。
 *       描述表载荷大小由 sizeof(PayloadType) 得出，同样是定长。
 *
 * 新增一种请求：只在本文件加一行。声明、定义、描述表会自动跟上。
 * 后面三类（CHECKED / STRING / VALUE）的函数体都手写，
 * ui_ipc_request() 表驱动入口对它们一律拒绝，不绕过校验去组帧。
 */

/* ---- 系统、视频与网络 ---- */
UI_REQ(Register, MSG_4_REQ_RES_LOG_IN_OUT, UiRequestRegister)
UI_REQ_EMPTY(ExitMenu, MSG_4_REQ_RES_EXIT_MENU_MODE)
UI_REQ(Time, MSG_4_REQ_RES_SET_SYSTEM_TIME, UiRequestSetSystemTime)
UI_REQ(ObserveMode, MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING, UiRequestSwitchMainObserveMode)
UI_REQ(PipObserveMode, MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING, UiRequestSwitchPipObserveMode)
UI_REQ(DayNight, MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING, UiRequestAdjustDayNight)
UI_REQ(RecognitionSwitch, MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH, UiRequestAdjustRecognitionSwitch)
UI_REQ(CameraBrightness, MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST, UiRequestAdjustCameraBrightness)
UI_REQ(InfraredBrightness, MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST, UiRequestAdjustInfraredBrightness)
UI_REQ(CameraContrast, MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST, UiRequestAdjustCameraContrast)
UI_REQ(InfraredContrast, MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST, UiRequestAdjustInfraredContrast)
UI_REQ(FogSwitch, MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH, UiRequestAdjustFogSwitch)
UI_REQ(FogIntensity, MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST, UiRequestAdjustFogIntensity)
UI_REQ(CompassSwitch, MSG_4_REQ_RES_COMPASS_SWITCH, UiRequestAdjustCompassSwitch)
UI_REQ(StartCompassCalibration, MSG_4_REQ_RES_COMPASS_START_CALIBRATION, UiRequestStartCompassCalibration)
UI_REQ(StopCompassCalibration, MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION, UiRequestStopCompassCalibration)
UI_REQ(SetCompassDeclination, MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION, UiRequestSetCompassDeclination)
UI_REQ_EMPTY(SaveCompassConfig, MSG_4_REQ_RES_COMPASS_SAVE_CONFIG)
UI_REQ(GnssSwitch, MSG_4_REQ_RES_GNSS_SWITCH, UiRequestAdjustGnssSwitch)
UI_REQ(GnssSystem, MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING, UiRequestAdjustGnssSystem)
UI_REQ(CoordinateSystem, MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING, UiRequestAdjustCoordinateSystem)
UI_REQ_EMPTY(RestoreFactory, MSG_4_REQ_RES_RESTORE_FACTORY_SETTING)
UI_REQ_EMPTY(FormatDisk, MSG_4_REQ_RES_FORMAT_DISK_PARTITION)
UI_REQ(WifiSwitch, MSG_4_REQ_RES_WIFI_SWITCH, UiRequestAdjustWifiSwitch)
UI_REQ_EMPTY(GetWifiInfo, MSG_4_REQ_RES_GET_WIFI_INFO)
UI_REQ(BluetoothSwitch, MSG_4_REQ_RES_BLUETOOTH_SWITCH, UiRequestAdjustBluetoothSwitch)
UI_REQ(StarFlashSwitch, MSG_4_REQ_RES_STAR_FLASH_SWITCH, UiRequestAdjustStarFlashSwitch)
UI_REQ_EMPTY(GetAppVersion, MSG_4_REQ_RES_GET_VERSION_INFO)
UI_REQ(InfraredPseudoColor, MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING, UiRequestAdjustInfraredPseudoColor)

/* ---- 视频、外设与系统操作 ---- */
UI_REQ(RangeFinderOperate, MSG_4_REQ_RES_RANGE_FINDER_OPERATE, UiRequestRangeFinderOperate)
UI_REQ(RangeFrequency, MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST, UiRequestAdjustRangeFrequency)
UI_REQ(AdjustRangeDuration, MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST, UiRequestAdjustRangeDuration)
UI_REQ(PipSwitch, MSG_4_REQ_RES_PIP_SWITCH, UiRequestAdjustPipSwitch)
UI_REQ(ExtendDisplaySwitch, MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH, UiRequestAdjustExtendDisplaySwitch)
UI_REQ(MainDisplayBrightness, MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST, UiRequestAdjustMainDisplayBrightness)
UI_REQ(MainDisplayContrast, MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST, UiRequestAdjustMainDisplayContrast)
UI_REQ(VideoZoom, MSG_4_REQ_RES_VIDEO_ZOOM, UiRequestAdjustVideoZoom)
UI_REQ_EMPTY(Shutdown, MSG_4_REQ_RES_SHUTDOWN)
UI_REQ_EMPTY(ExitDialogBox, MSG_4_REQ_RES_EXIT_DIALOG_BOX)
UI_REQ_EMPTY(ExitPlaybackList, MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST)
UI_REQ(PanTiltMoveControl, MSG_4_REQ_RES_PANTILT_MOVING_CONTROL, UiRequestPanTiltMoveControl)
UI_REQ(PanTiltSpeedControl, MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST, UiRequestPanTiltSpeedControl)
UI_REQ(InfraredSetBadPixelThreshold, MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD, UiRequestInfraredSetBadPixelThreshold)
UI_REQ(InfraredBadPixelOperate, MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE, UiRequestInfraredBadPixelOperate)
UI_REQ(SaveLanguageConfig, MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG, UiRequestSaveLanguageConfig)
UI_REQ(InfraredHotPixelRepair, MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE, UiRequestInfraredHotPixelRepair)
UI_REQ(InfraredHotspotTrackingSwitch, MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH, UiRequestInfraredHotspotTrackingSwitch)
UI_REQ(InfraredScenarioMode, MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING, UiRequestInfraredScenarioMode)
UI_REQ(InfraredEnhanceImage, MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST, UiRequestInfraredEnhanceImage)
UI_REQ(CameraSaturation, MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST, UiRequestAdjustCameraSaturation)
UI_REQ(CameraHue, MSG_4_REQ_RES_CAMERA_HUE_ADJUST, UiRequestAdjustCameraHue)
UI_REQ(FreezeVideoInput, MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE, UiRequestFreezeVideoInput)

/* ---- 查询与带校验操作 ---- */
UI_REQ_EMPTY(GetVideoOutputParameters, MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA)
UI_REQ_EMPTY(GetVideoInputParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA)
UI_REQ_EMPTY(GetVideoInputCameraParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA)
UI_REQ_EMPTY(GetVideoInputLowLightParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA)
UI_REQ_EMPTY(GetVideoInputInfraredParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA)
UI_REQ_EMPTY(GetVideoInputRemoteParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_REMOTE_PARA)
UI_REQ_EMPTY(GetAudioParameters, MSG_4_REQ_RES_GET_AUDIO_PARA)
UI_REQ_EMPTY(CaptureMediaFile, MSG_4_REQ_RES_CAPTURE_MEDIA_FILE)
UI_REQ_EMPTY(GetPeripheralUsbParameters, MSG_4_REQ_RES_GET_PERIPHERAL_USB_PARA)
UI_REQ_EMPTY(GetPeripheralNetworkParameters, MSG_4_REQ_RES_GET_PERIPHERAL_NETWORK_PARA)
UI_REQ_EMPTY(GetPeripheralCameraModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_CAMERA_MODULE_PARA)
UI_REQ_EMPTY(GetPeripheralLowLightModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA)
UI_REQ_EMPTY(GetPeripheralInfraredModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA)
UI_REQ_EMPTY(GetPeripheralRemoteVideoModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_REMOTE_VIDEO_MODULE_PARA)
UI_REQ_EMPTY(GetPeripheralCompassParameters, MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA)
UI_REQ_EMPTY(GetPeripheralGnssParameters, MSG_4_REQ_RES_GET_PERIPHERAL_GNSS_PARA)
UI_REQ_EMPTY(GetPeripheralRangeFinderParameters, MSG_4_REQ_RES_GET_PERIPHERAL_RANGE_FINDER_PARA)
UI_REQ_EMPTY(GetPeripheralPanTiltParameters, MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA)
UI_REQ_CHECKED(CameraExposure, MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST, UiRequestAdjustCameraExposure)
UI_REQ_CHECKED(RecordMediaFile, MSG_4_REQ_RES_RECORD_MEDIA_FILE, UiRequestRecordMediaFile)
UI_REQ_CHECKED(InfraredManualRemoveBadPixel, MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL, UiRequestInfraredManualRemoveBadPixel)
UI_REQ_CHECKED(InfraredSdNuc, MSG_4_REQ_RES_INFRARED_SD_NUC, UiRequestInfraredSdNuc)

/* ---- 用户配置 ---- */
UI_REQ_EMPTY(GetUserCommonConfig, MSG_4_REQ_RES_GET_USER_COMMON_CONFIG)
UI_REQ(SetUserCommonConfig, MSG_4_REQ_RES_SET_USER_COMMON_CONFIG, UiRequestSetUserCommonConfig)
UI_REQ_EMPTY(GetUserMediaConfig, MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG)
UI_REQ(SetUserMediaConfig, MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG, UiRequestSetUserMediaConfig)

/* ---- 媒体文件 ---- */
UI_REQ_EMPTY(StopMediaFilePlay, MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY)
UI_REQ_CHECKED(GetMediaFileList, MSG_4_REQ_RES_GET_MEDIA_FILE_LIST, UiRequestGetMediaFileList)
UI_REQ_VALUE(PlayAdjacentMediaFile, MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE, ROE_U8)
UI_REQ_STRING(DeleteMediaFile, MSG_4_REQ_RES_DEL_MEDIA_FILE)
UI_REQ_STRING(PlayMediaFile, MSG_4_REQ_RES_PLAY_MEDIA_FILE)

/* ---- 分划（reticle） ---- */
UI_REQ(SetReticleCommonConfig, MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG, UiRequestSetReticleCommonConfig)
UI_REQ(WeaponMarkConfigOperate, MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG, UiRequestWeaponMarkConfigOperate)
UI_REQ(WeaponSetReticleStyle, MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE, UiRequestWeaponSetReticleStyle)
UI_REQ(WeaponSetReticleColor, MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR, UiRequestWeaponSetReticleColor)
UI_REQ(WeaponSetReticleBrightness, MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA, UiRequestWeaponSetReticleBrightness)
UI_REQ(WeaponSetDefaultShootDistance, MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE, UiRequestWeaponSetDefaultShootDistance)
UI_REQ(WeaponOperateShootDistance, MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE, UiRequestWeaponOperateShootDistance)
UI_REQ(WeaponSetShootPosition, MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION, UiRequestWeaponSetShootPosition)
UI_REQ(WeaponSetShootZero, MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO, UiRequestWeaponSetShootZero)
UI_REQ_EMPTY(WeaponSaveConfig, MSG_4_REQ_RES_WEAPON_SAVE_CONFIG)

/*
 * 请求协议总清单 —— X-Macro，本文件故意没有 include guard。
 *
 * 使用前先 #define 下面几个宏，再 #include 本文件，用完 #undef。
 * 同一份清单生成：枚举、函数声明、函数定义、协议描述表，
 * 因此「消息类型码」与「载荷大小」永远出自同一行，不可能写岔。
 *
 * 只按**载荷形态**分三类，不涉及「有没有业务逻辑」：
 *
 *   UI_REQ(name, msgType, flags, PayloadType)
 *       定长载荷。描述表大小 = sizeof(PayloadType)，由清单得出，不可能写岔。
 *       具名函数由清单生成。flags 是若干 UI_IPC_REQF_* 的按位或，没有就写 0：
 *         UI_IPC_REQF_VALIDATE  组帧前先调手写的 ui_ipc_validate_<name>(payload)，
 *                               校验不过返回 ROE_FAILURE，不组帧；
 *         UI_IPC_REQF_VALUE_ARG 具名函数参数按值传递（历史签名），组帧时取局部变量地址。
 *
 *   UI_REQ_EMPTY(name, msgType)
 *       无载荷，只有 18 字节头。
 *
 *   UI_REQ_VAR(name, msgType)
 *       变长载荷（长度前缀 + 文件名内容），长度要到发送时才知道，
 *       所以描述表大小为 0，具名函数也手写。
 *
 * 注意：「按值传参」和「带校验」都不是载荷形态。PlayAdjacentMediaFile 的载荷
 * 就是一个定长 ROE_U8；CameraExposure 的载荷是定长结构体，只是多一次校验。
 * 两者都归 UI_REQ，用 flags 表达差别，因此分类仍然只有定长 / 空 / 变长三类。
 *
 * 新增一种请求：只在本文件加一行。声明、定义、描述表会自动跟上。
 * UI_REQ_VAR 项必须用具名函数，ui_ipc_request() 表驱动入口对它们拒绝，
 * 因为变长载荷不是一个 const void * 能描述的。
 */

/* ---- 系统、视频与网络 ---- */
UI_REQ(Register, MSG_4_REQ_RES_LOG_IN_OUT, 0, UiRequestRegister)
UI_REQ_EMPTY(ExitMenu, MSG_4_REQ_RES_EXIT_MENU_MODE)
UI_REQ(Time, MSG_4_REQ_RES_SET_SYSTEM_TIME, 0, UiRequestSetSystemTime)
UI_REQ(ObserveMode, MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING, 0, UiRequestSwitchMainObserveMode)
UI_REQ(PipObserveMode, MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING, 0, UiRequestSwitchPipObserveMode)
UI_REQ(DayNight, MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING, 0, UiRequestAdjustDayNight)
UI_REQ(RecognitionSwitch, MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH, 0, UiRequestAdjustRecognitionSwitch)
UI_REQ(CameraBrightness, MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST, 0, UiRequestAdjustCameraBrightness)
UI_REQ(InfraredBrightness, MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST, 0, UiRequestAdjustInfraredBrightness)
UI_REQ(CameraContrast, MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST, 0, UiRequestAdjustCameraContrast)
UI_REQ(InfraredContrast, MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST, 0, UiRequestAdjustInfraredContrast)
UI_REQ(FogSwitch, MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH, 0, UiRequestAdjustFogSwitch)
UI_REQ(FogIntensity, MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST, 0, UiRequestAdjustFogIntensity)
UI_REQ(CompassSwitch, MSG_4_REQ_RES_COMPASS_SWITCH, 0, UiRequestAdjustCompassSwitch)
UI_REQ(StartCompassCalibration, MSG_4_REQ_RES_COMPASS_START_CALIBRATION, 0, UiRequestStartCompassCalibration)
UI_REQ(StopCompassCalibration, MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION, 0, UiRequestStopCompassCalibration)
UI_REQ(SetCompassDeclination, MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION, 0, UiRequestSetCompassDeclination)
UI_REQ_EMPTY(SaveCompassConfig, MSG_4_REQ_RES_COMPASS_SAVE_CONFIG)
UI_REQ(GnssSwitch, MSG_4_REQ_RES_GNSS_SWITCH, 0, UiRequestAdjustGnssSwitch)
UI_REQ(GnssSystem, MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING, 0, UiRequestAdjustGnssSystem)
UI_REQ(CoordinateSystem, MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING, 0, UiRequestAdjustCoordinateSystem)
UI_REQ_EMPTY(RestoreFactory, MSG_4_REQ_RES_RESTORE_FACTORY_SETTING)
UI_REQ_EMPTY(FormatDisk, MSG_4_REQ_RES_FORMAT_DISK_PARTITION)
UI_REQ(WifiSwitch, MSG_4_REQ_RES_WIFI_SWITCH, 0, UiRequestAdjustWifiSwitch)
UI_REQ_EMPTY(GetWifiInfo, MSG_4_REQ_RES_GET_WIFI_INFO)
UI_REQ(BluetoothSwitch, MSG_4_REQ_RES_BLUETOOTH_SWITCH, 0, UiRequestAdjustBluetoothSwitch)
UI_REQ(StarFlashSwitch, MSG_4_REQ_RES_STAR_FLASH_SWITCH, 0, UiRequestAdjustStarFlashSwitch)
UI_REQ_EMPTY(GetAppVersion, MSG_4_REQ_RES_GET_VERSION_INFO)
UI_REQ(InfraredPseudoColor, MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING, 0, UiRequestAdjustInfraredPseudoColor)

/* ---- 视频、外设与系统操作 ---- */
UI_REQ(RangeFinderOperate, MSG_4_REQ_RES_RANGE_FINDER_OPERATE, 0, UiRequestRangeFinderOperate)
UI_REQ(RangeFrequency, MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST, 0, UiRequestAdjustRangeFrequency)
UI_REQ(AdjustRangeDuration, MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST, 0, UiRequestAdjustRangeDuration)
UI_REQ(PipSwitch, MSG_4_REQ_RES_PIP_SWITCH, 0, UiRequestAdjustPipSwitch)
UI_REQ(ExtendDisplaySwitch, MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH, 0, UiRequestAdjustExtendDisplaySwitch)
UI_REQ(MainDisplayBrightness, MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST, 0, UiRequestAdjustMainDisplayBrightness)
UI_REQ(MainDisplayContrast, MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST, 0, UiRequestAdjustMainDisplayContrast)
UI_REQ(VideoZoom, MSG_4_REQ_RES_VIDEO_ZOOM, 0, UiRequestAdjustVideoZoom)
UI_REQ_EMPTY(Shutdown, MSG_4_REQ_RES_SHUTDOWN)
UI_REQ_EMPTY(ExitDialogBox, MSG_4_REQ_RES_EXIT_DIALOG_BOX)
UI_REQ_EMPTY(ExitPlaybackList, MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST)
UI_REQ(PanTiltMoveControl, MSG_4_REQ_RES_PANTILT_MOVING_CONTROL, 0, UiRequestPanTiltMoveControl)
UI_REQ(PanTiltSpeedControl, MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST, 0, UiRequestPanTiltSpeedControl)
UI_REQ(InfraredSetBadPixelThreshold, MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD, 0, UiRequestInfraredSetBadPixelThreshold)
UI_REQ(InfraredBadPixelOperate, MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE, 0, UiRequestInfraredBadPixelOperate)
UI_REQ(SaveLanguageConfig, MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG, 0, UiRequestSaveLanguageConfig)
UI_REQ(InfraredHotPixelRepair, MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE, 0, UiRequestInfraredHotPixelRepair)
UI_REQ(InfraredHotspotTrackingSwitch, MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH, 0, UiRequestInfraredHotspotTrackingSwitch)
UI_REQ(InfraredScenarioMode, MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING, 0, UiRequestInfraredScenarioMode)
UI_REQ(InfraredEnhanceImage, MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST, 0, UiRequestInfraredEnhanceImage)
UI_REQ(CameraSaturation, MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST, 0, UiRequestAdjustCameraSaturation)
UI_REQ(CameraHue, MSG_4_REQ_RES_CAMERA_HUE_ADJUST, 0, UiRequestAdjustCameraHue)
UI_REQ(FreezeVideoInput, MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE, 0, UiRequestFreezeVideoInput)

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
UI_REQ(CameraExposure, MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST, UI_IPC_REQF_VALIDATE, UiRequestAdjustCameraExposure)
UI_REQ(RecordMediaFile, MSG_4_REQ_RES_RECORD_MEDIA_FILE, UI_IPC_REQF_VALIDATE, UiRequestRecordMediaFile)
UI_REQ(InfraredManualRemoveBadPixel, MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL, UI_IPC_REQF_VALIDATE, UiRequestInfraredManualRemoveBadPixel)
UI_REQ(InfraredSdNuc, MSG_4_REQ_RES_INFRARED_SD_NUC, UI_IPC_REQF_VALIDATE, UiRequestInfraredSdNuc)

/* ---- 用户配置 ---- */
UI_REQ_EMPTY(GetUserCommonConfig, MSG_4_REQ_RES_GET_USER_COMMON_CONFIG)
UI_REQ(SetUserCommonConfig, MSG_4_REQ_RES_SET_USER_COMMON_CONFIG, 0, UiRequestSetUserCommonConfig)
UI_REQ_EMPTY(GetUserMediaConfig, MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG)
UI_REQ(SetUserMediaConfig, MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG, 0, UiRequestSetUserMediaConfig)

/* ---- 媒体文件 ---- */
UI_REQ_EMPTY(StopMediaFilePlay, MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY)
UI_REQ(GetMediaFileList, MSG_4_REQ_RES_GET_MEDIA_FILE_LIST, UI_IPC_REQF_VALIDATE, UiRequestGetMediaFileList)
UI_REQ(PlayAdjacentMediaFile, MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE, UI_IPC_REQF_VALUE_ARG, ROE_U8)
UI_REQ_VAR(DeleteMediaFile, MSG_4_REQ_RES_DEL_MEDIA_FILE)
UI_REQ_VAR(PlayMediaFile, MSG_4_REQ_RES_PLAY_MEDIA_FILE)

/* ---- 分划（reticle） ---- */
UI_REQ(SetReticleCommonConfig, MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG, 0, UiRequestSetReticleCommonConfig)
UI_REQ(WeaponMarkConfigOperate, MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG, 0, UiRequestWeaponMarkConfigOperate)
UI_REQ(WeaponSetReticleStyle, MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE, 0, UiRequestWeaponSetReticleStyle)
UI_REQ(WeaponSetReticleColor, MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR, 0, UiRequestWeaponSetReticleColor)
UI_REQ(WeaponSetReticleBrightness, MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA, 0, UiRequestWeaponSetReticleBrightness)
UI_REQ(WeaponSetDefaultShootDistance, MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE, 0, UiRequestWeaponSetDefaultShootDistance)
UI_REQ(WeaponOperateShootDistance, MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE, 0, UiRequestWeaponOperateShootDistance)
UI_REQ(WeaponSetShootPosition, MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION, 0, UiRequestWeaponSetShootPosition)
UI_REQ(WeaponSetShootZero, MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO, 0, UiRequestWeaponSetShootZero)
UI_REQ_EMPTY(WeaponSaveConfig, MSG_4_REQ_RES_WEAPON_SAVE_CONFIG)

/*
 * 【编解码层｜入站校验实现】收包 -> [本文件校验] -> 解码 -> 派发。
 * 仅 UI 线程调用（dispatcher 内），全部为只读纯函数，不改帧内容。
 * 校验策略（详见 ui_ipc_validate_message）：
 *   外层长度自洽 -> 帧头版本/类型匹配 -> 按消息号查最小尺寸 ->
 *   定长消息要求"恰好等于"、变长消息逐段核长且"恰好用尽"。
 * 严格等长（而非 >=）是有意为之：固件多发一个字节也说明双端协议不一致，
 * 必须丢弃而不是带病解析。
 */
#include "ui/ipc/codec/validator.h"
#include "ui/base/log.h"
/* 顺带引入全部 wire 尺寸的编译期断言：任何构建本文件的路径都受护栏保护。 */
#include "ui/ipc/protocol/protocol_static_asserts.h"

#include <stdio.h>

static void format_hex_preview(const ROE_U8 * bytes, ROE_SIZE len,
                               ROE_SIZE max_bytes, char * out, size_t out_size)
{
    if(out == NULL || out_size == 0U) return;
    out[0] = '\0';
    if(bytes == NULL || len == 0U) return;

    ROE_SIZE limit = len < max_bytes ? len : max_bytes;
    size_t pos = 0U;
    for(ROE_SIZE i = 0; i < limit; i++) {
        int written = snprintf(out + pos, out_size - pos,
                               i == 0U ? "%02x" : " %02x",
                               (unsigned)bytes[i]);
        if(written < 0 || (size_t)written >= out_size - pos) {
            pos = out_size - 1U;
            break;
        }
        pos += (size_t)written;
    }
    if(len > limit && pos + 4U < out_size) {
        (void)snprintf(out + pos, out_size - pos, " ...");
    }
}

typedef struct {
    ROE_SL first_type;
    ROE_SL end_type;
} msg_type_range_t;

/* 合法消息号 = 落在任一半开区间 [OFFSET, BUTT) 内。
 * 枚举段与段之间的"空洞"值一律拒绝，防止伪造/越界消息号进入 switch。 */
static const msg_type_range_t s_req_res_ranges[] = {
    {MSG_4_REQ_RES_SYSTEM_GENERAL_OFFSET, MSG_4_REQ_RES_SYSTEM_GENERAL_BUTT},
    {MSG_4_REQ_RES_SYSTEM_CONFIG_OFFSET, MSG_4_REQ_RES_SYSTEM_CONFIG_BUTT},
    {MSG_4_REQ_RES_SYSTEM_USER_INTERFACE_OFFSET, MSG_4_REQ_RES_SYSTEM_USER_INTERFACE_BUTT},
    {MSG_4_REQ_RES_RETICLE_GENERAL_OFFSET, MSG_4_REQ_RES_RETICLE_GENERAL_BUTT},
    {MSG_4_REQ_RES_VIDEO_OUTPUT_OFFSET, MSG_4_REQ_RES_VIDEO_OUTPUT_BUTT},
    {MSG_4_REQ_RES_VIDEO_INPUT_GENERAL_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_GENERAL_BUTT},
    {MSG_4_REQ_RES_VIDEO_INPUT_CAMERA_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_CAMERA_BUTT},
    {MSG_4_REQ_RES_VIDEO_INPUT_LOW_LIGHT_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_LOW_LIGHT_BUTT},
    {MSG_4_REQ_RES_VIDEO_INPUT_INFRARED_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_INFRARED_BUTT},
    {MSG_4_REQ_RES_VIDEO_INPUT_REMOTE_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_REMOTE_BUTT},
    {MSG_4_REQ_RES_AUDIO_GENERAL_OFFSET, MSG_4_REQ_RES_AUDIO_BUTT},
    {MSG_4_REQ_RES_MEDIA_FILE_OFFSET, MSG_4_REQ_RES_MEDIA_FILE_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_USB_OFFSET, MSG_4_REQ_RES_PERIPHERAL_USB_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_NETWORK_OFFSET, MSG_4_REQ_RES_PERIPHERAL_NETWORK_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_CAMERA_MODULE_OFFSET, MSG_4_REQ_RES_PERIPHERAL_CAMERA_MODULE_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_LOW_LIGHT_MODULE_OFFSET, MSG_4_REQ_RES_PERIPHERAL_LOW_LIGHT_MODULE_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_INFRARED_MODULE_OFFSET, MSG_4_REQ_RES_PERIPHERAL_INFRARED_MODULE_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_REMOTE_VIDEO_MODULE_OFFSET, MSG_4_REQ_RES_PERIPHERAL_REMOTE_VIDEO_MODULE_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_COMPASS_OFFSET, MSG_4_REQ_RES_PERIPHERAL_COMPASS_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_GNSS_OFFSET, MSG_4_REQ_RES_PERIPHERAL_GNSS_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_RANGE_FINDER_OFFSET, MSG_4_REQ_RES_PERIPHERAL_RANGE_FINDER_BUTT},
    {MSG_4_REQ_RES_PERIPHERAL_PANTILT_OFFSET, MSG_4_REQ_RES_PERIPHERAL_PANTILT_BUTT},
};

static const msg_type_range_t s_notify_ranges[] = {
    {MSG_4_NOTIFY_SYSTEM_OFFSET, MSG_4_NOTIFY_SYSTEM_BUTT},
    {MSG_4_NOTIFY_RETICLE_OFFSET, MSG_4_NOTIFY_RETICLE_BUTT},
    {MSG_4_NOTIFY_VIDEO_OUTPUT_OFFSET, MSG_4_NOTIFY_VIDEO_OUTPUT_BUTT},
    {MSG_4_NOTIFY_VIDEO_INPUT_OFFSET, MSG_4_NOTIFY_VIDEO_INPUT_BUTT},
    {MSG_4_NOTIFY_AUDIO_OFFSET, MSG_4_NOTIFY_AUDIO_BUTT},
    {MSG_4_NOTIFY_MEDIA_FILE_OFFSET, MSG_4_NOTIFY_MEDIA_FILE_BUTT},
    {MSG_4_NOTIFY_PERIPHERAL_GENERAL_OFFSET, MSG_4_NOTIFY_PERIPHERAL_GENERAL_BUTT},
    {MSG_4_NOTIFY_PERIPHERAL_NETWORK_OFFSET, MSG_4_NOTIFY_PERIPHERAL_NETWORK_BUTT},
    {MSG_4_NOTIFY_PERIPHERAL_CAMERA_MODULE_OFFSET, MSG_4_NOTIFY_PERIPHERAL_CAMERA_MODULE_BUTT},
    {MSG_4_NOTIFY_PERIPHERAL_INFRARED_MODULE_OFFSET, MSG_4_NOTIFY_PERIPHERAL_INFRARED_MODULE_BUTT},
    {MSG_4_NOTIFY_PERIPHERAL_COMPASS_OFFSET, MSG_4_NOTIFY_PERIPHERAL_COMPASS_BUTT},
    {MSG_4_NOTIFY_PERIPHERAL_GNSS_OFFSET, MSG_4_NOTIFY_PERIPHERAL_GNSS_BUTT},
    {MSG_4_NOTIFY_PERIPHERAL_RANGE_FINDER_OFFSET, MSG_4_NOTIFY_PERIPHERAL_RANGE_FINDER_BUTT},
    {MSG_4_NOTIFY_PERIPHERAL_PANTILT_OFFSET, MSG_4_NOTIFY_PERIPHERAL_PANTILT_BUTT},
};

static int in_ranges(ROE_SL msg_type, const msg_type_range_t * ranges, ROE_SIZE count)
{
    for(ROE_SIZE i = 0; i < count; i++) {
        if(msg_type >= ranges[i].first_type && msg_type < ranges[i].end_type) return 1;
    }
    return 0;
}

/* 查响应最小尺寸（= 定长部分 sizeof，变长尾另行核长）。
 * known 出参区分"类型未知"与"尺寸为 0"两种情况：区间命中但 switch
 * 漏配新消息时 known 置 0，同样整帧拒绝——新增响应必须同步补此表，
 * 否则会被静默丢弃（fail-closed 设计）。 */
static ROE_SIZE response_min_size(ROE_SL msg_type, int * known)
{
    *known = in_ranges(msg_type, s_req_res_ranges, sizeof(s_req_res_ranges) / sizeof(s_req_res_ranges[0]));
    if(!*known) return 0U;

    switch(msg_type) {
    case MSG_4_REQ_RES_LOG_IN_OUT: return sizeof(UiResponseRegister);
    case MSG_4_REQ_RES_SHUTDOWN: return sizeof(UiResponseShutdown);
    case MSG_4_REQ_RES_GET_VERSION_INFO: return sizeof(UiResponseGetAppVersion);
    case MSG_4_REQ_RES_SET_SYSTEM_TIME: return sizeof(UiResponseSetSystemTime);
    case MSG_4_REQ_RES_FORMAT_DISK_PARTITION: return sizeof(UiResponseFormatDisk);
    case MSG_4_REQ_RES_RESTORE_FACTORY_SETTING: return sizeof(UiResponseRestoreFactory);
    case MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG: return sizeof(UiResponseSaveLanguageConfig);
    case MSG_4_REQ_RES_GET_USER_COMMON_CONFIG: return sizeof(UiResponseGetUserCommonConfig);
    case MSG_4_REQ_RES_SET_USER_COMMON_CONFIG: return sizeof(UiResponseSetUserCommonConfig);
    case MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG: return sizeof(UiResponseGetUserMediaConfig);
    case MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG: return sizeof(UiResponseSetUserMediaConfig);
    case MSG_4_REQ_RES_EXIT_MENU_MODE: return sizeof(UiResponseExitMenu);
    case MSG_4_REQ_RES_EXIT_DIALOG_BOX: return sizeof(UiResponseExitDialogBox);
    case MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG: return sizeof(UiResponseSetReticleCommonConfig);
    case MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE: return sizeof(UiResponseWeaponSetReticleStyle);
    case MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR: return sizeof(UiResponseWeaponSetReticleColor);
    case MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA: return sizeof(UiResponseWeaponSetReticleBrightness);
    case MSG_4_REQ_RES_WEAPON_SAVE_CONFIG: return sizeof(UiResponseWeaponSaveConfig);
    case MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG: return sizeof(UiResponseWeaponMarkConfigOperate);
    case MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE: return sizeof(UiResponseWeaponSetDefaultShootDistance);
    case MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE: return sizeof(UiResponseWeaponOperateShootDistance);
    case MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION: return sizeof(UiResponseWeaponSetShootPosition);
    case MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO: return sizeof(UiResponseWeaponSetShootZero);
    case MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA: return sizeof(UiResponseGetVideoOutputParameters);
    case MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST: return sizeof(UiResponseAdjustMainDisplayBrightness);
    case MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST: return sizeof(UiResponseAdjustMainDisplayContrast);
    case MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH: return sizeof(UiResponseAdjustExtendDisplaySwitch);
    case MSG_4_REQ_RES_PIP_SWITCH: return sizeof(UiResponseAdjustPipSwitch);
    case MSG_4_REQ_RES_VIDEO_ZOOM: return sizeof(UiResponseAdjustVideoZoom);
    case MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE: return sizeof(UiResponseFreezeVideoInput);
    case MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH: return sizeof(UiResponseAdjustRecognitionSwitch);
    case MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA: return sizeof(UiResponseGetVideoInputParameters);
    case MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING: return sizeof(UiResponseSwitchMainObserveMode);
    case MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING: return sizeof(UiResponseSwitchPipObserveMode);
    case MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA: return sizeof(UiResponseGetVideoInputCameraParameters);
    case MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING: return sizeof(UiResponseAdjustDayNight);
    case MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST: return sizeof(UiResponseAdjustCameraBrightness);
    case MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST: return sizeof(UiResponseAdjustCameraContrast);
    case MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST: return sizeof(UiResponseAdjustCameraSaturation);
    case MSG_4_REQ_RES_CAMERA_HUE_ADJUST: return sizeof(UiResponseAdjustCameraHue);
    case MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH: return sizeof(UiResponseAdjustFogSwitch);
    case MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST: return sizeof(UiResponseAdjustFogIntensity);
    case MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST: return sizeof(UiResponseAdjustCameraExposure);
    case MSG_4_REQ_RES_GET_CAMERA_EXPOSURE_INFO: return sizeof(UiResponseGetCameraExposureInfo);
    case MSG_4_REQ_RES_CAMERA_IMAGE_ENHANCE_ADJUST: return sizeof(UiResponseAdjustCameraImageEnhance);
    case MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA: return sizeof(UiResponseGetVideoInputLowLightParameters);
    case MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA: return sizeof(UiResponseGetVideoInputInfraredParameters);
    case MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING: return sizeof(UiResponseAdjustInfraredPseudoColor);
    case MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST: return sizeof(UiResponseAdjustInfraredBrightness);
    case MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST: return sizeof(UiResponseAdjustInfraredContrast);
    case MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST: return sizeof(UiResponseInfraredEnhanceImage);
    case MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING: return sizeof(UiResponseInfraredScenarioMode);
    case MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH: return sizeof(UiResponseInfraredHotspotTrackingSwitch);
    case MSG_4_REQ_RES_GET_VIDEO_INPUT_REMOTE_PARA: return sizeof(UiResponseGetVideoInputRemoteParameters);
    case MSG_4_REQ_RES_GET_AUDIO_PARA: return sizeof(UiResponseGetAudioParameters);
    case MSG_4_REQ_RES_CAPTURE_MEDIA_FILE: return sizeof(UiResponseCaptureMediaFile);
    case MSG_4_REQ_RES_RECORD_MEDIA_FILE: return sizeof(UiResponseRecordMediaFile);
    case MSG_4_REQ_RES_GET_MEDIA_FILE_LIST: return sizeof(UiResponseGetMediaFileList);
    case MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST: return sizeof(UiResponseExitPlaybackList);
    case MSG_4_REQ_RES_DEL_MEDIA_FILE: return sizeof(UiResponseDeleteMediaFile);
    case MSG_4_REQ_RES_PLAY_MEDIA_FILE: return sizeof(UiResponsePlayMediaFile);
    case MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE: return sizeof(UiResponsePlayAdjacentMediaFile);
    case MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY: return sizeof(UiResponseStopMediaFilePlay);
    case MSG_4_REQ_RES_GET_PERIPHERAL_USB_PARA: return sizeof(UiResponseGetPeripheralUsbParameters);
    case MSG_4_REQ_RES_GET_PERIPHERAL_NETWORK_PARA: return sizeof(UiResponseGetPeripheralNetworkParameters);
    case MSG_4_REQ_RES_WIFI_SWITCH: return sizeof(UiResponseAdjustWifiSwitch);
    case MSG_4_REQ_RES_GET_WIFI_INFO: return sizeof(UiResponseGetWifiInfo);
    case MSG_4_REQ_RES_BLUETOOTH_SWITCH: return sizeof(UiResponseAdjustBluetoothSwitch);
    case MSG_4_REQ_RES_STAR_FLASH_SWITCH: return sizeof(UiResponseAdjustStarFlashSwitch);
    case MSG_4_REQ_RES_GET_PERIPHERAL_CAMERA_MODULE_PARA: return sizeof(UiResponseGetPeripheralCameraModuleParameters);
    case MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA: return sizeof(UiResponseGetPeripheralLowLightModuleParameters);
    case MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA: return sizeof(UiResponseGetPeripheralInfraredModuleParameters);
    case MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL: return sizeof(UiResponseInfraredManualRemoveBadPixel);
    case MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD: return sizeof(UiResponseInfraredSetBadPixelThreshold);
    case MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE: return sizeof(UiResponseInfraredBadPixelOperate);
    case MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE: return sizeof(UiResponseInfraredHotPixelRepair);
    case MSG_4_REQ_RES_INFRARED_SD_NUC: return sizeof(UiResponseInfraredSdNuc);
    case MSG_4_REQ_RES_GET_PERIPHERAL_REMOTE_VIDEO_MODULE_PARA: return sizeof(UiResponseGetPeripheralRemoteVideoModuleParameters);
    case MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA: return sizeof(UiResponseGetPeripheralCompassParameters);
    case MSG_4_REQ_RES_COMPASS_SWITCH: return sizeof(UiResponseAdjustCompassSwitch);
    case MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION: return sizeof(UiResponseSetCompassDeclination);
    case MSG_4_REQ_RES_COMPASS_SAVE_CONFIG: return sizeof(UiResponseSaveCompassConfig);
    case MSG_4_REQ_RES_COMPASS_START_CALIBRATION: return sizeof(UiResponseStartCompassCalibration);
    case MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION: return sizeof(UiResponseStopCompassCalibration);
    case MSG_4_REQ_RES_GET_PERIPHERAL_GNSS_PARA: return sizeof(UiResponseGetPeripheralGnssParameters);
    case MSG_4_REQ_RES_GNSS_SWITCH: return sizeof(UiResponseAdjustGnssSwitch);
    case MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING: return sizeof(UiResponseAdjustGnssSystem);
    case MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING: return sizeof(UiResponseAdjustCoordinateSystem);
    case MSG_4_REQ_RES_GET_PERIPHERAL_RANGE_FINDER_PARA: return sizeof(UiResponseGetPeripheralRangeFinderParameters);
    case MSG_4_REQ_RES_RANGE_FINDER_OPERATE: return sizeof(UiResponseRangeFinderOperate);
    case MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST: return sizeof(UiResponseAdjustRangeFrequency);
    case MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST: return sizeof(UiResponseAdjustRangeDuration);
    case MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA: return sizeof(UiResponseGetPeripheralPanTiltParameters);
    case MSG_4_REQ_RES_PANTILT_MOVING_CONTROL: return sizeof(UiResponsePanTiltMoveControl);
    case MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST: return sizeof(UiResponsePanTiltSpeedControl);
    default:
        *known = 0;
        return 0U;
    }
}

/* 查通知最小尺寸，known 语义同 response_min_size。 */
static ROE_SIZE notify_min_size(ROE_SL msg_type, int * known)
{
    *known = in_ranges(msg_type, s_notify_ranges, sizeof(s_notify_ranges) / sizeof(s_notify_ranges[0]));
    if(!*known) return 0U;

    switch(msg_type) {
    case MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO: return sizeof(UiNotificationDeviceInitConfig);
    case MSG_4_NOTIFY_RESOURCE_PATH_INFO: return sizeof(UiNotificationResourcePathInfo);
    case MSG_4_NOTIFY_KEY_EVENT_INFO: return sizeof(UiNotificationKeyEventInfo);
    case MSG_4_NOTIFY_MAIN_MENU_OPERATE: return sizeof(UiNotificationMainMenuOperate);
    case MSG_4_NOTIFY_DIALOG_BOX_DISP: return sizeof(UiNotificationDialogBoxDisplay);
    case MSG_4_NOTIFY_RETICLE_OVERALL_INFO: return sizeof(UiNotificationReticleOverallInfo);
    case MSG_4_NOTIFY_RETICLE_INFO_UPDATING: return sizeof(UiNotificationReticleInfoUpdate);
    case MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH: return sizeof(UiNotificationOsdShowSwitch);
    case MSG_4_NOTIFY_MAIN_DISPLAY_STATUS: return sizeof(UiNotificationMainDisplayStatus);
    case MSG_4_NOTIFY_VIDEO_ZOOM_INFO: return sizeof(UiNotificationVideoZoomInfo);
    case MSG_4_NOTIFY_VIDEO_OUTPUT_FREEZING: return sizeof(UiNotificationVideoOutputFreezing);
    case MSG_4_NOTIFY_VIDEO_OUTPUT_MIRROR_FLIP: return sizeof(UiNotificationVideoOutputMirrorFlip);
    case MSG_4_NOTIFY_VIDEO_OUTPUT_ROTATING: return sizeof(UiNotificationVideoOutputRotating);
    case MSG_4_NOTIFY_VIDEO_INPUT_DEVICE_STATUS: return sizeof(UiNotificationVideoInputDeviceStatus);
    case MSG_4_NOTIFY_OBSERVE_MODE: return sizeof(UiNotificationObserveMode);
    case MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE: return sizeof(UiNotificationInfraredPseudoColorMode);
    case MSG_4_NOTIFY_CAPTURE_STATUS: return sizeof(UiNotificationCaptureStatus);
    case MSG_4_NOTIFY_RECORD_STATUS: return sizeof(UiNotificationRecordStatus);
    case MSG_4_NOTIFY_MEDIA_FILE_PLAY_OPERATE: return sizeof(UiNotificationMediaFilePlayOperate);
    case MSG_4_NOTIFY_DEVICE_ABILITY: return sizeof(UiNotificationDeviceAbility);
    case MSG_4_NOTIFY_DEVICE_STATUS: return sizeof(UiNotificationDeviceStatus);
    case MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO: return sizeof(UiNotificationPeripheralSelfTestInfo);
    case MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO: return sizeof(UiNotificationPeripheralRealTimeInfo);
    case MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO: return sizeof(UiNotificationPeripheralBatteryInfo);
    case MSG_4_NOTIFY_CAMERA_MODULE_AUXILIARY_LIGHTING: return sizeof(UiNotificationAuxiliaryLighting);
    case MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD: return sizeof(UiNotificationInfraredBadPixelThreshold);
    case MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM: return sizeof(UiNotificationInfraredBadPixelCount);
    case MSG_4_NOTIFY_INFRARED_HOT_PIXEL_REPAIRED_CORRECTED_VALUE: return sizeof(UiNotificationInfraredHotPixelRepairCorrection);
    case MSG_4_NOTIFY_COMPASS_DATA: return sizeof(UiNotificationCompassData);
    case MSG_4_NOTIFY_MAGNETIC_DECLINATION: return sizeof(UiNotificationInitialMagneticDeclination);
    case MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE: return sizeof(UiNotificationCompassCalibrationScore);
    case MSG_4_NOTIFY_GNSS_DATA: return sizeof(UiNotificationGnssData);
    case MSG_4_NOTIFY_RANGE_FINDER_STATUS: return sizeof(UiNotificationRangeFinderStatus);
    case MSG_4_NOTIFY_RANGE_DATA: return sizeof(UiNotificationRangeData);
    case MSG_4_NOTIFY_RANGE_COUNT_DOWN: return sizeof(UiNotificationRangeCountdown);
    case MSG_4_NOTIFY_PANTILT_HORIZONTAL_ANGLE: return sizeof(UiNotificationPanTiltHorizontalAngle);
    case MSG_4_NOTIFY_PANTILT_VERTICAL_ANGLE: return sizeof(UiNotificationPanTiltVerticalAngle);
    case MSG_4_NOTIFY_PANTILT_HORIZONTAL_RUNNING_STATUS: return sizeof(UiNotificationPanTiltHorizontalRunningStatus);
    case MSG_4_NOTIFY_PANTILT_VERTICAL_RUNNING_STATUS: return sizeof(UiNotificationPanTiltVerticalRunningStatus);
    case MSG_4_NOTIFY_PANTILT_OPERATE_INFO: return sizeof(UiNotificationPanTiltOperateInfo);
    default:
        *known = 0;
        return 0U;
    }
}

/* 逐段核对 length-prefixed 字符串（1B 长度 + 内容，长度含 '\0'）：
 * 每步先确认剩余字节够读，防截断帧越界；最后必须恰好消费到帧尾，
 * 多余尾字节同样判非法。注意：只核对长度边界与耗尽字节，不检查末字节
 * '\0'（由 decoder.c 兜底截断补 '\0'）。fixed_size 为变长尾之前的定长头尺寸。 */
static ROE_S32 validate_length_prefixed_strings(const ROE_U8 * data,
                                                ROE_SIZE data_len,
                                                ROE_SIZE fixed_size,
                                                ROE_U8 string_count)
{
    ROE_SIZE offset = fixed_size;
    for(ROE_U8 i = 0; i < string_count; i++) {
        if(offset > data_len || data_len - offset < sizeof(ROE_U8)) return ROE_FAILURE;
        ROE_SIZE str_len = data[offset++];
        if(str_len > data_len - offset) return ROE_FAILURE;
        offset += str_len;
    }
    return offset == data_len ? ROE_SUCCESS : ROE_FAILURE;
}

/* 逐条核对媒体列表变长尾：每条 18B UiMediaFileInfo + nameLength 字节文件名。
 * 先限 fileCount ≤ 12（防超大计数驱动循环越界），再逐条边界检查，
 * 最终要求恰好用尽整帧（不检查末字节 '\0'，由 decoder.c 兜底截断补 '\0'）。 */
static ROE_S32 validate_media_items(const ROE_U8 * data,
                                    ROE_SIZE data_len,
                                    ROE_SIZE fixed_size,
                                    ROE_U8 file_count)
{
    if(file_count > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE || fixed_size > data_len) {
        return ROE_FAILURE;
    }
    ROE_SIZE offset = fixed_size;
    for(ROE_U8 i = 0; i < file_count; i++) {
        if(data_len - offset < sizeof(UiMediaFileInfo)) return ROE_FAILURE;
        const UiMediaFileInfo * info = (const UiMediaFileInfo *)(data + offset);
        ROE_SIZE item_size = sizeof(UiMediaFileInfo) + (ROE_SIZE)info->nameLength;
        if(item_size > data_len - offset) return ROE_FAILURE;
        offset += item_size;
    }
    return offset == data_len ? ROE_SUCCESS : ROE_FAILURE;
}

/* 逐条核对分划更新变长尾：条目数来自帧内 reticleCount（S8），
 * 负值或 >3 直接拒绝，其余逻辑与 validate_media_items 相同
 * （只核对长度边界与耗尽字节，不检查末字节 '\0'，由 decoder.c 兜底截断补 '\0'）。 */
static ROE_S32 validate_reticle_items(const ROE_U8 * data, ROE_SIZE data_len)
{
    const ROE_SIZE fixed_size = sizeof(UiNotificationReticleInfoUpdate);
    if(fixed_size > data_len) return ROE_FAILURE;

    const UiNotificationReticleInfoUpdate * update = (const UiNotificationReticleInfoUpdate *)data;
    if(update->reticleCount < 0 || (ROE_U8)update->reticleCount > UI_MAX_DIVIDING_PLATES_NUM) {
        return ROE_FAILURE;
    }

    ROE_SIZE offset = fixed_size;
    for(ROE_S8 i = 0; i < update->reticleCount; i++) {
        if(data_len - offset < sizeof(UiReticleEntry)) return ROE_FAILURE;
        const UiReticleEntry * entry = (const UiReticleEntry *)(data + offset);
        ROE_SIZE item_size = sizeof(UiReticleEntry) + (ROE_SIZE)entry->nameLength;
        if(item_size > data_len - offset) return ROE_FAILURE;
        offset += item_size;
    }
    return offset == data_len ? ROE_SUCCESS : ROE_FAILURE;
}

/*
 * 入站帧总校验入口（UI 线程，dispatcher 每帧必经）。
 * 校验顺序：
 *   1) 外层：received_bytes 落在 [4, sizeof(UiIpcRawData)]；
 *   2) dataLength 与实收字节自洽（防截断/拼接帧），且 ≥18B 帧头；
 *   3) 帧头 version 必须等于 UI_IPC_MESSAGE_VERSION（版本兼容闸门），
 *      concreteMsgType 必须匹配外层消息号低 8 位（防错位帧）；
 *   4) 按 0x03/0x02 前缀分别查响应/通知尺寸表，未知类型拒绝；
 *   5) 变长消息逐段精确核长且恰好耗尽字节（不检查末字节 '\0'，由 decoder.c
 *      兜底截断补 '\0'）；定长消息要求 actual_len == min_size；
 *   6) 对 MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO 额外校验枚举上界
 *      （language <= 3 且 satelliteSystem <= 3）。
 * 返回 ROE_SUCCESS 后，下游可安全把 data 强转为对应 wire 结构体。
 */
ROE_S32 ui_ipc_validate_message(ROE_SL msgType,
                                const UiIpcRawData * raw_data,
                                ROE_SIZE received_bytes)
{
    if(raw_data == NULL || received_bytes < sizeof(raw_data->dataLength) ||
       received_bytes > sizeof(*raw_data)) {
        UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:bounds raw:%s bytes:%u range:[%u,%u]",
                    (unsigned long)msgType,
                    raw_data == NULL ? "NULL" : "ok",
                    (unsigned)received_bytes,
                    (unsigned)sizeof(raw_data->dataLength),
                    (unsigned)sizeof(*raw_data));
        return ROE_FAILURE;
    }

    ROE_SIZE actual_len = received_bytes - sizeof(raw_data->dataLength);
    if(raw_data->dataLength < 0 || (ROE_SIZE)raw_data->dataLength != actual_len ||
       actual_len > sizeof(raw_data->data) || actual_len < sizeof(UiIpcMessageHeader)) {
        char hex_buf[220];
        format_hex_preview(raw_data->data, actual_len, 64U, hex_buf, sizeof(hex_buf));
        UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:dataLength bytes:%u dataLen:%d actual:%u minHdr:%u data:[%s]",
                    (unsigned long)msgType,
                    (unsigned)received_bytes,
                    raw_data->dataLength,
                    (unsigned)actual_len,
                    (unsigned)sizeof(UiIpcMessageHeader),
                    hex_buf);
        return ROE_FAILURE;
    }

    const UiIpcMessageHeader * header = (const UiIpcMessageHeader *)raw_data->data;
    if(header->version != UI_IPC_MESSAGE_VERSION) {
        UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:version got:%u expect:%u bytes:%u",
                    (unsigned long)msgType,
                    (unsigned)header->version,
                    (unsigned)UI_IPC_MESSAGE_VERSION,
                    (unsigned)received_bytes);
        return ROE_FAILURE;
    }
    if(header->concreteMsgType != ui_ipc_concrete_type(msgType)) {
        UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:concreteMsgType got:0x%02x expect:0x%02x bytes:%u",
                    (unsigned long)msgType,
                    (unsigned)header->concreteMsgType,
                    (unsigned)ui_ipc_concrete_type(msgType),
                    (unsigned)received_bytes);
        return ROE_FAILURE;
    }

    int known = 0;
    /* 0x03xxxxxx 为响应，其余（0x02xxxxxx）为通知 */
    ROE_SIZE min_size = (msgType >= MSG_4_REQ_RES_INIT)
                            ? response_min_size(msgType, &known)
                            : notify_min_size(msgType, &known);
    if(!known) {
        char hex_buf[220];
        format_hex_preview(raw_data->data, actual_len, 64U, hex_buf, sizeof(hex_buf));
        UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:unknown_msg_type actual:%u data:[%s]",
                    (unsigned long)msgType,
                    (unsigned)actual_len,
                    hex_buf);
        return ROE_FAILURE;
    }
    if(actual_len < min_size) {
        char hex_buf[220];
        format_hex_preview(raw_data->data, actual_len, 64U, hex_buf, sizeof(hex_buf));
        UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:too_short actual:%u min:%u data:[%s]",
                    (unsigned long)msgType,
                    (unsigned)actual_len,
                    (unsigned)min_size,
                    hex_buf);
        return ROE_FAILURE;
    }

    switch(msgType) {
    case MSG_4_REQ_RES_GET_VERSION_INFO: {
        const UiResponseGetAppVersion * res = (const UiResponseGetAppVersion *)raw_data->data;
        ROE_SIZE needed = sizeof(UiResponseGetAppVersion) + (ROE_SIZE)res->versionLength;
        if(needed != actual_len) {
            UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:version_len actual:%u need:%u versionLen:%u",
                        (unsigned long)msgType,
                        (unsigned)actual_len,
                        (unsigned)needed,
                        (unsigned)res->versionLength);
            return ROE_FAILURE;
        }
        return ROE_SUCCESS;
    }
    case MSG_4_REQ_RES_GET_WIFI_INFO: {
        ROE_S32 rc = validate_length_prefixed_strings(raw_data->data, actual_len,
                                                      sizeof(UiResponseGetWifiInfo), 3U);
        if(rc != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:wifi_strings actual:%u",
                        (unsigned long)msgType, (unsigned)actual_len);
        }
        return rc;
    }
    case MSG_4_REQ_RES_GET_MEDIA_FILE_LIST: {
        const UiResponseGetMediaFileList * res = (const UiResponseGetMediaFileList *)raw_data->data;
        ROE_S32 rc = validate_media_items(raw_data->data, actual_len,
                                          sizeof(UiResponseGetMediaFileList), res->fileCount);
        if(rc != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:media_items actual:%u fileCount:%u",
                        (unsigned long)msgType, (unsigned)actual_len, (unsigned)res->fileCount);
        }
        return rc;
    }
    case MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO: {
        if(actual_len != min_size) {
            UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:size_mismatch actual:%u expect:%u",
                        (unsigned long)msgType, (unsigned)actual_len, (unsigned)min_size);
            return ROE_FAILURE;
        }
        const UiNotificationDeviceInitConfig * cfg =
            (const UiNotificationDeviceInitConfig *)raw_data->data;
        /* 卫星制式枚举上界为 3；language 为动态外置语言包 ID（u8: 0..255），由产品层按已装包回退 */
        if(cfg->satelliteSystem > 3U) {
            UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:init_cfg_enum lang:%u sat:%u",
                        (unsigned long)msgType,
                        (unsigned)cfg->language,
                        (unsigned)cfg->satelliteSystem);
            return ROE_FAILURE;
        }
        return ROE_SUCCESS;
    }
    case MSG_4_NOTIFY_RESOURCE_PATH_INFO: {
        ROE_S32 rc = validate_length_prefixed_strings(raw_data->data, actual_len,
                                                      sizeof(UiNotificationResourcePathInfo), 4U);
        if(rc != ROE_SUCCESS) {
            char hex_buf[220];
            format_hex_preview(raw_data->data, actual_len, 64U, hex_buf, sizeof(hex_buf));
            UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:resource_paths actual:%u data:[%s]",
                        (unsigned long)msgType, (unsigned)actual_len, hex_buf);
        }
        return rc;
    }
    case MSG_4_NOTIFY_RETICLE_INFO_UPDATING: {
        ROE_S32 rc = validate_reticle_items(raw_data->data, actual_len);
        if(rc != ROE_SUCCESS) {
            const UiNotificationReticleInfoUpdate * upd =
                (const UiNotificationReticleInfoUpdate *)raw_data->data;
            UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:reticle_items actual:%u count:%d",
                        (unsigned long)msgType, (unsigned)actual_len, (int)upd->reticleCount);
        }
        return rc;
    }
    default:
        if(actual_len != min_size) {
            char hex_buf[220];
            format_hex_preview(raw_data->data, actual_len, 64U, hex_buf, sizeof(hex_buf));
            UI_LOG_WARN("[IPC][VALIDATE] reject type:0x%lx reason:size_mismatch actual:%u expect:%u data:[%s]",
                        (unsigned long)msgType,
                        (unsigned)actual_len,
                        (unsigned)min_size,
                        hex_buf);
            return ROE_FAILURE;
        }
        return ROE_SUCCESS;
    }
}

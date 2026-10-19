//
// Created by jinxing on 2026/2/11.
//

#include "ui_ipc_request_sender.h"
#include "ui_ipc_request_internal.h"

ROE_S32 UiIpcSendRangeFinderOperateRequest(ROE_S32 msg_queue_id, UiRequestRangeFinderOperate * range_finder_operation)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_RANGE_FINDER_OPERATE,
                         range_finder_operation,
                         sizeof(UiRequestRangeFinderOperate),
                         ROE_NULL);
}

ROE_S32 UiIpcSendRangeFrequencyRequest(ROE_S32 msg_queue_id, UiRequestAdjustRangeFrequency * range_frequency)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST,
                         range_frequency,
                         sizeof(UiRequestAdjustRangeFrequency),
                         ROE_NULL);
}

ROE_S32 UiIpcSendAdjustRangeDurationRequest(ROE_S32 msg_queue_id, UiRequestAdjustRangeDuration * range_duration)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST,
                         range_duration,
                         sizeof(UiRequestAdjustRangeDuration),
                         ROE_NULL);
}

ROE_S32 UiIpcSendPipSwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustPipSwitch * pip_switch)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_PIP_SWITCH,
        pip_switch,
        sizeof(UiRequestAdjustPipSwitch),
        ROE_NULL);
}

ROE_S32 UiIpcSendExtendDisplaySwitchRequest(ROE_S32 msg_queue_id, UiRequestAdjustExtendDisplaySwitch * extend_display_switch)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH,
                         extend_display_switch,
                         sizeof(UiRequestAdjustExtendDisplaySwitch),
                         ROE_NULL);
}

ROE_S32 UiIpcSendMainDisplayBrightnessRequest(ROE_S32 msg_queue_id, UiRequestAdjustMainDisplayBrightness * main_display_brightness)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST,
                         main_display_brightness,
                         sizeof(UiRequestAdjustMainDisplayBrightness),
                         ROE_NULL);
}

ROE_S32 UiIpcSendMainDisplayContrastRequest(ROE_S32 msg_queue_id, UiRequestAdjustMainDisplayContrast * main_display_contrast)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST,
        main_display_contrast,
        sizeof(UiRequestAdjustMainDisplayContrast),
        ROE_NULL);
}

ROE_S32 UiIpcSendVideoZoomRequest(ROE_S32 msg_queue_id, UiRequestAdjustVideoZoom * adjust_video_zoom)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_VIDEO_ZOOM,
        adjust_video_zoom,
        sizeof(UiRequestAdjustVideoZoom),
        ROE_NULL);
}

ROE_S32 UiIpcSendShutdownRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_SHUTDOWN, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendExitDialogBoxRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_EXIT_DIALOG_BOX, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendExitPlaybackListRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendPanTiltMoveControlRequest(ROE_S32 msg_queue_id, UiRequestPanTiltMoveControl * pan_tilt_move_control)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_PANTILT_MOVING_CONTROL,
                         pan_tilt_move_control,
                         sizeof(UiRequestPanTiltMoveControl),
                         ROE_NULL);
}

ROE_S32 UiIpcSendPanTiltSpeedControlRequest(ROE_S32 msg_queue_id, UiRequestPanTiltSpeedControl * pan_tilt_speed_control)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST,
                         pan_tilt_speed_control,
                         sizeof(UiRequestPanTiltSpeedControl),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredSetBadPixelThresholdRequest(ROE_S32 msg_queue_id,
                                                  UiRequestInfraredSetBadPixelThreshold * infrared_set_bad_pixel_threshold)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD,
                         infrared_set_bad_pixel_threshold,
                         sizeof(UiRequestInfraredSetBadPixelThreshold),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredBadPixelOperateRequest(ROE_S32 msg_queue_id, UiRequestInfraredBadPixelOperate * infrared_bad_pixel_operate)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE,
                         infrared_bad_pixel_operate,
                         sizeof(UiRequestInfraredBadPixelOperate),
                         ROE_NULL);
}

ROE_S32 UiIpcSendSaveLanguageConfigRequest(ROE_S32 msg_queue_id, UiRequestSaveLanguageConfig * save_language_config)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG,
                         save_language_config,
                         sizeof(UiRequestSaveLanguageConfig),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredHotPixelRepairRequest(ROE_S32 msg_queue_id, UiRequestInfraredHotPixelRepair * infrared_hot_pixel_repair)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE,
                         infrared_hot_pixel_repair,
                         sizeof(UiRequestInfraredHotPixelRepair),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredHotspotTrackingSwitchRequest(ROE_S32 msg_queue_id,
                                                   UiRequestInfraredHotspotTrackingSwitch * infrared_hotspot_tracking_switch)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH,
                         infrared_hotspot_tracking_switch,
                         sizeof(UiRequestInfraredHotspotTrackingSwitch),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredScenarioModeRequest(ROE_S32 msg_queue_id, UiRequestInfraredScenarioMode * infrared_scenario_mode)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING,
                         infrared_scenario_mode,
                         sizeof(UiRequestInfraredScenarioMode),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredEnhanceImageRequest(ROE_S32 msg_queue_id, UiRequestInfraredEnhanceImage * infrared_enhance_image)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST,
                         infrared_enhance_image,
                         sizeof(UiRequestInfraredEnhanceImage),
                         ROE_NULL);
}

ROE_S32 UiIpcSendCameraSaturationRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraSaturation * camera_saturation)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST,
                         camera_saturation,
                         sizeof(UiRequestAdjustCameraSaturation),
                         ROE_NULL);
}

ROE_S32 UiIpcSendCameraHueRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraHue * camera_hue)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_CAMERA_HUE_ADJUST,
        camera_hue,
        sizeof(UiRequestAdjustCameraHue),
        ROE_NULL);
}

ROE_S32 UiIpcSendFreezeVideoInputRequest(ROE_S32 msg_queue_id, UiRequestFreezeVideoInput * freeze_video_input)
{
    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE,
        freeze_video_input,
        sizeof(UiRequestFreezeVideoInput),
        ROE_NULL);
}

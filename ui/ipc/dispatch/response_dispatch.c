//
// Created by jinxing on 2026/2/11.
//

#include "response_types.h"
#include "dispatch.h"
#include "dispatch_internal.h"
#include "response_handler.h"
#include "ui/ipc/reticle_response_port.h"
#include "lvgl/lvgl.h"

typedef UiIpcMessageHandler UiIpcResponseHandler;

static const UiIpcResponseHandler g_systemGeneralHandlers[MSG_4_REQ_RES_SYSTEM_GENERAL_BUTT - MSG_4_REQ_RES_SYSTEM_GENERAL_OFFSET] = {
    UiIpcHandleResponseRegister,
    UiIpcHandleResponseShutdown,
    UiIpcHandleResponseGetAppVersion,
    UiIpcHandleResponseSetSystemTime,
    UiIpcHandleResponseFormatDisk,
};

static const UiIpcResponseHandler g_systemConfigHandlers[MSG_4_REQ_RES_SYSTEM_CONFIG_BUTT - MSG_4_REQ_RES_SYSTEM_CONFIG_OFFSET] =
{
    UiIpcHandleResponseRestoreFactory,
    UiIpcHandleResponseSaveLanguageConfig,
    UiIpcHandleResponseGetUserCommonConfig,
    UiIpcHandleResponseSetUserCommonConfig,
    UiIpcHandleResponseGetUserMediaConfig,
    UiIpcHandleResponseSetUserMediaConfig,
};

static const UiIpcResponseHandler g_systemUiHandlers[MSG_4_REQ_RES_SYSTEM_USER_INTERFACE_BUTT -
                                               MSG_4_REQ_RES_SYSTEM_USER_INTERFACE_OFFSET] = {
    UiIpcHandleResponseExitMenu,
    UiIpcHandleResponseExitDialogBox,
};

/* 分划板 / 武器配置这一组（MSG_4_REQ_RES_RETICLE_GENERAL_*）的实现完全在产品侧：
 * 分划板模型、距离编辑、特征菜单都只有具体产品才有。共享层只保留区间派发，
 * 由产品在 ui_init() 里通过 ui_ipc_reticle_response_register() 注册自己的表；
 * 没有分划板的产品（RG26C）不注册，这一组响应直接返回失败。 */
static ROE_S32 dispatch_reticle_response(ROE_SL msgType, ROE_U8 * msgData)
{
    ROE_SIZE count = 0U;
    const ui_ipc_reticle_response_fn * handlers = ui_ipc_reticle_response_handlers(&count);
    if(handlers == NULL) {
        LV_LOG_WARN("[IPC][RESPONSE] reticle handlers not registered, type:%ld", msgType);
        return ROE_FAILURE;
    }

    ROE_SL index = msgType - MSG_4_REQ_RES_RETICLE_GENERAL_OFFSET;
    if(index < 0 || (ROE_SIZE)index >= count || handlers[index] == NULL) {
        LV_LOG_ERROR("[IPC][RESPONSE] no reticle handler for type:%ld", msgType);
        return ROE_FAILURE;
    }
    return handlers[index](msgData);
}

static const UiIpcResponseHandler g_videoOutputHandlers[MSG_4_REQ_RES_VIDEO_OUTPUT_BUTT - MSG_4_REQ_RES_VIDEO_OUTPUT_OFFSET] = {
    UiIpcHandleResponseGetVideoOutputParameters,
    UiIpcHandleResponseAdjustMainDisplayBrightness,
    UiIpcHandleResponseAdjustMainDisplayContrast,
    UiIpcHandleResponseAdjustExtendDisplaySwitch,
    UiIpcHandleResponseAdjustPipSwitch,
    UiIpcHandleResponseAdjustVideoZoom,
    UiIpcHandleResponseFreezeVideoInput,
    UiIpcHandleResponseAdjustRecognitionSwitch,
};

static const UiIpcResponseHandler g_videoInputHandlers[MSG_4_REQ_RES_VIDEO_INPUT_GENERAL_BUTT -
                                             MSG_4_REQ_RES_VIDEO_INPUT_GENERAL_OFFSET] = {
    UiIpcHandleResponseGetVideoInputParameters,
    UiIpcHandleResponseAdjustObserveMode,
    UiIpcHandleResponseAdjustPipObserveMode,
};

static const UiIpcResponseHandler g_cameraInputHandlers[MSG_4_REQ_RES_VIDEO_INPUT_CAMERA_BUTT - MSG_4_REQ_RES_VIDEO_INPUT_CAMERA_OFFSET]
    =
    {
        UiIpcHandleResponseGetVideoInputCameraParameters,
        UiIpcHandleResponseAdjustDayNight,
        UiIpcHandleResponseAdjustCameraBrightness,
        UiIpcHandleResponseAdjustCameraContrast,
        UiIpcHandleResponseAdjustCameraSaturation,
        UiIpcHandleResponseAdjustCameraHue,
        UiIpcHandleResponseAdjustFogSwitch,
        UiIpcHandleResponseAdjustFogIntensity,
        UiIpcHandleResponseAdjustCameraExposure,
    };

static const UiIpcResponseHandler g_lowLightInputHandlers[MSG_4_REQ_RES_VIDEO_INPUT_LOW_LIGHT_BUTT -
                                           MSG_4_REQ_RES_VIDEO_INPUT_LOW_LIGHT_OFFSET] = {
    UiIpcHandleResponseGetVideoInputLowLightParameters,
};

static const UiIpcResponseHandler g_infraredInputHandlers[MSG_4_REQ_RES_VIDEO_INPUT_INFRARED_BUTT - MSG_4_REQ_RES_VIDEO_INPUT_INFRARED_OFFSET]
    = {
        UiIpcHandleResponseGetVideoInputInfraredParameters,
        UiIpcHandleResponseAdjustInfraredPseudoColor,
        UiIpcHandleResponseAdjustInfraredBrightness,
        UiIpcHandleResponseAdjustInfraredContrast,
        UiIpcHandleResponseInfraredEnhanceImage,
        UiIpcHandleResponseInfraredScenarioMode,
        UiIpcHandleResponseInfraredHotspotTrackingSwitch,
    };

static const UiIpcResponseHandler g_remoteVideoInputHandlers[MSG_4_REQ_RES_VIDEO_INPUT_REMOTE_BUTT - MSG_4_REQ_RES_VIDEO_INPUT_REMOTE_OFFSET]
    = {
        UiIpcHandleResponseGetVideoInputRemoteParameters,
    };

static const UiIpcResponseHandler g_audioHandlers[MSG_4_REQ_RES_AUDIO_BUTT - MSG_4_REQ_RES_AUDIO_GENERAL_OFFSET] = {
    UiIpcHandleResponseGetAudioParameters,
};

static const UiIpcResponseHandler g_mediaFileHandlers[MSG_4_REQ_RES_MEDIA_FILE_BUTT - MSG_4_REQ_RES_MEDIA_FILE_OFFSET] = {
    UiIpcHandleResponseCaptureMediaFile,
    UiIpcHandleResponseRecordMediaFile,
    UiIpcHandleResponseGetMediaFileList,
    UiIpcHandleResponseExitPlaybackList,
    UiIpcHandleResponseDeleteMediaFile,
    UiIpcHandleResponsePlayMediaFile,
    UiIpcHandleResponsePlayAdjacentMediaFile,
    UiIpcHandleResponseStopMediaFilePlay,
};

static const UiIpcResponseHandler g_usbHandlers[MSG_4_REQ_RES_PERIPHERAL_USB_BUTT - MSG_4_REQ_RES_PERIPHERAL_USB_OFFSET] = {
    UiIpcHandleResponseGetPeripheralUsbParameters,
};

static const UiIpcResponseHandler g_networkHandlers[MSG_4_REQ_RES_PERIPHERAL_NETWORK_BUTT - MSG_4_REQ_RES_PERIPHERAL_NETWORK_OFFSET] = {
    UiIpcHandleResponseGetPeripheralNetworkParameters,
    UiIpcHandleResponseAdjustWifiSwitch,
    UiIpcHandleResponseGetWifiInfo,
    UiIpcHandleResponseAdjustBluetoothSwitch,
    UiIpcHandleResponseAdjustStarFlashSwitch,
};

static const UiIpcResponseHandler g_cameraModuleHandlers[MSG_4_REQ_RES_PERIPHERAL_CAMERA_MODULE_BUTT -
                                              MSG_4_REQ_RES_PERIPHERAL_CAMERA_MODULE_OFFSET] = {
    UiIpcHandleResponseGetPeripheralCameraModuleParameters,
};

static const UiIpcResponseHandler g_lowLightModuleHandlers[MSG_4_REQ_RES_PERIPHERAL_LOW_LIGHT_MODULE_BUTT -
                                          MSG_4_REQ_RES_PERIPHERAL_LOW_LIGHT_MODULE_OFFSET] = {
    UiIpcHandleResponseGetPeripheralLowLightModuleParameters,
};

static const UiIpcResponseHandler g_infraredModuleHandlers[MSG_4_REQ_RES_PERIPHERAL_INFRARED_MODULE_BUTT -
                                          MSG_4_REQ_RES_PERIPHERAL_INFRARED_MODULE_OFFSET] = {
    UiIpcHandleResponseGetPeripheralInfraredModuleParameters,
    UiIpcHandleResponseInfraredManualRemoveBadPixel,
    UiIpcHandleResponseInfraredSetBadPixelThreshold,
    UiIpcHandleResponseInfraredBadPixelOperate,
    UiIpcHandleResponseInfraredHotPixelRepair,
    UiIpcHandleResponseInfraredSdNuc,
};

static const UiIpcResponseHandler g_remoteVideoModuleHandlers[MSG_4_REQ_RES_PERIPHERAL_REMOTE_VIDEO_MODULE_BUTT -
                                                MSG_4_REQ_RES_PERIPHERAL_REMOTE_VIDEO_MODULE_OFFSET] = {
    UiIpcHandleResponseGetPeripheralRemoteVideoModuleParameters,
};

static const UiIpcResponseHandler g_compassHandlers[MSG_4_REQ_RES_PERIPHERAL_COMPASS_BUTT -
                                             MSG_4_REQ_RES_PERIPHERAL_COMPASS_OFFSET] = {
    UiIpcHandleResponseGetPeripheralCompassParameters,
    UiIpcHandleResponseAdjustCompassSwitch,
    UiIpcHandleResponseSetCompassDeclination,
    UiIpcHandleResponseSaveCompassConfig,
    UiIpcHandleResponseStartCompassCalibration,
    UiIpcHandleResponseStopCompassCalibration,
};

static const UiIpcResponseHandler g_gnssHandlers[MSG_4_REQ_RES_PERIPHERAL_GNSS_BUTT -
                                                MSG_4_REQ_RES_PERIPHERAL_GNSS_OFFSET] = {
    UiIpcHandleResponseGetPeripheralGnssParameters,
    UiIpcHandleResponseAdjustGnssSwitch,
    UiIpcHandleResponseAdjustGnssSystem,
    UiIpcHandleResponseAdjustCoordinateSystem,
};

static const UiIpcResponseHandler g_rangeFinderHandlers[MSG_4_REQ_RES_PERIPHERAL_RANGE_FINDER_BUTT -
                                       MSG_4_REQ_RES_PERIPHERAL_RANGE_FINDER_OFFSET] = {
    UiIpcHandleResponseGetPeripheralRangeFinderParameters,
    UiIpcHandleResponseRangeFinderOperate,
    UiIpcHandleResponseAdjustRangeFrequency,
    UiIpcHandleResponseAdjustRangeDuration,
};

static const UiIpcResponseHandler g_panTiltHandlers[MSG_4_REQ_RES_PERIPHERAL_PANTILT_BUTT - MSG_4_REQ_RES_PERIPHERAL_PANTILT_OFFSET] = {
    UiIpcHandleResponseGetPeripheralPanTiltParameters,
    UiIpcHandleResponsePanTiltMoveControl,
    UiIpcHandleResponsePanTiltSpeedControl,
};

ROE_S32 UiIpcDispatchResponse(ROE_SL msgType, const UiIpcRawData * raw_data)
{
    if(!raw_data) return ROE_FAILURE;

    /* 产品自带实现的响应组先分流。 */
    if(msgType >= MSG_4_REQ_RES_RETICLE_GENERAL_OFFSET && msgType < MSG_4_REQ_RES_RETICLE_GENERAL_BUTT) {
        ROE_S32 reticle_result = dispatch_reticle_response(msgType, (ROE_U8 *)raw_data->data);
        if(reticle_result != ROE_SUCCESS) {
            LV_LOG_ERROR("[IPC][RESPONSE] reticle handler failed type:%ld", msgType);
        }
        return reticle_result;
    }

    static const UiIpcHandlerRange handler_ranges[] = {
        {MSG_4_REQ_RES_SYSTEM_GENERAL_OFFSET, MSG_4_REQ_RES_SYSTEM_GENERAL_BUTT, g_systemGeneralHandlers},
        {MSG_4_REQ_RES_SYSTEM_CONFIG_OFFSET, MSG_4_REQ_RES_SYSTEM_CONFIG_BUTT, g_systemConfigHandlers},
        {MSG_4_REQ_RES_SYSTEM_USER_INTERFACE_OFFSET, MSG_4_REQ_RES_SYSTEM_USER_INTERFACE_BUTT, g_systemUiHandlers},
        {MSG_4_REQ_RES_VIDEO_OUTPUT_OFFSET, MSG_4_REQ_RES_VIDEO_OUTPUT_BUTT, g_videoOutputHandlers},
        {MSG_4_REQ_RES_VIDEO_INPUT_GENERAL_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_GENERAL_BUTT, g_videoInputHandlers},
        {MSG_4_REQ_RES_VIDEO_INPUT_CAMERA_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_CAMERA_BUTT, g_cameraInputHandlers},
        {MSG_4_REQ_RES_VIDEO_INPUT_LOW_LIGHT_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_LOW_LIGHT_BUTT, g_lowLightInputHandlers},
        {MSG_4_REQ_RES_VIDEO_INPUT_INFRARED_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_INFRARED_BUTT, g_infraredInputHandlers},
        {MSG_4_REQ_RES_VIDEO_INPUT_REMOTE_OFFSET, MSG_4_REQ_RES_VIDEO_INPUT_REMOTE_BUTT, g_remoteVideoInputHandlers},
        {MSG_4_REQ_RES_AUDIO_GENERAL_OFFSET, MSG_4_REQ_RES_AUDIO_BUTT, g_audioHandlers},
        {MSG_4_REQ_RES_MEDIA_FILE_OFFSET, MSG_4_REQ_RES_MEDIA_FILE_BUTT, g_mediaFileHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_USB_OFFSET, MSG_4_REQ_RES_PERIPHERAL_USB_BUTT, g_usbHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_NETWORK_OFFSET, MSG_4_REQ_RES_PERIPHERAL_NETWORK_BUTT, g_networkHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_CAMERA_MODULE_OFFSET, MSG_4_REQ_RES_PERIPHERAL_CAMERA_MODULE_BUTT,
         g_cameraModuleHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_LOW_LIGHT_MODULE_OFFSET, MSG_4_REQ_RES_PERIPHERAL_LOW_LIGHT_MODULE_BUTT,
         g_lowLightModuleHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_INFRARED_MODULE_OFFSET, MSG_4_REQ_RES_PERIPHERAL_INFRARED_MODULE_BUTT,
         g_infraredModuleHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_REMOTE_VIDEO_MODULE_OFFSET,
         MSG_4_REQ_RES_PERIPHERAL_REMOTE_VIDEO_MODULE_BUTT,
         g_remoteVideoModuleHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_COMPASS_OFFSET, MSG_4_REQ_RES_PERIPHERAL_COMPASS_BUTT, g_compassHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_GNSS_OFFSET, MSG_4_REQ_RES_PERIPHERAL_GNSS_BUTT, g_gnssHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_RANGE_FINDER_OFFSET, MSG_4_REQ_RES_PERIPHERAL_RANGE_FINDER_BUTT, g_rangeFinderHandlers},
        {MSG_4_REQ_RES_PERIPHERAL_PANTILT_OFFSET, MSG_4_REQ_RES_PERIPHERAL_PANTILT_BUTT, g_panTiltHandlers},
    };

    ROE_S32 result = ui_ipc_dispatch_message(msgType,
                                          (ROE_U8 *)raw_data->data,
                                          handler_ranges,
                                          sizeof(handler_ranges) / sizeof(handler_ranges[0]));
    if(result != ROE_SUCCESS) {
        LV_LOG_ERROR("[IPC][RESPONSE] no handler or handler failed type:%ld", msgType);
    }
    return result;
}

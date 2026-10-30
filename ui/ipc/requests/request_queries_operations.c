//
// 查询类请求（全部无载荷）与带参数校验的操作类请求。
//

#include "request_sender.h"
#include "request_internal.h"
#include <limits.h>

UI_IPC_DEFINE_EMPTY_REQUEST(GetVideoOutputParameters, MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetVideoInputParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetVideoInputCameraParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetVideoInputLowLightParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetVideoInputInfraredParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetVideoInputRemoteParameters, MSG_4_REQ_RES_GET_VIDEO_INPUT_REMOTE_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetAudioParameters, MSG_4_REQ_RES_GET_AUDIO_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(CaptureMediaFile, MSG_4_REQ_RES_CAPTURE_MEDIA_FILE)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralUsbParameters, MSG_4_REQ_RES_GET_PERIPHERAL_USB_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralNetworkParameters, MSG_4_REQ_RES_GET_PERIPHERAL_NETWORK_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralCameraModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_CAMERA_MODULE_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralLowLightModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralInfraredModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralRemoteVideoModuleParameters, MSG_4_REQ_RES_GET_PERIPHERAL_REMOTE_VIDEO_MODULE_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralCompassParameters, MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralGnssParameters, MSG_4_REQ_RES_GET_PERIPHERAL_GNSS_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralRangeFinderParameters, MSG_4_REQ_RES_GET_PERIPHERAL_RANGE_FINDER_PARA)
UI_IPC_DEFINE_EMPTY_REQUEST(GetPeripheralPanTiltParameters, MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA)

/* 以下带业务参数校验，保持手写。 */

ROE_S32 UiIpcSendCameraExposureRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraExposure * camera_exposure)
{
    if(!camera_exposure || camera_exposure->exposureType > 1 ||
       (camera_exposure->manualIspDigitalGain > 100 && camera_exposure->manualIspDigitalGain != UCHAR_MAX) ||
       (camera_exposure->manualSensorDigitalGain > 100 && camera_exposure->manualSensorDigitalGain != UCHAR_MAX) ||
       (camera_exposure->manualSensorAnalogGain > 100 && camera_exposure->manualSensorAnalogGain != UCHAR_MAX)) {
        return ROE_FAILURE;
    }

    return ui_ipc_send(msg_queue_id, MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST,
                       camera_exposure, sizeof(*camera_exposure), ROE_NULL, 0);
}

ROE_S32 UiIpcSendRecordMediaFileRequest(ROE_S32 msg_queue_id, UiRequestRecordMediaFile * record_media_file)
{
    if(!record_media_file || record_media_file->recordSwitch > 1) return ROE_FAILURE;

    return ui_ipc_send(msg_queue_id, MSG_4_REQ_RES_RECORD_MEDIA_FILE,
                       record_media_file, sizeof(*record_media_file), ROE_NULL, 0);
}

ROE_S32 UiIpcSendInfraredManualRemoveBadPixelRequest(
    ROE_S32 msg_queue_id,
    UiRequestInfraredManualRemoveBadPixel * manual_remove_bad_pixel)
{
    if(!manual_remove_bad_pixel || manual_remove_bad_pixel->operationType < 1 ||
       manual_remove_bad_pixel->operationType > 3 || manual_remove_bad_pixel->functionOperation > 1 ||
       manual_remove_bad_pixel->cursorOperation > 4 || manual_remove_bad_pixel->badPixelOperation > 1) {
        return ROE_FAILURE;
    }

    return ui_ipc_send(msg_queue_id, MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL,
                       manual_remove_bad_pixel, sizeof(*manual_remove_bad_pixel), ROE_NULL, 0);
}

ROE_S32 UiIpcSendInfraredSdNucRequest(ROE_S32 msg_queue_id, UiRequestInfraredSdNuc * infrared_sd_nuc)
{
    if(!infrared_sd_nuc || infrared_sd_nuc->operationType > 3) return ROE_FAILURE;

    return ui_ipc_send(msg_queue_id, MSG_4_REQ_RES_INFRARED_SD_NUC,
                       infrared_sd_nuc, sizeof(*infrared_sd_nuc), ROE_NULL, 0);
}

#include "ui_ipc_request_sender.h"
#include "ui_ipc_request_internal.h"
#include <limits.h>

static ROE_S32 send_empty_request(ROE_S32 msg_queue_id, ROE_S32 msgType)
{
    return UiIpcSendRequest(msg_queue_id, msgType, ROE_NULL, 0, ROE_NULL);
}

#define DEFINE_EMPTY_REQUEST(function_name, message_type) \
    ROE_S32 function_name(ROE_S32 msg_queue_id) \
    { \
        return send_empty_request(msg_queue_id, message_type); \
    }

DEFINE_EMPTY_REQUEST(UiIpcSendGetVideoOutputParametersRequest, MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetVideoInputParametersRequest, MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetVideoInputCameraParametersRequest, MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetVideoInputLowLightParametersRequest, MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetVideoInputInfraredParametersRequest, MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetVideoInputRemoteParametersRequest, MSG_4_REQ_RES_GET_VIDEO_INPUT_REMOTE_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetAudioParametersRequest, MSG_4_REQ_RES_GET_AUDIO_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendCaptureMediaFileRequest, MSG_4_REQ_RES_CAPTURE_MEDIA_FILE)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralUsbParametersRequest, MSG_4_REQ_RES_GET_PERIPHERAL_USB_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralNetworkParametersRequest, MSG_4_REQ_RES_GET_PERIPHERAL_NETWORK_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralCameraModuleParametersRequest,
                     MSG_4_REQ_RES_GET_PERIPHERAL_CAMERA_MODULE_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralLowLightModuleParametersRequest,
                     MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralInfraredModuleParametersRequest,
                     MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralRemoteVideoModuleParametersRequest,
                     MSG_4_REQ_RES_GET_PERIPHERAL_REMOTE_VIDEO_MODULE_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralCompassParametersRequest, MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralGnssParametersRequest, MSG_4_REQ_RES_GET_PERIPHERAL_GNSS_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralRangeFinderParametersRequest,
                     MSG_4_REQ_RES_GET_PERIPHERAL_RANGE_FINDER_PARA)
DEFINE_EMPTY_REQUEST(UiIpcSendGetPeripheralPanTiltParametersRequest, MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA)

#undef DEFINE_EMPTY_REQUEST

ROE_S32 UiIpcSendCameraExposureRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraExposure * camera_exposure)
{
    if(!camera_exposure || camera_exposure->exposureType > 1 ||
       (camera_exposure->manualIspDigitalGain > 100 && camera_exposure->manualIspDigitalGain != UCHAR_MAX) ||
       (camera_exposure->manualSensorDigitalGain > 100 && camera_exposure->manualSensorDigitalGain != UCHAR_MAX) ||
       (camera_exposure->manualSensorAnalogGain > 100 && camera_exposure->manualSensorAnalogGain != UCHAR_MAX)) {
        return ROE_FAILURE;
    }

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST,
                         camera_exposure,
                         sizeof(*camera_exposure),
                         ROE_NULL);
}

ROE_S32 UiIpcSendRecordMediaFileRequest(ROE_S32 msg_queue_id, UiRequestRecordMediaFile * record_media_file)
{
    if(!record_media_file || record_media_file->recordSwitch > 1) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_RECORD_MEDIA_FILE,
                         record_media_file,
                         sizeof(*record_media_file),
                         ROE_NULL);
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

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL,
                         manual_remove_bad_pixel,
                         sizeof(*manual_remove_bad_pixel),
                         ROE_NULL);
}

ROE_S32 UiIpcSendInfraredSdNucRequest(ROE_S32 msg_queue_id, UiRequestInfraredSdNuc * infrared_sd_nuc)
{
    if(!infrared_sd_nuc || infrared_sd_nuc->operationType > 3) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_INFRARED_SD_NUC,
                         infrared_sd_nuc,
                         sizeof(*infrared_sd_nuc),
                         ROE_NULL);
}

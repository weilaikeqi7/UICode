//
// 带业务参数校验的请求，保持手写。
// 查询类等无载荷请求已由 request_definitions.c 依据 request_list.h 生成。
//

#include "request_sender.h"
#include "request_internal.h"
#include <limits.h>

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

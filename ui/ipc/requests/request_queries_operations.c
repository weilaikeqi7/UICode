//
// 业务参数校验，保持手写。
//
// 这些请求在 request_list.h 里都是普通的定长项（UI_REQ），只是带了
// UI_IPC_REQF_VALIDATE 标志；组帧壳由 request_definitions.c 生成，
// 组帧前调用这里的校验函数。校验不过返回 ROE_FAILURE，一帧都不会发。
//
// 校验逻辑是业务规则，不属于「定长 / 空 / 变长」这个分类，所以留在这里。
//

#include "request_sender.h"
#include "request_internal.h"
#include <limits.h>

ROE_S32 ui_ipc_validate_CameraExposure(const void * payload)
{
    const UiRequestAdjustCameraExposure * camera_exposure = payload;
    if(!camera_exposure || camera_exposure->exposureType > 1 ||
       (camera_exposure->manualIspDigitalGain > 100 && camera_exposure->manualIspDigitalGain != UCHAR_MAX) ||
       (camera_exposure->manualSensorDigitalGain > 100 && camera_exposure->manualSensorDigitalGain != UCHAR_MAX) ||
       (camera_exposure->manualSensorAnalogGain > 100 && camera_exposure->manualSensorAnalogGain != UCHAR_MAX)) {
        return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_validate_RecordMediaFile(const void * payload)
{
    const UiRequestRecordMediaFile * record_media_file = payload;
    if(!record_media_file || record_media_file->recordSwitch > 1) return ROE_FAILURE;
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_validate_InfraredManualRemoveBadPixel(const void * payload)
{
    const UiRequestInfraredManualRemoveBadPixel * manual_remove_bad_pixel = payload;
    if(!manual_remove_bad_pixel || manual_remove_bad_pixel->operationType < 1 ||
       manual_remove_bad_pixel->operationType > 3 || manual_remove_bad_pixel->functionOperation > 1 ||
       manual_remove_bad_pixel->cursorOperation > 4 || manual_remove_bad_pixel->badPixelOperation > 1) {
        return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_validate_InfraredSdNuc(const void * payload)
{
    const UiRequestInfraredSdNuc * infrared_sd_nuc = payload;
    if(!infrared_sd_nuc || infrared_sd_nuc->operationType > 3) return ROE_FAILURE;
    return ROE_SUCCESS;
}

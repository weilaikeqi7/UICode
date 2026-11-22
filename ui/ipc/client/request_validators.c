#include "ui/ipc/client/client.h"
#include "ui/base/log.h"

#include <limits.h>

ROE_S32 ui_ipc_validate_camera_exposure(const void * payload)
{
    const UiRequestAdjustCameraExposure * req = (const UiRequestAdjustCameraExposure *)payload;
    if(req == NULL || req->exposureType > 1U ||
       (req->manualIspDigitalGain > 100U && req->manualIspDigitalGain != UCHAR_MAX) ||
       (req->manualSensorDigitalGain > 100U && req->manualSensorDigitalGain != UCHAR_MAX) ||
       (req->manualSensorAnalogGain > 100U && req->manualSensorAnalogGain != UCHAR_MAX)) {
        return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_validate_record_media_file(const void * payload)
{
    const UiRequestRecordMediaFile * req = (const UiRequestRecordMediaFile *)payload;
    if(req == NULL || req->recordSwitch > 1U) return ROE_FAILURE;
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_validate_infrared_manual_remove_bad_pixel(const void * payload)
{
    const UiRequestInfraredManualRemoveBadPixel * req =
        (const UiRequestInfraredManualRemoveBadPixel *)payload;
    if(req == NULL || req->operationType < 1U || req->operationType > 3U ||
       req->functionOperation > 1U || req->cursorOperation > 4U || req->badPixelOperation > 1U) {
        return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_validate_infrared_sd_nuc(const void * payload)
{
    const UiRequestInfraredSdNuc * req = (const UiRequestInfraredSdNuc *)payload;
    if(req == NULL || req->operationType > 3U) return ROE_FAILURE;
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_validate_get_media_file_list(const void * payload)
{
    const UiRequestGetMediaFileList * req = (const UiRequestGetMediaFileList *)payload;
    if(req == NULL || req->requestCount > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) {
        return ROE_FAILURE;
    }
    UI_LOG_USER("[MEDIA][REQ] list year:%d month:%d day:%d hour:%d minute:%d second:%d start:%u count:%u type:%d",
                (int)req->year, (int)req->month, (int)req->day,
                (int)req->hour, (int)req->minute, (int)req->second,
                (unsigned)req->startIndex, (unsigned)req->requestCount,
                (int)req->requestedFileType);
    return ROE_SUCCESS;
}

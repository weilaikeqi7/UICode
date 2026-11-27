/*
 * 【客户端层｜出站业务校验】出站链路中"发送 API -> [本文件] -> 组帧"的
 * 闸门：仅 5 条取值域复杂的请求带 UI_IPC_REQF_VALIDATE 标志，在 UI 线程
 * 发送路径上同步调用，非法参数在组帧前就被拒绝（避免固件收到未定义值）。
 * 与 codec/validator.c 的方向相反：那边校验"收到的帧"，这边校验"要发的参数"。
 */
#include "ui/ipc/client/client.h"
#include "ui/base/log.h"

#include <limits.h>

/* 曝光参数：三个增益合法域 0-100，0xFF(UCHAR_MAX) 为协议自动/不手动指定哨兵，
 * 故用 ">100 且 != UCHAR_MAX" 而非简单上界判断。 */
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

/* 手动去坏点：operationType 1功能/2光标/3坏点（0 非法）；
 * cursorOperation 0-4 对应光标移动方向枚举上界。 */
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

/* 媒体列表请求：本页条数不得超过一页容量 12（否则响应必超 636B 帧上限）；
 * 顺带打印请求参数，回放联调时可与固件日志对账。 */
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

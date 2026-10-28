#include "response_types.h"
#include "lvgl/lvgl.h"
#include "response_handler.h"
#include "ui/ipc/product_port.h"
#include "ui/core/app_state.h"

static void update_user_common(ROE_U8 showDateTime, ROE_U16 standbyTimeout,
                               ROE_U16 shutdownTimeout, ROE_U8 distanceUnit)
{
    g_app.user_common.showDateTime = showDateTime;
    g_app.user_common.standbyTimeout = standbyTimeout;
    g_app.user_common.shutdownTimeout = shutdownTimeout;
    g_app.user_common.distanceUnit = distanceUnit;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_USER_COMMON_CONFIG, NULL);
}

static void update_user_media(ROE_U8 burstCount, ROE_U16 maxRecordDuration,
                              ROE_U8 recoilPreRecordSwitch, ROE_U16 recoilPreRecordDuration,
                              ROE_U8 micSwitch)
{
    g_app.user_media.burstCount = burstCount;
    g_app.user_media.maxRecordDuration = maxRecordDuration;
    g_app.user_media.recoilPreRecordSwitch = recoilPreRecordSwitch;
    g_app.user_media.recoilPreRecordDuration = recoilPreRecordDuration;
    g_app.user_media.micSwitch = micSwitch;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_USER_MEDIA_CONFIG, NULL);
}

ROE_S32 UiIpcHandleResponseGetUserCommonConfig(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiResponseGetUserCommonConfig * result = (UiResponseGetUserCommonConfig *)msgData;
    if(result->result != 0) {
        LV_LOG_WARN("[IPC][RESPONSE] get user common config failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }
    update_user_common(result->showDateTime, result->standbyTimeout,
                       result->shutdownTimeout, result->distanceUnit);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleResponseSetUserCommonConfig(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiResponseSetUserCommonConfig * result = (UiResponseSetUserCommonConfig *)msgData;
    if(result->result != 0) {
        LV_LOG_WARN("[IPC][RESPONSE] set user common config failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }
    update_user_common(result->showDateTime, result->standbyTimeout,
                       result->shutdownTimeout, result->distanceUnit);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleResponseGetUserMediaConfig(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiResponseGetUserMediaConfig * result = (UiResponseGetUserMediaConfig *)msgData;
    if(result->result != 0) {
        LV_LOG_WARN("[IPC][RESPONSE] get user media config failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }
    update_user_media(result->burstCount, result->maxRecordDuration,
                      result->recoilPreRecordSwitch, result->recoilPreRecordDuration,
                      result->micSwitch);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleResponseSetUserMediaConfig(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiResponseSetUserMediaConfig * result = (UiResponseSetUserMediaConfig *)msgData;
    if(result->result != 0) {
        LV_LOG_WARN("[IPC][RESPONSE] set user media config failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }
    update_user_media(result->burstCount, result->maxRecordDuration,
                      result->recoilPreRecordSwitch, result->recoilPreRecordDuration,
                      result->micSwitch);
    return ROE_SUCCESS;
}

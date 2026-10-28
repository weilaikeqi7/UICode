//
// Created by jinxing on 2026/3/2.
//

#include "response_types.h"
#include "response_handler.h"
#include "response_helpers.h"
#include "ui/ipc/product_port.h"
#include <string.h>

ROE_S32 UiIpcHandleResponseRegister(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseRegister);
}

ROE_S32 UiIpcHandleResponseExitMenu(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseExitMenu);
}

ROE_S32 UiIpcHandleResponseSetSystemTime(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseSetSystemTime);
}

ROE_S32 UiIpcHandleResponseRestoreFactory(ROE_U8 * msgData)
{
    if(msgData == NULL) return ui_ipc_response_result(NULL, 0U, __func__);
    const UiResponseRestoreFactory * response = (const UiResponseRestoreFactory *)msgData;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RESET_RESULT, response);
    return ui_ipc_response_result(response, response->result, __func__);
}

ROE_S32 UiIpcHandleResponseFormatDisk(ROE_U8 * msgData)
{
    if(msgData == NULL) return ui_ipc_response_result(NULL, 0U, __func__);
    const UiResponseFormatDisk * response = (const UiResponseFormatDisk *)msgData;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_FORMAT_RESULT, response);
    return ui_ipc_response_result(response, response->result, __func__);
}

ROE_S32 UiIpcHandleResponseGetAppVersion(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiResponseGetAppVersion * result = (UiResponseGetAppVersion *)msgData;
    /* 处理版本信息获取结果 */
    if(result->result != 0U) {
        LV_LOG_WARN("[SYSTEM][RSP] get app version failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }

    char version_str[256] = {0};
    ROE_SIZE copy_len = result->versionLength;
    if(copy_len >= sizeof(version_str)) {
        copy_len = sizeof(version_str) - 1U;
    }
    memcpy(version_str, result->version, copy_len);
    version_str[copy_len] = '\0';
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_APP_VERSION, version_str);
    return ROE_SUCCESS;
}

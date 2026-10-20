//
// Created by jinxing on 2026/3/2.
//

#include "ui_ipc_response_types.h"
#include "lvgl/lvgl.h"
#include "ui_ipc_response_handler.h"
#include "ui_ipc_response_helpers.h"
#include "ui.h"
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
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseRestoreFactory);
}

ROE_S32 UiIpcHandleResponseFormatDisk(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseFormatDisk);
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
    if(ui_dialog_info_label == NULL) return ROE_FAILURE;
    lv_label_set_text(ui_dialog_info_label, version_str);
    return ROE_SUCCESS;
}

#include "response_types.h"
#include "response_handler.h"
#include "response_helpers.h"
#include "ui/ipc/product_port.h"
#include <string.h>

ROE_S32 UiIpcHandleResponseAdjustWifiSwitch(ROE_U8 * msgData)
{
    if(msgData == NULL) return ui_ipc_response_result(NULL, 0U, __func__);
    const UiResponseAdjustWifiSwitch * response = (const UiResponseAdjustWifiSwitch *)msgData;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_WIFI_SWITCH_RESULT, response);
    return ui_ipc_response_result(response, response->result, __func__);
}

ROE_S32 UiIpcHandleResponseGetWifiInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiResponseGetWifiInfo * result = (UiResponseGetWifiInfo *)msgData;
    if(result->result != 0U) {
        LV_LOG_WARN("[NETWORK][RSP] get wifi info failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }

    ui_ipc_wifi_info_t info = {0};
    char * fields[] = {info.ssid, info.password, info.video_url};
    const size_t caps[] = {sizeof(info.ssid), sizeof(info.password), sizeof(info.video_url)};
    msgData += sizeof(UiResponseGetWifiInfo);

    for(ROE_U8 i = 0; i < 3; i++) {
        ROE_U8 cur_len = *msgData++;
        size_t copy_len = cur_len;
        if(copy_len >= caps[i]) copy_len = caps[i] - 1U;
        memcpy(fields[i], msgData, copy_len);
        fields[i][copy_len] = '\0';
        msgData += cur_len;
    }

    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_WIFI_INFO, &info);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleResponseAdjustBluetoothSwitch(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseAdjustBluetoothSwitch);
}

ROE_S32 UiIpcHandleResponseAdjustStarFlashSwitch(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseAdjustStarFlashSwitch);
}

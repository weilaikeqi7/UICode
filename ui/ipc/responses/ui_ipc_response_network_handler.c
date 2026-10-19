//
// Created by jinxing on 2026/3/2.
//

#include "ui_ipc_response_types.h"
#include "lvgl/lvgl.h"
#include "ui_ipc_response_handler.h"
#include "ui_ipc_response_helpers.h"
#include "menu_visibility.h"
#include <string.h>

ROE_S32 UiIpcHandleResponseAdjustWifiSwitch(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseAdjustWifiSwitch);
}

ROE_S32 UiIpcHandleResponseGetWifiInfo(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_dialog_info_label == NULL) return ROE_FAILURE;
    UiResponseGetWifiInfo * result = (UiResponseGetWifiInfo *)msgData;
    /* 处理 WIFI 信息获取结果 */
    if(result->result != 0U) {
        LV_LOG_WARN("[NETWORK][RSP] get wifi info failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }

    char wifi_info[3][256] = {{0}}; // 0:ssid, 1:key, 2:rtspServerAddr
    msgData += sizeof(UiResponseGetWifiInfo);

    for(ROE_U8 index = 0; index < 3; index++) {
        ROE_U8 cur_len = *msgData++;
        ROE_SIZE copy_len = cur_len;
        if(copy_len >= sizeof(wifi_info[index])) {
            copy_len = sizeof(wifi_info[index]) - 1U;
        }
        memcpy(wifi_info[index], msgData, copy_len);
        wifi_info[index][copy_len] = '\0';
        msgData += cur_len;
    }

    char info_str[512];
    lv_snprintf(info_str, sizeof(info_str), "%s", lv_label_get_text(ui_dialog_info_label));
    LV_LOG_USER("Hotspot Name: %s", wifi_info[0]);
    LV_LOG_USER("Password: %s", wifi_info[1]);
    LV_LOG_USER("Video URL: %s", wifi_info[2]);
    lv_label_set_text_fmt(ui_dialog_info_label,
                          "Version:%s\nHotspot Name:%s\nPassword:%s\nVideo URL:%s",
                          info_str,
                          wifi_info[0],
                          wifi_info[1],
                          wifi_info[2]);
    show_menu_page3_item6_item5();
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
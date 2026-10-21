//
// Created by jinxing on 2026/3/2.
//

#include "response_types.h"
#include "lvgl/lvgl.h"
#include "response_handler.h"
#include "response_helpers.h"
#include "visibility.h"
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
    memset(info_str, 0, sizeof(info_str));
    lv_snprintf(info_str, sizeof(info_str), "%s", lv_label_get_text(ui_dialog_info_label));
    lv_label_set_text_fmt(ui_dialog_info_label,
                            "   Device name :  %s\n"
                            "   Password :         %s\n"
                            "   Video URL :        %s\n"
                            "   Version :              %s",
                            wifi_info[0],
                            wifi_info[1],
                            wifi_info[2],
                            info_str);
    menu_show_info_dialog();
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
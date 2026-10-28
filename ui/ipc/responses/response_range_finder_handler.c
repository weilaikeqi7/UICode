//
// Created by jinxing on 2026/3/2.
//

#include "response_types.h"
#include "response_handler.h"
#include "response_helpers.h"
#include "ui/ipc/product_port.h"

ROE_S32 UiIpcHandleResponseRangeFinderOperate(ROE_U8 * msgData)
{
    if(msgData == NULL) return ui_ipc_response_result(NULL, 0U, __func__);
    const UiResponseRangeFinderOperate * response = (const UiResponseRangeFinderOperate *)msgData;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RANGE_FINDER_OPERATE, response);
    return ui_ipc_response_result(response, response->result, __func__);
}

ROE_S32 UiIpcHandleResponseAdjustRangeFrequency(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseAdjustRangeFrequency);
}

ROE_S32 UiIpcHandleResponseAdjustRangeDuration(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseAdjustRangeDuration);
}


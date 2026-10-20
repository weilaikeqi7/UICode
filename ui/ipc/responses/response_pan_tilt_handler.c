//
// Created by jinxing on 2026/3/2.
//

#include "response_types.h"
#include "response_handler.h"
#include "response_helpers.h"

ROE_S32 UiIpcHandleResponsePanTiltMoveControl(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponsePanTiltMoveControl);
}

ROE_S32 UiIpcHandleResponsePanTiltSpeedControl(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponsePanTiltSpeedControl);
}


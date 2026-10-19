//
// Created by jinxing on 2026/2/11.
//

#include "ui_ipc_request_sender.h"
#include "ui_ipc_request_internal.h"
ROE_S32 UiIpcSendGetUserCommonConfigRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_GET_USER_COMMON_CONFIG, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendSetUserCommonConfigRequest(ROE_S32 msg_queue_id, UiRequestSetUserCommonConfig * set_user_common_config)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_SET_USER_COMMON_CONFIG,
                         set_user_common_config,
                         sizeof(UiRequestSetUserCommonConfig),
                         ROE_NULL);
}

ROE_S32 UiIpcSendGetUserMediaConfigRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG, ROE_NULL, 0, ROE_NULL);
}

ROE_S32 UiIpcSendSetUserMediaConfigRequest(ROE_S32 msg_queue_id, UiRequestSetUserMediaConfig * set_user_media_config)
{
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG,
                         set_user_media_config,
                         sizeof(UiRequestSetUserMediaConfig),
                         ROE_NULL);
}


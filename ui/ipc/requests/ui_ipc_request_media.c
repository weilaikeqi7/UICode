//
// Created by jinxing on 2026/2/11.
//

#include "ui_ipc_request_sender.h"
#include "ui_ipc_request_internal.h"

ROE_S32 UiIpcSendGetMediaFileListRequest(ROE_S32 msg_queue_id, UiRequestGetMediaFileList * get_media_file_list)
{
    if(!get_media_file_list || get_media_file_list->requestCount > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) {
        return ROE_FAILURE;
    }

    return UiIpcSendRequest(
        msg_queue_id,
        MSG_4_REQ_RES_GET_MEDIA_FILE_LIST,
        get_media_file_list,
        sizeof(UiRequestGetMediaFileList),
        ROE_NULL);
}

static ROE_S32 UiIpcSendDelOrPlayMediaFileRequest(ROE_S32 msg_queue_id,
                                                  ROE_S32 concrete_type,
                                                  const ROE_S8 * filename)
{
    if(filename == NULL) return ROE_FAILURE;

    UiIpcStringList str_data = {.string_num = 1, .p_string_list = {filename}};
    return UiIpcSendRequest(msg_queue_id, concrete_type, ROE_NULL, 0, &str_data);
}

ROE_S32 UiIpcSendDeleteMediaFileRequest(ROE_S32 msg_queue_id, const ROE_S8 * filename)
{
    return UiIpcSendDelOrPlayMediaFileRequest(msg_queue_id, MSG_4_REQ_RES_DEL_MEDIA_FILE, filename);
}

ROE_S32 UiIpcSendPlayMediaFileRequest(ROE_S32 msg_queue_id, const ROE_S8 * filename)
{
    return UiIpcSendDelOrPlayMediaFileRequest(msg_queue_id, MSG_4_REQ_RES_PLAY_MEDIA_FILE, filename);
}

ROE_S32 UiIpcSendPlayAdjacentMediaFileRequest(ROE_S32 msg_queue_id, ROE_U8 direction)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE, &direction, sizeof(direction), ROE_NULL);
}

ROE_S32 UiIpcSendStopMediaFilePlayRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY, ROE_NULL, 0, ROE_NULL);
}

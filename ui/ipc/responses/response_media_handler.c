//
// Created by jinxing on 2026/3/2.
//
// 媒体文件响应处理。
//
// 职责边界：这里只做「报文校验 + 变长条目指针步进」，然后把结果交给
// playback_bridge_* 处理。不再读写播放模块的状态、不再操作 LVGL 控件、
// 不再计算分页页码——那些都在 ui/business/playback/ 里。
//

#include "response_types.h"
#include "lvgl/lvgl.h"
#include "response_handler.h"
#include "response_helpers.h"
#include "ui/ipc/media_response_port.h"

ROE_S32 UiIpcHandleResponseExitPlaybackList(ROE_U8 * msgData)
{
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseExitPlaybackList);
}

ROE_S32 UiIpcHandleResponseGetMediaFileList(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;

    UiResponseGetMediaFileList * result = (UiResponseGetMediaFileList *)msgData;
    LV_LOG_USER("[MEDIA][RSP] list result:%u total:%u count:%u",
                (unsigned)result->result,
                (unsigned)result->totalCount,
                (unsigned)result->fileCount);
    if(result->result != 0U) {
        LV_LOG_WARN("[MEDIA][RSP] get file list failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }
    if(result->fileCount > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) {
        LV_LOG_WARN("[MEDIA][RSP] invalid file count:%u", (unsigned)result->fileCount);
        return ROE_FAILURE;
    }

    /* 变长条目只做指针步进；完整长度已在 message_validator 校验。 */
    UiMediaFileInfo * file_info[UI_MAX_MEDIA_FILE_NUM_ONE_PAGE];
    ROE_U8 fileCount = result->fileCount;
    ROE_U8 * file_data_ptr = result->fileData;
    for(ROE_U8 i = 0; i < fileCount; i++) {
        file_info[i] = (UiMediaFileInfo *)file_data_ptr;
        LV_LOG_USER("[MEDIA][RSP] item[%u] type:%u size:%lld duration:%d createTime:%u nameLength:%u name:%.*s",
                    (unsigned)i,
                    (unsigned)file_info[i]->type,
                    (long long)file_info[i]->size,
                    (int)file_info[i]->duration,
                    (unsigned)file_info[i]->createTime,
                    (unsigned)file_info[i]->nameLength,
                    (int)file_info[i]->nameLength,
                    (const char *)file_info[i]->name);
        file_data_ptr += sizeof(UiMediaFileInfo) + file_info[i]->nameLength;
    }

    const ui_ipc_media_response_ops_t * ops = ui_ipc_media_response_ops();
    if(ops == NULL || ops->on_file_list == NULL) return ROE_FAILURE;
    return ops->on_file_list(result, file_info);
}

ROE_S32 UiIpcHandleResponseDeleteMediaFile(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;

    /* 主控执行失败要在这里拦下：产品侧只在成功时重取列表，否则会把
     * 「删失败」当成功刷新，条目和页码一起走样。 */
    const UiResponseDeleteMediaFile * deleted = (const UiResponseDeleteMediaFile *)msgData;
    if(ui_ipc_response_result(deleted, deleted->result, __func__) != ROE_SUCCESS) {
        return ROE_FAILURE;
    }

    const ui_ipc_media_response_ops_t * ops = ui_ipc_media_response_ops();
    if(ops == NULL || ops->on_delete == NULL) return ROE_FAILURE;
    return ops->on_delete((UiResponseDeleteMediaFile *)msgData);
}

ROE_S32 UiIpcHandleResponsePlayMediaFile(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;

    const UiResponsePlayMediaFile * played = (const UiResponsePlayMediaFile *)msgData;
    if(ui_ipc_response_result(played, played->result, __func__) != ROE_SUCCESS) {
        return ROE_FAILURE;
    }

    const ui_ipc_media_response_ops_t * ops = ui_ipc_media_response_ops();
    if(ops == NULL || ops->on_play == NULL) return ROE_FAILURE;
    return ops->on_play((UiResponsePlayMediaFile *)msgData);
}

ROE_S32 UiIpcHandleResponsePlayAdjacentMediaFile(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;

    UiResponsePlayAdjacentMediaFile * result = (UiResponsePlayAdjacentMediaFile *)msgData;
    return ui_ipc_response_result(result, result->result, __func__);
}

ROE_S32 UiIpcHandleResponseStopMediaFilePlay(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;

    const ui_ipc_media_response_ops_t * ops = ui_ipc_media_response_ops();
    if(ops == NULL || ops->on_stop == NULL) return ROE_FAILURE;
    return ops->on_stop((UiResponseStopMediaFilePlay *)msgData);
}

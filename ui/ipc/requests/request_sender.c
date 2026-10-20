//
// Created by jinxing on 2026/2/11.
//

#include "ui_ipc_request_sender.h"
#include "ui_ipc_request_internal.h"
#include "ui_ipc_message.h"
#include "lvgl/lvgl.h"
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/time.h>

static ROE_SIZE roe_strlen(const char * str)
{
    return str ? strlen(str) : 0;
}

static ROE_S32 set_msg_header4_ui(UiIpcMessageHeader * head, ROE_U8 version, ROE_U8 concrete_type)
{
    struct timeval now;

    if(!head || gettimeofday(&now, ROE_NULL) != 0) {
        return ROE_FAILURE;
    }

    head->version = version;
    head->concreteMsgType = concrete_type;
    head->timestamp.seconds = (ROE_S64)now.tv_sec;
    head->timestamp.microseconds = (ROE_S64)now.tv_usec;
    return sizeof(UiIpcMessageHeader);
}

static ROE_S32 fill_extendstring_to_msg(ROE_U8 * buf,
                                      ROE_SIZE buf_size,
                                      const UiIpcStringList * str_data)
{
    if(!buf || !str_data || str_data->string_num > UI_MAX_EXTEND_STRING_NUM) {
        return ROE_FAILURE;
    }

    ROE_U8 string_count = str_data->string_num;
    const ROE_S8 * const * p_str = str_data->p_string_list;
    if(string_count > 0 && !p_str) {
        return ROE_FAILURE;
    }

    ROE_U8 * cur = buf;
    const ROE_U8 * current_text;
    ROE_U8 size;
    for(ROE_U8 index = 0; index < string_count; index++) {
        current_text = (const ROE_U8 *)p_str[index];
        if(!current_text) {
            return ROE_FAILURE;
        }
        ROE_SIZE str_len = roe_strlen((const char *)current_text);
        if(str_len >= UCHAR_MAX) {
            return ROE_FAILURE;
        }

        size = (ROE_U8)str_len;
        if(size) size++;

        if(buf_size < (ROE_SIZE)size + 1U) {
            return ROE_FAILURE;
        }
        memcpy(cur++, &size, sizeof(size));
        if(size) {
            memcpy(cur, current_text, size);
            cur += size;
        }
        buf_size -= (ROE_SIZE)size + 1U;
    }
    return (ROE_S32)(cur - buf);
}

static ROE_S32 fill_msg4_ui_transmission(ROE_U8 * buf,
                                       ROE_SIZE buf_size,
                                       const void * arg,
                                       ROE_S32 arg_size,
                                       const UiIpcStringList * str_data)
{
    if(!buf || arg_size < 0 || (arg_size > 0 && !arg) || (ROE_SIZE)arg_size > buf_size) {
        return ROE_FAILURE;
    }

    ROE_SIZE msg_text_added_size = 0;
    if(arg_size > 0) {
        memcpy(buf, arg, (ROE_SIZE)arg_size);
        msg_text_added_size = (ROE_SIZE)arg_size;
    }

    if(str_data) {
        ROE_S32 string_size = fill_extendstring_to_msg(buf + msg_text_added_size,
                                                    buf_size - msg_text_added_size,
                                                    str_data);
        if(string_size < 0 || (ROE_SIZE)string_size > buf_size - msg_text_added_size) {
            return ROE_FAILURE;
        }
        msg_text_added_size += (ROE_SIZE)string_size;
    }

    if(msg_text_added_size > (ROE_SIZE)INT_MAX) {
        return ROE_FAILURE;
    }
    return msg_text_added_size;
}

static ROE_S32 UiIpcSendRawMessage(ROE_S32 msg_queue_id, ROE_SL msgType, ROE_VOID * param)
{
    if(msg_queue_id < 0 || msgType < 1) {
        return ROE_FAILURE;
    }
    if(!param) {
        return ROE_FAILURE;
    }

    const UiIpcRequestBuildParams * ui_param = param;
    UiIpcMessageBuffer msg_buf = {.msgType = msgType};
    UiIpcRawData * raw = (UiIpcRawData *)(msg_buf.msgData);

    raw->dataLength = set_msg_header4_ui((UiIpcMessageHeader *)raw->data, ui_param->version, ui_param->concrete_type);
    if(raw->dataLength < 0 || (ROE_SIZE)raw->dataLength > sizeof(raw->data)) {
        return ROE_FAILURE;
    }

    ROE_S32 transmission_size = fill_msg4_ui_transmission(
        raw->data + raw->dataLength,
        sizeof(raw->data) - (ROE_SIZE)raw->dataLength,
        ui_param->p_format_param,
        ui_param->format_param_size,
        &ui_param->str_data);
    if(transmission_size < 0 || (ROE_SIZE)transmission_size > sizeof(raw->data) - (ROE_SIZE)raw->dataLength) {
        return ROE_FAILURE;
    }
    raw->dataLength += transmission_size;

    const size_t message_bytes = (size_t)raw->dataLength + sizeof(raw->dataLength);
    if(msgsnd(msg_queue_id, &msg_buf, message_bytes, IPC_NOWAIT) == -1) {
        LV_LOG_ERROR("[IPC][SEND] msgsnd failed type:%ld bytes:%zu errno:%d",
                     msgType,
                     message_bytes,
                     errno);
        return ROE_FAILURE;
    }

    LV_LOG_USER("[IPC][SEND] type:%ld concrete:%u payload:%d bytes:%zu",
                msgType,
                (unsigned)ui_param->concrete_type,
                raw->dataLength,
                message_bytes);

    return ROE_SUCCESS;
}

static ROE_S32 UiIpcSendMessage(ROE_S32 msg_queue_id,
                                      ROE_S32 msgType,
                                      const void * arg,
                                      ROE_S32 arg_size,
                                      const UiIpcStringList * p_str_data)
{
    if(msgType < MSG_4_REQ_RES_INIT || msgType >= MSG_4_REQ_RES_BUTT) {
        LV_LOG_ERROR("[IPC][SEND] invalid request type:%d", msgType);
        return ROE_FAILURE;
    }

    UiIpcRequestBuildParams ui_param = {.version = UI_IPC_MESSAGE_VERSION,
                                .concrete_type = ui_ipc_concrete_type(msgType),
                                .p_format_param = arg,
                                .format_param_size = arg_size,
                                .str_data = {0}};
    if(p_str_data) ui_param.str_data = *p_str_data;
    return UiIpcSendRawMessage(msg_queue_id, msgType, &ui_param);
}

ROE_S32 UiIpcSendRequest(ROE_S32 msg_queue_id,
                      ROE_S32 msgType,
                      const void * arg,
                      ROE_S32 arg_size,
                      const UiIpcStringList * p_str_data)
{
    return UiIpcSendMessage(msg_queue_id, msgType, arg, arg_size, p_str_data);
}

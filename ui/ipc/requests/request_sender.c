//
// 报文组帧与发送。
//
// 线上格式（msgType 之外的部分，msgsnd 只拷这一段）：
//   dataLength(4) | header(18) | 定长载荷 | 变长字符串段
// 字符串段每条 = 1 字节长度 + 内容，长度包含结尾 '\0'。
//
// 组帧只有 frame_append() 一处做边界检查，游标 used 始终等于已写字节数，
// 不再靠「返回值既是长度又是错误码」在中间层之间传递状态。
//

#include "request_internal.h"
#include "message.h"
#include "lvgl/lvgl.h"

#include <errno.h>
#include <limits.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/time.h>

static ROE_S32 frame_append(UiIpcRawData * raw, ROE_SIZE * used, const void * src, ROE_SIZE len)
{
    if(len == 0) return ROE_SUCCESS;
    if(src == NULL || *used > sizeof(raw->data) || len > sizeof(raw->data) - *used) {
        return ROE_FAILURE;
    }
    memcpy(raw->data + *used, src, len);
    *used += len;
    return ROE_SUCCESS;
}

static UiIpcTimestamp frame_timestamp(void)
{
    /* 时间戳不参与任何校验逻辑，取不到就填 0，不因此丢弃整条请求。 */
    UiIpcTimestamp timestamp = {0, 0};
    struct timeval now;
    if(gettimeofday(&now, ROE_NULL) == 0) {
        timestamp.seconds = (ROE_S64)now.tv_sec;
        timestamp.microseconds = (ROE_S64)now.tv_usec;
    }
    return timestamp;
}

static ROE_S32 frame_append_strings(UiIpcRawData * raw,
                                    ROE_SIZE * used,
                                    const ROE_S8 * const * strings,
                                    ROE_U8 string_count)
{
    for(ROE_U8 i = 0; i < string_count; i++) {
        const ROE_S8 * text = strings[i];
        if(text == NULL) return ROE_FAILURE;

        /*
         * 长度前缀含结尾 '\0'，故内容最长 254 字节，前缀为 255。
         * 空串也发 01 00：旧实现只发一个 0 长度字节，而接收侧
         * validate_length_prefixed_strings 要求每条长度 >= 1，会被判非法。
         */
        const ROE_SIZE len = strlen((const char *)text);
        if(len >= UCHAR_MAX) return ROE_FAILURE;

        const ROE_U8 prefixed = (ROE_U8)(len + 1U);
        if(frame_append(raw, used, &prefixed, sizeof(prefixed)) != ROE_SUCCESS) return ROE_FAILURE;
        if(frame_append(raw, used, text, prefixed) != ROE_SUCCESS) return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_send(ROE_S32 msg_queue_id,
                    ROE_SL msgType,
                    const void * payload,
                    ROE_SIZE payload_size,
                    const ROE_S8 * const * strings,
                    ROE_U8 string_count)
{
    if(msg_queue_id < 0 || msgType < MSG_4_REQ_RES_INIT || msgType >= MSG_4_REQ_RES_BUTT) {
        LV_LOG_ERROR("[IPC][SEND] invalid target queue:%ld type:%ld", (long)msg_queue_id, (long)msgType);
        return ROE_FAILURE;
    }
    if(payload_size > 0 && payload == NULL) return ROE_FAILURE;
    if(string_count > 0 && strings == NULL) return ROE_FAILURE;
    if(payload_size > MAX_ROE_IPC_DATA_LENGTH - sizeof(UiIpcMessageHeader)) return ROE_FAILURE;

    UiIpcMessageBuffer msg = {.msgType = msgType};
    UiIpcRawData * raw = (UiIpcRawData *)msg.msgData;
    ROE_SIZE used = 0;

    const UiIpcMessageHeader header = {
        .version = UI_IPC_MESSAGE_VERSION,
        .concreteMsgType = ui_ipc_concrete_type(msgType),
        .timestamp = frame_timestamp(),
    };

    if(frame_append(raw, &used, &header, sizeof(header)) != ROE_SUCCESS ||
       frame_append(raw, &used, payload, payload_size) != ROE_SUCCESS ||
       frame_append_strings(raw, &used, strings, string_count) != ROE_SUCCESS) {
        LV_LOG_WARN("[IPC][SEND] frame overflow type:%ld payload:%u strings:%u",
                    (long)msgType, (unsigned)payload_size, (unsigned)string_count);
        return ROE_FAILURE;
    }

    raw->dataLength = (ROE_S32)used;
    const size_t message_bytes = (size_t)used + sizeof(raw->dataLength);
    if(msgsnd(msg_queue_id, &msg, message_bytes, IPC_NOWAIT) != 0) {
        LV_LOG_ERROR("[IPC][SEND] msgsnd failed type:%ld bytes:%u errno:%d",
                     (long)msgType, (unsigned)message_bytes, errno);
        return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

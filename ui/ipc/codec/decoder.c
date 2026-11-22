#include "ui/ipc/codec/decoder.h"

#include <limits.h>
#include <string.h>
#include <sys/time.h>

static ROE_S32 frame_append(UiIpcRawData * raw, ROE_SIZE * used, const void * src, ROE_SIZE len)
{
    if(len == 0U) return ROE_SUCCESS;
    if(src == NULL || *used > sizeof(raw->data) || len > sizeof(raw->data) - *used) {
        return ROE_FAILURE;
    }
    memcpy(raw->data + *used, src, len);
    *used += len;
    return ROE_SUCCESS;
}

static UiIpcTimestamp make_timestamp(void)
{
    UiIpcTimestamp ts = {0, 0};
    struct timeval now;
    if(gettimeofday(&now, NULL) == 0) {
        ts.seconds = (int64_t)now.tv_sec;
        ts.microseconds = (int64_t)now.tv_usec;
    }
    return ts;
}

static ROE_S32 append_strings(UiIpcRawData * raw,
                              ROE_SIZE * used,
                              const char * const * strings,
                              ROE_U8 string_count)
{
    for(ROE_U8 i = 0; i < string_count; i++) {
        const char * text = strings[i];
        if(text == NULL) return ROE_FAILURE;
        ROE_SIZE len = strlen(text);
        /* 长度前缀含结尾 '\0'，最大内容 254B，空串编码为 0x01 0x00（与主控协议一致）。 */
        if(len >= UCHAR_MAX) return ROE_FAILURE;
        ROE_U8 prefixed = (ROE_U8)(len + 1U);
        if(frame_append(raw, used, &prefixed, sizeof(prefixed)) != ROE_SUCCESS) return ROE_FAILURE;
        if(frame_append(raw, used, text, prefixed) != ROE_SUCCESS) return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_encode_frame(ROE_SL msg_type,
                            const void * payload,
                            ROE_SIZE payload_size,
                            const char * const * strings,
                            ROE_U8 string_count,
                            UiIpcMessageBuffer * out_msg,
                            ROE_SIZE * out_bytes)
{
    if(out_msg == NULL || out_bytes == NULL) return ROE_FAILURE;
    if(payload_size > 0U && payload == NULL) return ROE_FAILURE;
    if(string_count > 0U && strings == NULL) return ROE_FAILURE;
    if(payload_size > MAX_ROE_IPC_DATA_LENGTH - sizeof(UiIpcMessageHeader)) return ROE_FAILURE;

    memset(out_msg, 0, sizeof(*out_msg));
    out_msg->msgType = msg_type;
    UiIpcRawData * raw = (UiIpcRawData *)out_msg->msgData;
    ROE_SIZE used = 0U;

    const UiIpcMessageHeader header = {
        .version = UI_IPC_MESSAGE_VERSION,
        .concreteMsgType = ui_ipc_concrete_type(msg_type),
        .timestamp = make_timestamp(),
    };

    if(frame_append(raw, &used, &header, sizeof(header)) != ROE_SUCCESS ||
       frame_append(raw, &used, payload, payload_size) != ROE_SUCCESS ||
       append_strings(raw, &used, strings, string_count) != ROE_SUCCESS) {
        return ROE_FAILURE;
    }

    raw->dataLength = (ROE_S32)used;
    *out_bytes = used + sizeof(raw->dataLength);
    return ROE_SUCCESS;
}

static void copy_wire_string(const ROE_U8 * src, ROE_U8 wire_len, char * dst, ROE_SIZE cap)
{
    if(dst == NULL || cap == 0U) return;
    ROE_SIZE copy_len = wire_len;
    if(copy_len >= cap) copy_len = cap - 1U;
    if(copy_len > 0U) memcpy(dst, src, copy_len);
    dst[copy_len] = '\0';
}

ROE_S32 ui_ipc_decode_resource_paths(const UiNotificationResourcePathInfo * wire,
                                     ui_ipc_resource_paths_t * out)
{
    if(wire == NULL || out == NULL) return ROE_FAILURE;
    memset(out, 0, sizeof(*out));

    char * dsts[4] = {out->album, out->thumbnail, out->reticle, out->translate};
    const ROE_SIZE caps[4] = {sizeof(out->album), sizeof(out->thumbnail),
                              sizeof(out->reticle), sizeof(out->translate)};
    const ROE_U8 * ptr = wire->pathData;
    for(int i = 0; i < 4; i++) {
        ROE_U8 len = *ptr++;
        copy_wire_string(ptr, len, dsts[i], caps[i]);
        ptr += len;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_decode_reticle_update(const UiNotificationReticleInfoUpdate * wire,
                                     ui_ipc_reticle_update_t * out)
{
    if(wire == NULL || out == NULL || wire->reticleCount < 0) return ROE_FAILURE;
    memset(out, 0, sizeof(*out));

    ROE_U8 count = (ROE_U8)wire->reticleCount;
    if(count > UI_MAX_DIVIDING_PLATES_NUM) count = UI_MAX_DIVIDING_PLATES_NUM;
    out->count = count;

    const ROE_U8 * ptr = wire->reticleData;
    for(ROE_U8 i = 0; i < count; i++) {
        const UiReticleEntry * entry = (const UiReticleEntry *)ptr;
        ui_ipc_reticle_entry_t * dst = &out->entries[i];
        dst->item_index = i;
        dst->state = entry->state;
        dst->width = entry->width;
        dst->height = entry->height;
        dst->display_x = entry->displayX;
        dst->display_y = entry->displayY;
        dst->cutting_x = entry->cuttingX;
        dst->cutting_y = entry->cuttingY;
        dst->cutting_width = entry->cuttingWidth;
        dst->cutting_height = entry->cuttingHeight;
        copy_wire_string(entry->name, entry->nameLength, dst->name, sizeof(dst->name));
        ptr += sizeof(UiReticleEntry) + entry->nameLength;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_decode_version_info(const UiResponseGetAppVersion * wire,
                                   ui_ipc_version_info_t * out)
{
    if(wire == NULL || out == NULL) return ROE_FAILURE;
    memset(out, 0, sizeof(*out));
    out->result = wire->result;
    copy_wire_string(wire->version, wire->versionLength, out->version, sizeof(out->version));
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_decode_wifi_info(const UiResponseGetWifiInfo * wire,
                                ui_ipc_wifi_info_t * out)
{
    if(wire == NULL || out == NULL) return ROE_FAILURE;
    memset(out, 0, sizeof(*out));
    out->result = wire->result;

    char * dsts[3] = {out->ssid, out->password, out->video_url};
    const ROE_SIZE caps[3] = {sizeof(out->ssid), sizeof(out->password), sizeof(out->video_url)};
    const ROE_U8 * ptr = wire->wifiData;
    for(int i = 0; i < 3; i++) {
        ROE_U8 len = *ptr++;
        copy_wire_string(ptr, len, dsts[i], caps[i]);
        ptr += len;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_decode_media_list(const UiResponseGetMediaFileList * wire,
                                 ui_ipc_media_list_t * out)
{
    if(wire == NULL || out == NULL) return ROE_FAILURE;
    memset(out, 0, sizeof(*out));
    out->result = wire->result;
    out->total_count = wire->totalCount;

    ROE_U8 count = wire->fileCount;
    if(count > UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) return ROE_FAILURE;
    out->count = count;

    const ROE_U8 * ptr = wire->fileData;
    for(ROE_U8 i = 0; i < count; i++) {
        const UiMediaFileInfo * info = (const UiMediaFileInfo *)ptr;
        ui_ipc_media_item_t * dst = &out->items[i];
        dst->type = info->type;
        dst->size = info->size;
        dst->duration = info->duration;
        dst->create_time = info->createTime;
        copy_wire_string(info->name, info->nameLength, dst->filename, sizeof(dst->filename));
        ptr += sizeof(UiMediaFileInfo) + info->nameLength;
    }
    return ROE_SUCCESS;
}

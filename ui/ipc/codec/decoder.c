/*
 * 【编解码层｜实现】出站组帧 + 入站变长解码，均在 UI 线程调用。
 * 出站：ui_ipc_encode_frame 按 dataLength|header|payload|strings 顺序拼装，
 *       dataLength 最后回填；整帧 memset 清零保证未用尾部字节确定。
 * 入站：5 个解码器的前提是帧已通过 ui_ipc_validate_message（长度/条数/
 *       字符串边界均已核实），因此这里指针推进不再重复判界，只做
 *       容量截断与条数钳位等防御；wire -> DTO 为值拷贝，回调返回后
 *       原始帧即可复用。
 */
#include "ui/ipc/codec/decoder.h"

#include <limits.h>
#include <string.h>
#include <sys/time.h>

/* 向 data 区追加 len 字节。溢出安全写法：用 len > cap - *used 而非
 * used + len > cap，避免加法回绕；*used 由调用方在锁外单线程推进。 */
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

/* 取本机墙钟填帧头时间戳；取失败时保持全 0（时间戳仅供对端参考，不值得失败）。 */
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

/*
 * 统一出站组帧（UI 线程；client 发送与模拟器 push_frame 共用）。
 * 步骤：整帧清零 -> 填 SysV msgType -> 依次追加 18B 帧头/定长载荷/变长字符串
 *       -> 回填 dataLength -> 输出 mtext 字节数。
 * 容量：payload 先做静态上限检查（预留帧头 18B），字符串追加由 frame_append
 *       兜底判界；任一步失败整帧作废（out_msg 内容不可用）。
 * 所有权：out_msg 为调用方栈/静态缓冲区，本函数只写不管生命周期。
 */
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
    /* msgData 与 UiIpcRawData 布局逐字节重叠（见 message.h），强转安全 */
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

    /* dataLength 只统计 data 区有效字节，不含自身 4B */
    raw->dataLength = (ROE_S32)used;
    *out_bytes = used + sizeof(raw->dataLength);
    return ROE_SUCCESS;
}

/* wire 字符串 -> 定长 char 数组：wire_len 含 '\0'；超容量时截断到 cap-1
 * 并手动补 '\0'，保证 DTO 字符串永远可安全 printf/strcmp。 */
static void copy_wire_string(const ROE_U8 * src, ROE_U8 wire_len, char * dst, ROE_SIZE cap)
{
    if(dst == NULL || cap == 0U) return;
    ROE_SIZE copy_len = wire_len;
    if(copy_len >= cap) copy_len = cap - 1U;
    if(copy_len > 0U) memcpy(dst, src, copy_len);
    dst[copy_len] = '\0';
}

/* 解码资源路径通知：固定 4 段字符串，顺序 album/thumbnail/reticle/translate
 * 为协议约定（与固件 3.1.2 一致），不可调换。入参已通过校验，ptr 推进安全。 */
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

/* 解码分划更新通知：逐条拷贝 18B 定长头 + 名称到 DTO。
 * pack(1) 结构体对齐为 1，在任意字节偏移处强转 UiReticleEntry* 均合法。 */
ROE_S32 ui_ipc_decode_reticle_update(const UiNotificationReticleInfoUpdate * wire,
                                     ui_ipc_reticle_update_t * out)
{
    if(wire == NULL || out == NULL || wire->reticleCount < 0) return ROE_FAILURE;
    memset(out, 0, sizeof(*out));

    ROE_U8 count = (ROE_U8)wire->reticleCount;
    /* 防御性钳位（validator 已拒绝 >3，这里双保险，避免 DTO 数组越界） */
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
        /* 条目步进 = 18B 定长头 + 变长名称（长度含 '\0'） */
        ptr += sizeof(UiReticleEntry) + entry->nameLength;
    }
    return ROE_SUCCESS;
}

/* 解码版本响应：单段变长版本字符串 -> DTO。 */
ROE_S32 ui_ipc_decode_version_info(const UiResponseGetAppVersion * wire,
                                   ui_ipc_version_info_t * out)
{
    if(wire == NULL || out == NULL) return ROE_FAILURE;
    memset(out, 0, sizeof(*out));
    out->result = wire->result;
    copy_wire_string(wire->version, wire->versionLength, out->version, sizeof(out->version));
    return ROE_SUCCESS;
}

/* 解码 WiFi 信息响应：固定 3 段字符串，顺序 ssid/password/video_url 为协议约定。 */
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

/* 解码媒体列表响应：逐条拷贝到 DTO；total_count 透传总数供分页 UI。
 * 与分划的"钳位"策略不同：本页条数 >12 直接整帧失败——列表页完整性
 * 比尽力展示更重要（半页数据会误导分页状态机）。 */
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

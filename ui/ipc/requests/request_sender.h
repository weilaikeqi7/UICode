#ifndef ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H
#define ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H

#include "request_types.h"

/*
 * 大部分 UiIpcSend*Request 的声明由 request_list.h 生成。
 * 函数签名与历史手写版本完全一致：载荷类型由原型检查，
 * 传错指针类型是编译错误，不会静默发出内容错误的合法报文。
 *
 * 不要在本文件手写新的请求声明，请到 request_list.h 加一行。
 * CHECKED / VALUE 的签名其实也能生成，目前集中在下方手写是为了让
 * 参数名保留业务含义（camera_exposure 而不是 request）。
 */

#define UI_REQ(name, msgType, PayloadType) \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id, PayloadType * request);
#define UI_REQ_EMPTY(name, msgType) \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id);
#define UI_REQ_CHECKED(name, msgType, PayloadType)
#define UI_REQ_VALUE(name, msgType, PayloadType)
#define UI_REQ_STRING(name, msgType)

#include "request_list.h"

#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_CHECKED
#undef UI_REQ_VALUE
#undef UI_REQ_STRING

/* ---- CHECKED：定长载荷 + 发送前业务校验，函数体手写 ---- */

ROE_S32 UiIpcSendCameraExposureRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraExposure * camera_exposure);
ROE_S32 UiIpcSendRecordMediaFileRequest(ROE_S32 msg_queue_id, UiRequestRecordMediaFile * record_media_file);
ROE_S32 UiIpcSendInfraredManualRemoveBadPixelRequest(
    ROE_S32 msg_queue_id,
    UiRequestInfraredManualRemoveBadPixel * manual_remove_bad_pixel);
ROE_S32 UiIpcSendInfraredSdNucRequest(ROE_S32 msg_queue_id, UiRequestInfraredSdNuc * infrared_sd_nuc);
ROE_S32 UiIpcSendGetMediaFileListRequest(ROE_S32 msg_queue_id, UiRequestGetMediaFileList * get_media_file_list);

/* ---- VALUE：定长载荷，参数按值传递（历史签名） ---- */

ROE_S32 UiIpcSendPlayAdjacentMediaFileRequest(ROE_S32 msg_queue_id, ROE_U8 direction);

/* ---- STRING：无定长载荷，载荷是变长文件名 ---- */

ROE_S32 UiIpcSendDeleteMediaFileRequest(ROE_S32 msg_queue_id, const ROE_S8 * filename);
ROE_S32 UiIpcSendPlayMediaFileRequest(ROE_S32 msg_queue_id, const ROE_S8 * filename);

/*
 * 表驱动入口（可选）。与上面的具名函数等价，适合按 id 遍历、动态选择消息的场景。
 * 注意：这里载荷是 const void *，编译器不再检查类型配对，
 * 能写具名函数就优先用具名函数。
 */
typedef enum {
#define UI_REQ(name, msgType, PayloadType) UI_REQ_ID_##name,
#define UI_REQ_EMPTY(name, msgType) UI_REQ_ID_##name,
#define UI_REQ_CHECKED(name, msgType, PayloadType) UI_REQ_ID_##name,
#define UI_REQ_VALUE(name, msgType, PayloadType) UI_REQ_ID_##name,
#define UI_REQ_STRING(name, msgType) UI_REQ_ID_##name,
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_CHECKED
#undef UI_REQ_VALUE
#undef UI_REQ_STRING
    UI_REQ_ID_COUNT
} UiIpcRequestId;

/*
 * 协议描述表：类型码与载荷大小出自清单同一行，不可能不一致。
 * kind 标明载荷形态，UI_IPC_REQ_STRING 的 payloadSize 恒为 0（发送时才知道）。
 */
typedef enum {
    UI_IPC_REQ_FIXED = 0,   /* 定长载荷，可用 ui_ipc_request() 发送 */
    UI_IPC_REQ_EMPTY,       /* 无载荷，可用 ui_ipc_request() 发送 */
    UI_IPC_REQ_CHECKED,     /* 定长载荷 + 业务校验，必须用具名函数 */
    UI_IPC_REQ_VALUE,       /* 定长载荷按值传参，必须用具名函数 */
    UI_IPC_REQ_STRING       /* 变长字符串载荷，必须用具名函数 */
} UiIpcRequestKind;

typedef struct {
    ROE_SL msgType;
    ROE_U16 payloadSize;
    ROE_U8 kind;   /* UiIpcRequestKind */
} UiIpcRequestDesc;

const UiIpcRequestDesc * ui_ipc_request_desc(UiIpcRequestId id);
const char * ui_ipc_request_name(UiIpcRequestId id);

/* 按 id 发送。只支持 FIXED / EMPTY，其余三类必须走具名函数。 */
ROE_S32 ui_ipc_request(ROE_S32 msg_queue_id, UiIpcRequestId id, const void * payload);

#endif // ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H

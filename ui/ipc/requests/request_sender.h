#ifndef ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H
#define ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H

#include "request_types.h"

/*
 * 所有 UiIpcSend*Request 的声明由 request_list.h 生成。
 * 函数签名与历史手写版本完全一致：载荷类型由原型检查，
 * 传错指针类型是编译错误，不会静默发出内容错误的合法报文。
 *
 * 不要在本文件手写新的请求声明，请到 request_list.h 加一行。
 */

#define UI_REQ(name, msgType, PayloadType) \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id, PayloadType * request);
#define UI_REQ_EMPTY(name, msgType) \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id);
/* CUSTOM 项签名各不相同（字符串段、按值传参），在下方手写声明。 */
#define UI_REQ_CUSTOM(name, msgType, size)

#include "request_list.h"

#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_CUSTOM

/* ---- CUSTOM：带业务校验或变长字符串段，签名各异，声明与定义都手写 ---- */

ROE_S32 UiIpcSendCameraExposureRequest(ROE_S32 msg_queue_id, UiRequestAdjustCameraExposure * camera_exposure);
ROE_S32 UiIpcSendRecordMediaFileRequest(ROE_S32 msg_queue_id, UiRequestRecordMediaFile * record_media_file);
ROE_S32 UiIpcSendInfraredManualRemoveBadPixelRequest(
    ROE_S32 msg_queue_id,
    UiRequestInfraredManualRemoveBadPixel * manual_remove_bad_pixel);
ROE_S32 UiIpcSendInfraredSdNucRequest(ROE_S32 msg_queue_id, UiRequestInfraredSdNuc * infrared_sd_nuc);
ROE_S32 UiIpcSendGetMediaFileListRequest(ROE_S32 msg_queue_id, UiRequestGetMediaFileList * get_media_file_list);
ROE_S32 UiIpcSendPlayAdjacentMediaFileRequest(ROE_S32 msg_queue_id, ROE_U8 direction);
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
#define UI_REQ_CUSTOM(name, msgType, size) UI_REQ_ID_##name,
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_CUSTOM
    UI_REQ_ID_COUNT
} UiIpcRequestId;

/* 协议描述表：类型码与载荷大小出自清单同一行，不可能不一致。 */
typedef struct {
    ROE_SL msgType;
    ROE_U16 payloadSize;
    ROE_U8 hasPayload;   /* 0 = 无载荷 / 纯字符串段 */
} UiIpcRequestDesc;

const UiIpcRequestDesc * ui_ipc_request_desc(UiIpcRequestId id);
const char * ui_ipc_request_name(UiIpcRequestId id);

/* 按 id 发送。CUSTOM 项走各自的手写函数（校验、字符串段逻辑不在这里）。 */
ROE_S32 ui_ipc_request(ROE_S32 msg_queue_id, UiIpcRequestId id, const void * payload);

#endif // ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H

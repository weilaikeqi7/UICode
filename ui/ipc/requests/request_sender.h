#ifndef ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H
#define ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H

#include "request_types.h"
#include "request_internal.h"   /* UI_IPC_REQF_*：清单里的 flags 常量 */

/*
 * 具名函数的声明由 request_list.h 生成（变长的两条除外，见文件末尾）。
 * 函数签名与历史手写版本完全一致：载荷类型由原型检查，
 * 传错指针类型是编译错误，不会静默发出内容错误的合法报文。
 *
 * 不要在本文件手写新的请求声明，请到 request_list.h 加一行。
 * 需要业务校验的请求在清单里加 UI_IPC_REQF_VALIDATE 标志，
 * 校验函数 ui_ipc_validate_<name>(const void *) 仍手写在业务 .c 里。
 * 声明统一放在下方手写，避免在清单里混入不产生请求条目的注解。
 */

ROE_S32 ui_ipc_validate_CameraExposure(const void * payload);
ROE_S32 ui_ipc_validate_RecordMediaFile(const void * payload);
ROE_S32 ui_ipc_validate_InfraredManualRemoveBadPixel(const void * payload);
ROE_S32 ui_ipc_validate_InfraredSdNuc(const void * payload);
ROE_S32 ui_ipc_validate_GetMediaFileList(const void * payload);

/* 参数形式与定义处保持一致：VALUE_ARG 项按值传递，其余传指针。 */
#define UI_IPC_DECL_ARG_0(T) T * request
#define UI_IPC_DECL_ARG_1(T) T * request
#define UI_IPC_DECL_ARG_2(T) T request
#define UI_IPC_DECL_ARG_3(T) T request
#define UI_IPC_DECL_CAT_(a, b) a##b
#define UI_IPC_DECL_CAT(a, b) UI_IPC_DECL_CAT_(a, b)

#define UI_REQ(name, msgType, flags, PayloadType) \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id, \
                                     UI_IPC_DECL_CAT(UI_IPC_DECL_ARG_, flags)(PayloadType));
#define UI_REQ_EMPTY(name, msgType) \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id);
#define UI_REQ_VAR(name, msgType)

#include "request_list.h"

#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR

/* ---- 变长载荷：参数是文件名，声明与定义都手写 ---- */

ROE_S32 UiIpcSendDeleteMediaFileRequest(ROE_S32 msg_queue_id, const ROE_S8 * filename);
ROE_S32 UiIpcSendPlayMediaFileRequest(ROE_S32 msg_queue_id, const ROE_S8 * filename);

/*
 * 表驱动入口（可选）。与上面的具名函数等价，适合按 id 遍历、动态选择消息的场景。
 * 注意：这里载荷是 const void *，编译器不再检查类型配对，
 * 能写具名函数就优先用具名函数。
 */
typedef enum {
#define UI_REQ(name, msgType, flags, PayloadType) UI_REQ_ID_##name,
#define UI_REQ_EMPTY(name, msgType) UI_REQ_ID_##name,
#define UI_REQ_VAR(name, msgType) UI_REQ_ID_##name,
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR
    UI_REQ_ID_COUNT
} UiIpcRequestId;

/*
 * 协议描述表：类型码与载荷大小出自清单同一行，不可能不一致。
 * kind 只描述载荷形态（定长 / 空 / 变长）；
 * 「是否需要业务校验」是 flags 的事，与 kind 正交，见 flags 字段。
 */
typedef enum {
    UI_IPC_REQ_FIXED = 0,   /* 定长载荷 */
    UI_IPC_REQ_EMPTY,       /* 无载荷 */
    UI_IPC_REQ_VAR          /* 变长载荷 */
} UiIpcRequestKind;

typedef struct {
    ROE_SL msgType;
    ROE_U16 payloadSize; /* UI_IPC_REQ_VAR 恒为 0，长度发送时才知道 */
    ROE_U8 kind;         /* UiIpcRequestKind */
    ROE_U8 flags;        /* UI_IPC_REQF_* */
} UiIpcRequestDesc;

const UiIpcRequestDesc * ui_ipc_request_desc(UiIpcRequestId id);
const char * ui_ipc_request_name(UiIpcRequestId id);

/* 按 id 发送。只支持 FIXED / EMPTY，变长项必须走具名函数。 */
ROE_S32 ui_ipc_request(ROE_S32 msg_queue_id, UiIpcRequestId id, const void * payload);

#endif // ZKSL_75_6LC_UI_IPC_REQUEST_SENDER_H

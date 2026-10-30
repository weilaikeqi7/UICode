//
// 请求协议描述表与表驱动入口。全部由 request_list.h 生成，
// 与具名函数共用同一份清单，因此类型码、载荷大小、函数定义不可能互相脱节。
//

#include "request_sender.h"
#include "request_internal.h"

static const UiIpcRequestDesc g_request_desc[UI_REQ_ID_COUNT] = {
#define UI_REQ(name, msgType, flags, PayloadType) \
    [UI_REQ_ID_##name] = {msgType, (ROE_U16)sizeof(PayloadType), UI_IPC_REQ_FIXED, (ROE_U8)(flags)},
#define UI_REQ_EMPTY(name, msgType) \
    [UI_REQ_ID_##name] = {msgType, 0, UI_IPC_REQ_EMPTY, 0},
#define UI_REQ_VAR(name, msgType) \
    [UI_REQ_ID_##name] = {msgType, 0, UI_IPC_REQ_VAR, 0},
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR
};

static const char * const g_request_name[UI_REQ_ID_COUNT] = {
#define UI_REQ(name, msgType, flags, PayloadType) [UI_REQ_ID_##name] = #name,
#define UI_REQ_EMPTY(name, msgType) [UI_REQ_ID_##name] = #name,
#define UI_REQ_VAR(name, msgType) [UI_REQ_ID_##name] = #name,
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR
};

const UiIpcRequestDesc * ui_ipc_request_desc(UiIpcRequestId id)
{
    if(id < 0 || id >= UI_REQ_ID_COUNT) return ROE_NULL;
    return &g_request_desc[id];
}

const char * ui_ipc_request_name(UiIpcRequestId id)
{
    if(id < 0 || id >= UI_REQ_ID_COUNT) return ROE_NULL;
    return g_request_name[id];
}

/*
 * 表驱动发送只覆盖 FIXED / EMPTY 两类。
 * 变长载荷不是一个 const void * 能描述的，必须走具名函数。
 * 带 UI_IPC_REQF_VALIDATE 标志的定长项可以走这里：校验由具名函数负责，
 * 表驱动入口不重复业务规则，调用方需要校验时就用具名函数。
 */
ROE_S32 ui_ipc_request(ROE_S32 msg_queue_id, UiIpcRequestId id, const void * payload)
{
    const UiIpcRequestDesc * desc = ui_ipc_request_desc(id);
    if(desc == ROE_NULL) return ROE_FAILURE;
    if(desc->kind != UI_IPC_REQ_FIXED && desc->kind != UI_IPC_REQ_EMPTY) return ROE_FAILURE;

    return ui_ipc_send(msg_queue_id, desc->msgType, payload, desc->payloadSize, ROE_NULL, 0);
}

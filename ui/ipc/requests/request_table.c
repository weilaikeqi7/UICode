//
// 请求协议描述表与表驱动入口。全部由 request_list.h 生成，
// 与具名函数共用同一份清单，因此类型码、载荷大小、函数定义不可能互相脱节。
//

#include "request_sender.h"
#include "request_internal.h"

static const UiIpcRequestDesc g_request_desc[UI_REQ_ID_COUNT] = {
#define UI_REQ(name, msgType, PayloadType) \
    [UI_REQ_ID_##name] = {msgType, (ROE_U16)sizeof(PayloadType), 1},
#define UI_REQ_EMPTY(name, msgType) \
    [UI_REQ_ID_##name] = {msgType, 0, 0},
#define UI_REQ_CUSTOM(name, msgType, size) \
    [UI_REQ_ID_##name] = {msgType, (ROE_U16)(size), 0},
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_CUSTOM
};

static const char * const g_request_name[UI_REQ_ID_COUNT] = {
#define UI_REQ(name, msgType, PayloadType) [UI_REQ_ID_##name] = #name,
#define UI_REQ_EMPTY(name, msgType) [UI_REQ_ID_##name] = #name,
#define UI_REQ_CUSTOM(name, msgType, size) [UI_REQ_ID_##name] = #name,
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_CUSTOM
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
 * 纯定长与无载荷请求的表驱动发送。
 * CUSTOM 项（带校验 / 字符串段 / 按值传参）必须走各自的具名函数，
 * 在这里拒绝而不是绕过校验直接组帧。
 */
ROE_S32 ui_ipc_request(ROE_S32 msg_queue_id, UiIpcRequestId id, const void * payload)
{
    const UiIpcRequestDesc * desc = ui_ipc_request_desc(id);
    if(desc == ROE_NULL) return ROE_FAILURE;

    switch(id) {
#define UI_REQ(name, msgType, PayloadType) case UI_REQ_ID_##name: break;
#define UI_REQ_EMPTY(name, msgType) case UI_REQ_ID_##name: break;
#define UI_REQ_CUSTOM(name, msgType, size) \
    case UI_REQ_ID_##name: return ROE_FAILURE;
#include "request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_CUSTOM
    default: return ROE_FAILURE;
    }

    return ui_ipc_send(msg_queue_id, desc->msgType, payload, desc->payloadSize, ROE_NULL, 0);
}

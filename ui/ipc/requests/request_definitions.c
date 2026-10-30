//
// 纯定长与无载荷请求的函数定义，全部由 request_list.h 生成。
//
// 签名与历史手写版本一致，载荷类型由原型检查。
// 带业务校验（CHECKED）、字符串段（STRING）、按值传参（VALUE）的项不在这里，
// 见 request_queries_operations.c 与 request_media.c。
//

#include "request_sender.h"
#include "request_internal.h"

#define UI_REQ(name, msgType, PayloadType)                              \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id, PayloadType * request) \
    {                                                                   \
        return ui_ipc_send(msg_queue_id, msgType, request, sizeof(PayloadType), ROE_NULL, 0); \
    }

#define UI_REQ_EMPTY(name, msgType)                                     \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id)              \
    {                                                                   \
        return ui_ipc_send(msg_queue_id, msgType, ROE_NULL, 0, ROE_NULL, 0); \
    }

#define UI_REQ_CHECKED(name, msgType, PayloadType)
#define UI_REQ_VALUE(name, msgType, PayloadType)
#define UI_REQ_STRING(name, msgType)

#include "request_list.h"

#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_CHECKED
#undef UI_REQ_VALUE
#undef UI_REQ_STRING

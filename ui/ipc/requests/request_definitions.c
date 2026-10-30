//
// 定长与无载荷请求的函数定义，全部由 request_list.h 生成。
//
// 签名与历史手写版本一致，载荷类型由原型检查。
// 需要业务校验的请求在清单里带 UI_IPC_REQF_VALIDATE 标志，生成器会在组帧前
// 调用手写的 ui_ipc_validate_<name>()；校验逻辑本身留在业务 .c 里。
// 变长载荷（UI_REQ_VAR）不在这里，见 request_media.c。
//

#include "request_sender.h"
#include "request_internal.h"

/*
 * 按值传参的项（UI_IPC_REQF_VALUE_ARG）组帧时取局部变量地址，
 * 其余项直接用调用方传进来的指针。签名保持历史形式，调用点无需改动。
 */
#define UI_IPC_ARG_0(T) T * request
#define UI_IPC_ARG_1(T) T * request
#define UI_IPC_ARG_2(T) T request

/*
 * 校验：带 VALIDATE 标志的项在组帧前调 ui_ipc_validate_<name>()，
 * 校验函数统一收 const void *，在手写处自己还原类型。
 */
#define UI_IPC_CHECK_0(name, payload) ((void)0)
#define UI_IPC_CHECK_1(name, payload)                       \
    do {                                                    \
        if(ui_ipc_validate_##name(payload) != ROE_SUCCESS) return ROE_FAILURE; \
    } while(0)

/*
 * flags 是宏（UI_IPC_REQF_VALIDATE 等），必须先展开成数字再拼接宏名。
 * 直接写 UI_IPC_ARG_##flags 会得到 UI_IPC_ARG_UI_IPC_REQF_VALIDATE，
 * 所以经过 UI_IPC_CAT 这一层间接展开。
 */
#define UI_IPC_CAT_(a, b) a##b
#define UI_IPC_CAT(a, b) UI_IPC_CAT_(a, b)

#define UI_REQ(name, msgType, flags, PayloadType)                                    \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id,                           \
                                     UI_IPC_CAT(UI_IPC_ARG_, flags)(PayloadType))    \
    {                                                                                \
        const void * ui_ipc_payload = UI_IPC_CAT(UI_IPC_PAYLOAD_, flags);            \
        UI_IPC_CAT(UI_IPC_CHECK_, flags)(name, ui_ipc_payload);                      \
        return ui_ipc_send(msg_queue_id, msgType, ui_ipc_payload,                    \
                           sizeof(PayloadType), ROE_NULL, 0);                        \
    }

#define UI_IPC_PAYLOAD_0 request
#define UI_IPC_PAYLOAD_1 request
#define UI_IPC_PAYLOAD_2 (&request)

/* 目前 flags 只出现 0 / VALIDATE(1) / VALUE_ARG(2)，
 * 若将来两项同时出现，这里补 3 即可，不必改函数体。 */
#define UI_IPC_ARG_3(T) T request
#define UI_IPC_PAYLOAD_3 (&request)
#define UI_IPC_CHECK_2(name, payload) ((void)0)
#define UI_IPC_CHECK_3(name, payload) UI_IPC_CHECK_1(name, payload)

#define UI_REQ_EMPTY(name, msgType)                                        \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id)                 \
    {                                                                      \
        return ui_ipc_send(msg_queue_id, msgType, ROE_NULL, 0, ROE_NULL, 0); \
    }

#define UI_REQ_VAR(name, msgType)

#include "request_list.h"

#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR

#ifndef ZKSL_75_6LC_UI_IPC_REQUEST_INTERNAL_H
#define ZKSL_75_6LC_UI_IPC_REQUEST_INTERNAL_H

#include "request_types.h"

/*
 * 组帧入口。payload 是定长载荷（无载荷传 NULL + 0），strings 是变长字符串段，
 * 线上格式为「1 字节长度 + 内容（含结尾 '\0'）」。长度只在这里算一次。
 */
ROE_S32 ui_ipc_send(ROE_S32 msg_queue_id,
                    ROE_SL msgType,
                    const void * payload,
                    ROE_SIZE payload_size,
                    const ROE_S8 * const * strings,
                    ROE_U8 string_count);

/*
 * 生成一个纯定长请求函数。函数签名保持手写时一致，调用点无需改动，
 * 载荷类型仍由原型检查，传错类型照样编译报错。
 */
#define UI_IPC_DEFINE_REQUEST(name, message_type, payload_type)                       \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id, payload_type * request)    \
    {                                                                                 \
        return ui_ipc_send(msg_queue_id, message_type, request, sizeof(payload_type), ROE_NULL, 0); \
    }

/* 无载荷请求：只有 18 字节头。 */
#define UI_IPC_DEFINE_EMPTY_REQUEST(name, message_type)              \
    ROE_S32 UiIpcSend##name##Request(ROE_S32 msg_queue_id)           \
    {                                                                \
        return ui_ipc_send(msg_queue_id, message_type, ROE_NULL, 0, ROE_NULL, 0); \
    }

#endif // ZKSL_75_6LC_UI_IPC_REQUEST_INTERNAL_H

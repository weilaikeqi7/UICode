#ifndef ZKSL_75_6LC_UI_IPC_REQUEST_INTERNAL_H
#define ZKSL_75_6LC_UI_IPC_REQUEST_INTERNAL_H

#include "request_types.h"

/*
 * request_list.h 的 flags 取值。定义在这里而不是清单里，
 * 因为清单会被重复包含，任何实体定义都会重复。
 * 这两个标志都不是载荷形态，只影响具名函数的生成方式。
 */
/* 值必须是纯十进制数字：生成器要把它们拼进宏名（UI_IPC_ARG_1 等），
 * 写成 0x01u 会拼出非法标识符。 */
#define UI_IPC_REQF_VALIDATE  1 /* 组帧前调 ui_ipc_validate_<name>() */
#define UI_IPC_REQF_VALUE_ARG 2 /* 具名函数参数按值传递 */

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

#endif // ZKSL_75_6LC_UI_IPC_REQUEST_INTERNAL_H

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

#endif // ZKSL_75_6LC_UI_IPC_REQUEST_INTERNAL_H

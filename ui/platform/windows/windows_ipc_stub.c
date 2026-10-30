//
// Windows 模拟器没有 SysV 消息队列，用空实现顶替 request_sender.c。
// 签名必须与 ui_ipc_send 完全一致，否则所有 UiIpcSend*Request 都会链接失败。
//

#include "ui/ipc/requests/request_internal.h"

ROE_S32 ui_ipc_send(ROE_S32 msg_queue_id,
                    ROE_SL msgType,
                    const void * payload,
                    ROE_SIZE payload_size,
                    const ROE_S8 * const * strings,
                    ROE_U8 string_count)
{
    (void)msg_queue_id;
    (void)msgType;
    (void)payload;
    (void)payload_size;
    (void)strings;
    (void)string_count;
    return ROE_SUCCESS;
}

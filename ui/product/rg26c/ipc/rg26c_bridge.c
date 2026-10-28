/*
 * 上行发送桥：老工程 message/ipcMsgQue4UiTransmission.c 里 SendMsg4UiConcreteType()
 * 的替代实现。
 *
 * 老实现自己拼报文头 + 时间戳 + msgsnd；现在统一交给共享层
 * ui/ipc/requests/request_sender.c:UiIpcSendRequest()，本文件只做转调：
 *   - 报文类型范围、版本、concreteType、时间戳、msgsnd 的错误日志都由共享层负责；
 *   - 队列 id 以共享 runtime 维护的 global_parameters.send_msg_queue_id 为准
 *     （老代码传进来的是 sendMsgQueId 全局量，IPC 未就绪时是 -1）；
 *   - 老工程从未使用扩展字符串列表（pStrData 恒为 NULL），这里同样传 NULL。
 *
 * 注意：本文件刻意不 include 产品侧 protocol/ 头文件，避免与共享层
 * ui/ipc/protocol/protocol.h 的同名 MSG_4_* 枚举在同一个编译单元里冲突。
 */

#include "ui/core/types.h"
#include "ui/ipc/requests/request_internal.h"

#include <stddef.h>

ROE_S32 SendMsg4UiConcreteType(ROE_S32 msgQueId,
                               ROE_S32 msgType,
                               ROE_S32 msgTypeInit,
                               void * arg,
                               ROE_S32 argSize,
                               void * pStrData)
{
    (void)msgTypeInit;
    (void)pStrData;

    ROE_S32 queue_id = global_parameters.send_msg_queue_id;
    if(queue_id < 0) {
        queue_id = msgQueId;
    }
    /* IPC 尚未就绪（例如模拟器、或主控队列还没建好）：直接丢弃，不要写到非法队列。 */
    if(queue_id < 0) {
        return ROE_FAILURE;
    }

    return UiIpcSendRequest(queue_id, msgType, arg, argSize, NULL);
}

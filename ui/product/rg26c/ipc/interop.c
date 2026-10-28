/*
 * 下行桥：把共享层收到的报文交给产品自己的语义分发。
 *
 * 共享层（ui/ipc/transport/receiver.c + event_queue + message_validator）负责
 * msgrcv、长度/魔数校验、跨线程排队；本文件把校验过的报文转成产品侧
 * RoeIpcMsgQueRawData_st 视图，交给 ipc/recv.c:ParseNotifyAndResMsg()。
 *
 * 迁入说明：这一步是「产品接管报文语义」，属于过渡态——
 * 共享层 ui/ipc/notifications 与 ui/ipc/responses 里已经有同一份协议的强类型
 * handler（ZK1756/BS7535 用），后续可把 recv.c 里的条目逐条收敛过去，
 * 收敛完成后本文件与 recv.c 即可删除。
 */

#include "rg26c_ipc.h"

#include "ui/ipc/raw_dispatch.h"

#include <string.h>

int sendMsgQueId = -1;
int recvMsgQueId = -1;

static ROE_S32 rg26c_handle_raw_message(ROE_SL msg_type, const UiIpcRawData * raw_data)
{
    RoeIpcMsgQueRawData_st view;

    if(raw_data == NULL) {
        return ROE_FAILURE;
    }

    view.dataLength = raw_data->dataLength;
    memcpy(view.data, raw_data->data, sizeof(view.data));

    /* 返回 SUCCESS 表示「本产品已处理」，共享层不再走自己的 handler 表。 */
    (void)ParseNotifyAndResMsg(msg_type, &view);
    return ROE_SUCCESS;
}

void rg26c_ipc_bind(void)
{
    ui_ipc_raw_handler_register(rg26c_handle_raw_message);
}

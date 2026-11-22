#include "ui/ipc/transport/transport.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/transport/event_queue.h"

#include <errno.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>

static ROE_S32 sysv_tx_send(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes, void * ctx)
{
    const ui_runtime_ctx_t * runtime = (const ui_runtime_ctx_t *)ctx;
    if(runtime == NULL || runtime->send_msg_queue_id < 0 || msg == NULL) {
        UI_LOG_ERROR("[IPC][SEND] invalid SysV runtime or send queue");
        return ROE_FAILURE;
    }

    if(msgsnd(runtime->send_msg_queue_id, msg, (size_t)message_bytes, IPC_NOWAIT) != 0) {
        UI_LOG_ERROR("[IPC][SEND] msgsnd failed type:%ld bytes:%u errno:%d",
                     msg->msgType, (unsigned)message_bytes, errno);
        return ROE_FAILURE;
    }
    return ROE_SUCCESS;
}

ROE_S32 ui_ipc_sysv_open(ui_runtime_ctx_t * runtime, int send_key, int recv_key)
{
    if(runtime == NULL) return ROE_FAILURE;

    atomic_store(&runtime->ipc_ready, 0);
    runtime->send_msg_queue_id = msgget((key_t)send_key, 0666);
    if(runtime->send_msg_queue_id < 0) {
        UI_LOG_ERROR("[IPC][INIT] open send queue failed key:%d errno:%d", send_key, errno);
        return ROE_FAILURE;
    }

    runtime->recv_msg_queue_id = msgget((key_t)recv_key, 0666);
    if(runtime->recv_msg_queue_id < 0) {
        UI_LOG_ERROR("[IPC][INIT] open recv queue failed key:%d errno:%d", recv_key, errno);
        runtime->send_msg_queue_id = -1;
        return ROE_FAILURE;
    }

    ui_ipc_transport_set_tx(sysv_tx_send, runtime);

    const UiRequestRegister reg_req = {.reg = 1U};
    if(ui_ipc_send_register(&reg_req) != ROE_SUCCESS) {
        UI_LOG_ERROR("[IPC][INIT] register(1) request failed");
    }

    atomic_store(&runtime->ipc_ready, 1);
    UI_LOG_USER("[IPC][INIT] SysV ready sendQueue:%d recvQueue:%d",
                runtime->send_msg_queue_id, runtime->recv_msg_queue_id);
    return ROE_SUCCESS;
}

void ui_ipc_sysv_unregister(ui_runtime_ctx_t * runtime)
{
    if(runtime == NULL || runtime->send_msg_queue_id < 0) return;
    const UiRequestRegister unreg_req = {.reg = 0U};
    if(ui_ipc_send_register(&unreg_req) != ROE_SUCCESS) {
        UI_LOG_ERROR("[IPC][EXIT] unregister(0) request failed");
    }
    atomic_store(&runtime->ipc_ready, 0);
}

void * ui_ipc_sysv_receiver_thread(void * arg)
{
    ui_runtime_ctx_t * runtime = (ui_runtime_ctx_t *)arg;
    if(runtime == NULL) return NULL;

    UiIpcMessageBuffer message;
    while(!atomic_load(&runtime->quit)) {
        ssize_t received = msgrcv(runtime->recv_msg_queue_id,
                                  &message,
                                  sizeof(message.msgData),
                                  -MSG_4_REQ_RES_BUTT,
                                  MSG_NOERROR | IPC_NOWAIT);
        if(received < 0) {
            if(errno == ENOMSG) {
                usleep(10000);
                continue;
            }
            if(errno == EINTR) continue;

            UI_LOG_ERROR("[IPC][RECV] msgrcv failed queue:%d errno:%d",
                         runtime->recv_msg_queue_id, errno);
            atomic_store(&runtime->quit, 1);
            ui_ipc_event_queue_stop();
            break;
        }

        if((ROE_SIZE)received < sizeof(ROE_S32) || (ROE_SIZE)received > sizeof(UiIpcRawData)) {
            UI_LOG_WARN("[IPC][DROP] raw frame out of bounds type:%ld bytes:%zd",
                        message.msgType, received);
            continue;
        }

        ui_ipc_event_t event;
        event.msg_type = message.msgType;
        event.received_bytes = (ROE_SIZE)received;
        memcpy(&event.raw_data, message.msgData, (ROE_SIZE)received);

        if(ui_ipc_event_queue_push(&event) != ROE_SUCCESS) {
            break;
        }
    }
    return NULL;
}

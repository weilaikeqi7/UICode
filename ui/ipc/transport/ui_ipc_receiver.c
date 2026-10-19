#include "ui_ipc_receiver.h"

#include "lvgl/lvgl.h"
#include "ui_ipc_event_queue.h"
#include "ui_ipc_message_validator.h"
#include "ui_ipc_request_sender.h"
#include "ui_ipc_message.h"

#include <errno.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>

static ROE_S32 receiver_reset(GlobalParameters * parameters)
{
    if(!parameters) return ROE_FAILURE;

    atomic_store(&parameters->ipc_ready, 0);
    parameters->send_msg_queue_id = -1;
    parameters->recv_msg_queue_id = -1;
    return ROE_SUCCESS;
}

static void receiver_shutdown(GlobalParameters * parameters)
{
    if(!parameters) return;
    atomic_store(&parameters->ipc_ready, 0);
    ui_ipc_event_queue_stop();
}

void * ui_ipc_receiver_thread(void * arg)
{
    GlobalParameters * parameters = arg;
    UiIpcMessageBuffer message;
    int register_sent = 0;

    if(receiver_reset(parameters) != ROE_SUCCESS) return NULL;

    parameters->send_msg_queue_id = msgget((key_t)app_args.send_key, 0666);
    if(parameters->send_msg_queue_id < 0) {
        LV_LOG_ERROR("[IPC][INIT] open send queue failed key:%d errno:%d", app_args.send_key, errno);
        atomic_store(&parameters->g_quit, 1);
        goto cleanup;
    }

    UiRequestRegister register_request = {.reg = 1};
    if(UiIpcSendRegisterRequest(parameters->send_msg_queue_id, &register_request) != ROE_SUCCESS) {
        LV_LOG_ERROR("[IPC][INIT] register request failed");
    } else {
        register_sent = 1;
    }

    parameters->recv_msg_queue_id = msgget((key_t)app_args.recv_key, 0666);
    if(parameters->recv_msg_queue_id < 0) {
        LV_LOG_ERROR("[IPC][INIT] open receive queue failed key:%d errno:%d", app_args.recv_key, errno);
        atomic_store(&parameters->g_quit, 1);
        goto cleanup;
    }

    if(UiIpcSendGetUserCommonConfigRequest(parameters->send_msg_queue_id) != ROE_SUCCESS ||
       UiIpcSendGetUserMediaConfigRequest(parameters->send_msg_queue_id) != ROE_SUCCESS) {
        LV_LOG_ERROR("[IPC][INIT] initial user config request failed");
    }
    atomic_store(&parameters->ipc_ready, 1);
    LV_LOG_USER("[IPC][INIT] receiver ready sendQueue:%d receiveQueue:%d",
                parameters->send_msg_queue_id, parameters->recv_msg_queue_id);

    while(!atomic_load(&parameters->g_quit)) {
        ssize_t received_bytes = msgrcv(parameters->recv_msg_queue_id,
                                       &message,
                                       sizeof(message.msgData),
                                       -MSG_4_REQ_RES_BUTT,
                                       MSG_NOERROR | IPC_NOWAIT);
        if(received_bytes < 0) {
            if(errno == ENOMSG) {
                usleep(10000);
                continue;
            }
            if(errno == EINTR) continue;

            LV_LOG_ERROR("[IPC][RECV] msgrcv failed queue:%d errno:%d",
                         parameters->recv_msg_queue_id, errno);
            atomic_store(&parameters->g_quit, 1);
            break;
        }

        if(ui_ipc_validate_message(message.msgType,
                                (const UiIpcRawData *)message.msgData,
                                (ROE_SIZE)received_bytes) != ROE_SUCCESS) {
            LV_LOG_WARN("[IPC][DROP] invalid message type:%ld receivedBytes:%zd",
                        message.msgType, received_bytes);
            continue;
        }

        UiIpcEvent event = {
            .msgType = message.msgType,
            .received_bytes = (ROE_SIZE)received_bytes,
        };
        memcpy(&event.raw_data, message.msgData, (ROE_SIZE)received_bytes);
        if(ui_ipc_event_queue_push(&event) != ROE_SUCCESS) {
            LV_LOG_ERROR("[IPC][QUEUE] event queue stopped or full");
            atomic_store(&parameters->g_quit, 1);
            break;
        }
    }

cleanup:
    if(register_sent && parameters->send_msg_queue_id >= 0) {
        UiRequestRegister unregister_request = {.reg = 0};
        if(UiIpcSendRegisterRequest(parameters->send_msg_queue_id, &unregister_request) != ROE_SUCCESS) {
            LV_LOG_ERROR("[IPC][EXIT] unregister request failed");
        }
    }
    receiver_shutdown(parameters);
    return NULL;
}

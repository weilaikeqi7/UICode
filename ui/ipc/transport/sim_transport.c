#include "ui/ipc/transport/transport.h"
#include "ui/base/log.h"
#include "ui/ipc/codec/decoder.h"
#include "ui/ipc/transport/event_queue.h"

#include <string.h>

static ui_ipc_tx_fn_t s_tx_fn;
static void * s_tx_ctx;

static ui_ipc_sim_tx_observer_t s_sim_observer;
static void * s_sim_observer_ctx;

void ui_ipc_transport_set_tx(ui_ipc_tx_fn_t fn, void * ctx)
{
    s_tx_fn = fn;
    s_tx_ctx = ctx;
}

ROE_S32 ui_ipc_transport_send(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes)
{
    if(msg == NULL || s_tx_fn == NULL) {
        UI_LOG_WARN("[IPC][SEND] transport not configured type:%ld", msg ? msg->msgType : 0L);
        return ROE_FAILURE;
    }
    return s_tx_fn(msg, message_bytes, s_tx_ctx);
}

static ROE_S32 sim_tx_handler(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes, void * ctx)
{
    (void)ctx;
    if(s_sim_observer != NULL) {
        s_sim_observer(msg, message_bytes, s_sim_observer_ctx);
    }
    return ROE_SUCCESS;
}

void ui_ipc_sim_transport_init(void)
{
    ui_ipc_transport_set_tx(sim_tx_handler, NULL);
}

void ui_ipc_sim_set_tx_observer(ui_ipc_sim_tx_observer_t observer, void * ctx)
{
    s_sim_observer = observer;
    s_sim_observer_ctx = ctx;
}

ROE_S32 ui_ipc_sim_push_raw(ROE_SL msg_type, const UiIpcRawData * raw_data, ROE_SIZE received_bytes)
{
    if(raw_data == NULL || received_bytes < sizeof(ROE_S32) || received_bytes > sizeof(UiIpcRawData)) {
        return ROE_FAILURE;
    }
    ui_ipc_event_t event;
    event.msg_type = msg_type;
    event.received_bytes = received_bytes;
    memcpy(&event.raw_data, raw_data, received_bytes);
    return ui_ipc_event_queue_push(&event);
}

ROE_S32 ui_ipc_sim_push_frame(ROE_SL msg_type,
                              const void * payload,
                              ROE_SIZE payload_size,
                              const char * const * strings,
                              ROE_U8 string_count)
{
    UiIpcMessageBuffer msg;
    ROE_SIZE msg_bytes = 0U;
    if(ui_ipc_encode_frame(msg_type, payload, payload_size, strings, string_count, &msg, &msg_bytes) !=
       ROE_SUCCESS) {
        return ROE_FAILURE;
    }
    return ui_ipc_sim_push_raw(msg_type, (const UiIpcRawData *)msg.msgData, msg_bytes);
}

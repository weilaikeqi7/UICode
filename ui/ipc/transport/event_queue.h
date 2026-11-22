#ifndef UI_IPC_TRANSPORT_EVENT_QUEUE_H
#define UI_IPC_TRANSPORT_EVENT_QUEUE_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/message.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UI_IPC_EVENT_QUEUE_CAPACITY 32U

typedef struct {
    ROE_SL       msg_type;
    ROE_SIZE     received_bytes;
    UiIpcRawData raw_data;
} ui_ipc_event_t;

ROE_S32 ui_ipc_event_queue_init(void);
void ui_ipc_event_queue_stop(void);
ROE_S32 ui_ipc_event_queue_push(const ui_ipc_event_t * event);
ROE_S32 ui_ipc_event_queue_pop(ui_ipc_event_t * event);
ROE_S32 ui_ipc_event_queue_wait(ROE_U32 timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_TRANSPORT_EVENT_QUEUE_H */

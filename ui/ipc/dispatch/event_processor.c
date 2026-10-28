//
// Created by jinxing on 2026/2/10.
//

#include "lvgl/lvgl.h"
#include "message.h"
#include "event_queue.h"
#include "message_validator.h"
#include "dispatch.h"
#include "notification_types.h"
#include "response_types.h"
#include "protocol.h"
#include "raw_dispatch.h"

static ROE_S32 parse_notify_or_response(ROE_SL msgType, const UiIpcRawData * raw_data)
{
    return msgType >= MSG_4_REQ_RES_INIT ? UiIpcDispatchResponse(msgType, raw_data) : UiIpcDispatchNotification(msgType, raw_data);
}

void ui_ipc_process_pending_events(void)
{
    /* Limit the work per tick so a burst of notifications cannot starve LVGL. */
    for(ROE_U8 i = 0; i < 8; i++) {
        UiIpcEvent event;
        if(ui_ipc_event_queue_pop(&event) != ROE_SUCCESS) {
            break;
        }

        if(ui_ipc_validate_message(event.msgType, &event.raw_data, event.received_bytes) != ROE_SUCCESS) {
            LV_LOG_WARN("[IPC][DROP] invalid queued message type:%ld receivedBytes:%zu",
                        event.msgType,
                        (size_t)event.received_bytes);
            continue;
        }

        /* 产品接管优先（目前只有 RG26C 这类迁入产品会注册；未注册时直接走默认表）。 */
        if(ui_ipc_raw_handler_handle(event.msgType, &event.raw_data) == ROE_SUCCESS) {
            continue;
        }

        if(parse_notify_or_response(event.msgType, &event.raw_data) != ROE_SUCCESS) {
            LV_LOG_ERROR("[IPC][DISPATCH] handler failed type:%ld", event.msgType);
        }
    }
}

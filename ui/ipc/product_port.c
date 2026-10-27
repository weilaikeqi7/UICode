#include "product_port.h"

static ui_ipc_product_event_cb_t s_product_event_cb;

void ui_ipc_product_port_register(ui_ipc_product_event_cb_t callback)
{
    s_product_event_cb = callback;
}

ui_ipc_product_action_t ui_ipc_product_port_emit(ui_ipc_product_event_t event, const void * payload)
{
    if(s_product_event_cb == 0) return UI_IPC_PRODUCT_ACTION_NONE;
    return s_product_event_cb(event, payload);
}

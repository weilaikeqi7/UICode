#include "raw_dispatch.h"

static ui_ipc_raw_handler_t s_raw_handler;

void ui_ipc_raw_handler_register(ui_ipc_raw_handler_t handler)
{
    s_raw_handler = handler;
}

ROE_S32 ui_ipc_raw_handler_handle(ROE_SL msg_type, const UiIpcRawData * raw_data)
{
    if(s_raw_handler == 0) {
        return ROE_FAILURE;
    }
    return s_raw_handler(msg_type, raw_data);
}

#include "ui/ipc/requests/ui_ipc_request_internal.h"

ROE_S32 UiIpcSendRequest(ROE_S32 msg_queue_id,
                       ROE_S32 msgType,
                       const void * arg,
                       ROE_S32 arg_size,
                       const UiIpcStringList * p_str_data)
{
    (void)msg_queue_id;
    (void)msgType;
    (void)arg;
    (void)arg_size;
    (void)p_str_data;
    return ROE_SUCCESS;
}

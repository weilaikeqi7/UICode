#include "media_response_port.h"

static const ui_ipc_media_response_ops_t * s_media_ops;

void ui_ipc_media_response_register(const ui_ipc_media_response_ops_t * ops)
{
    s_media_ops = ops;
}

const ui_ipc_media_response_ops_t * ui_ipc_media_response_ops(void)
{
    return s_media_ops;
}

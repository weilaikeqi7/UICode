#include "reticle_response_port.h"

#include <stddef.h>

static const ui_ipc_reticle_response_fn * s_reticle_handlers;
static ROE_SIZE s_reticle_count;

void ui_ipc_reticle_response_register(const ui_ipc_reticle_response_fn * handlers, ROE_SIZE count)
{
    s_reticle_handlers = handlers;
    s_reticle_count = (handlers != NULL) ? count : 0U;
}

const ui_ipc_reticle_response_fn * ui_ipc_reticle_response_handlers(ROE_SIZE * count)
{
    if(count != NULL) {
        *count = s_reticle_count;
    }
    return s_reticle_handlers;
}

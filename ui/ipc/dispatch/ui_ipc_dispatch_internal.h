#ifndef ZKSL_75_6LC_UI_IPC_DISPATCH_INTERNAL_H
#define ZKSL_75_6LC_UI_IPC_DISPATCH_INTERNAL_H

#include "ui/foundation/roeTypes.h"

typedef ROE_S32 (*UiIpcMessageHandler)(ROE_U8 * msgData);

typedef struct {
    ROE_SL first_type;
    ROE_SL end_type;
    const UiIpcMessageHandler * handlers;
} UiIpcHandlerRange;

static inline ROE_S32 ui_ipc_dispatch_message(ROE_SL msgType,
                                           ROE_U8 * msgData,
                                           const UiIpcHandlerRange * ranges,
                                           ROE_SIZE range_count)
{
    if(!msgData || !ranges) return ROE_FAILURE;

    for(ROE_SIZE i = 0; i < range_count; i++) {
        const UiIpcHandlerRange * range = &ranges[i];
        if(msgType < range->first_type || msgType >= range->end_type) continue;
        if(!range->handlers) return ROE_FAILURE;

        ROE_SL handler_index = msgType - range->first_type;
        ROE_SL handler_count = range->end_type - range->first_type;
        if(handler_index < 0 || handler_index >= handler_count || !range->handlers[handler_index]) {
            return ROE_FAILURE;
        }
        return range->handlers[handler_index](msgData);
    }

    return ROE_FAILURE;
}

#endif // ZKSL_75_6LC_UI_IPC_DISPATCH_INTERNAL_H

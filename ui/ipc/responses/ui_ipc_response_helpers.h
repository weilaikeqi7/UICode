#ifndef ZKSL_75_6LC_UI_IPC_RESPONSE_HELPERS_H
#define ZKSL_75_6LC_UI_IPC_RESPONSE_HELPERS_H

#include "lvgl/lvgl.h"
#include "ui/foundation/roeTypes.h"

static inline ROE_S32 ui_ipc_response_result(const void * msgData,
                                          ROE_U8 result,
                                          const char * handler_name)
{
    if(msgData == NULL) {
        LV_LOG_ERROR("[IPC][RESPONSE][DROP] null payload handler:%s", handler_name);
        return ROE_FAILURE;
    }

    if(result != 0U) {
        LV_LOG_WARN("[IPC][RESPONSE][FAIL] handler:%s result:%u", handler_name, (unsigned)result);
        return ROE_FAILURE;
    }

    return ROE_SUCCESS;
}

#define UI_IPC_RETURN_RESPONSE(msgData, response_type) \
    do { \
        if((msgData) == NULL) { \
            return ui_ipc_response_result(NULL, 0U, __func__); \
        } \
        const response_type * response = (const response_type *)(msgData); \
        return ui_ipc_response_result(response, response->result, __func__); \
    } while(0)

#endif

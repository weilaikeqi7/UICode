#include "ui/ipc/client/client.h"
#include "ui/base/log.h"
#include "ui/ipc/codec/decoder.h"
#include "ui/ipc/transport/transport.h"

#define UI_IPC_VALIDATOR_0(snake) NULL
#define UI_IPC_VALIDATOR_1(snake) ui_ipc_validate_##snake
#define UI_IPC_VALIDATOR_CAT_(a, b) a##b
#define UI_IPC_VALIDATOR_CAT(a, b)  UI_IPC_VALIDATOR_CAT_(a, b)

static const ui_ipc_req_desc_t s_req_table[UI_IPC_REQ_ID_COUNT] = {
#define UI_REQ(snake, pascal, msg_type, flags, payload_t)                          \
    [UI_IPC_REQ_ID_##pascal] = {                                                   \
        (msg_type),                                                                \
        (ROE_U16)sizeof(payload_t),                                                \
        (ROE_U8)UI_IPC_REQ_FIXED,                                                  \
        (ROE_U8)(flags),                                                           \
        #pascal,                                                                   \
        UI_IPC_VALIDATOR_CAT(UI_IPC_VALIDATOR_, flags)(snake),                     \
    },
#define UI_REQ_EMPTY(snake, pascal, msg_type)                                      \
    [UI_IPC_REQ_ID_##pascal] = {                                                   \
        (msg_type), 0U, (ROE_U8)UI_IPC_REQ_EMPTY, 0U, #pascal, NULL,               \
    },
#define UI_REQ_VAR(snake, pascal, msg_type)                                        \
    [UI_IPC_REQ_ID_##pascal] = {                                                   \
        (msg_type), 0U, (ROE_U8)UI_IPC_REQ_VAR, 0U, #pascal, NULL,                 \
    },
#include "ui/ipc/client/request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR
};

ROE_S32 ui_ipc_send_raw(ROE_SL msg_type,
                        const void * payload,
                        ROE_SIZE payload_size,
                        const char * const * strings,
                        ROE_U8 string_count)
{
    if(msg_type < MSG_4_REQ_RES_INIT || msg_type >= MSG_4_REQ_RES_BUTT) {
        UI_LOG_ERROR("[IPC][SEND] invalid request type:%ld", msg_type);
        return ROE_FAILURE;
    }

    UiIpcMessageBuffer msg;
    ROE_SIZE msg_bytes = 0U;
    if(ui_ipc_encode_frame(msg_type, payload, payload_size, strings, string_count, &msg, &msg_bytes) !=
       ROE_SUCCESS) {
        UI_LOG_WARN("[IPC][SEND] encode failed type:%ld payload:%u strings:%u",
                    msg_type, (unsigned)payload_size, (unsigned)string_count);
        return ROE_FAILURE;
    }
    return ui_ipc_transport_send(&msg, msg_bytes);
}

const ui_ipc_req_desc_t * ui_ipc_request_desc(ui_ipc_req_id_t id)
{
    if((unsigned)id >= (unsigned)UI_IPC_REQ_ID_COUNT) return NULL;
    return &s_req_table[id];
}

const char * ui_ipc_request_name(ui_ipc_req_id_t id)
{
    const ui_ipc_req_desc_t * desc = ui_ipc_request_desc(id);
    return desc != NULL ? desc->name : "Unknown";
}

ROE_S32 ui_ipc_request(ui_ipc_req_id_t id, const void * payload)
{
    const ui_ipc_req_desc_t * desc = ui_ipc_request_desc(id);
    if(desc == NULL) return ROE_FAILURE;

    if(desc->kind == UI_IPC_REQ_EMPTY) {
        return ui_ipc_send_raw(desc->msg_type, NULL, 0U, NULL, 0U);
    }
    if(desc->kind == UI_IPC_REQ_FIXED) {
        if(payload == NULL) return ROE_FAILURE;
        if(desc->validator != NULL && desc->validator(payload) != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][SEND] validation rejected %s", desc->name);
            return ROE_FAILURE;
        }
        return ui_ipc_send_raw(desc->msg_type, payload, desc->payload_size, NULL, 0U);
    }
    /* 变长请求必须走具名函数 */
    return ROE_FAILURE;
}

#define UI_REQ(snake, pascal, msg_type, flags, payload_t)             \
    ROE_S32 ui_ipc_send_##snake(const payload_t * req)                \
    {                                                                 \
        return ui_ipc_request(UI_IPC_REQ_ID_##pascal, req);           \
    }
#define UI_REQ_EMPTY(snake, pascal, msg_type)                         \
    ROE_S32 ui_ipc_send_##snake(void)                                 \
    {                                                                 \
        return ui_ipc_request(UI_IPC_REQ_ID_##pascal, NULL);          \
    }
#define UI_REQ_VAR(snake, pascal, msg_type)
#include "ui/ipc/client/request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR

static ROE_S32 send_media_filename(ROE_SL msg_type, const char * filename)
{
    if(filename == NULL) return ROE_FAILURE;
    const char * strings[1] = {filename};
    return ui_ipc_send_raw(msg_type, NULL, 0U, strings, 1U);
}

ROE_S32 ui_ipc_send_delete_media_file(const char * filename)
{
    return send_media_filename(MSG_4_REQ_RES_DEL_MEDIA_FILE, filename);
}

ROE_S32 ui_ipc_send_play_media_file(const char * filename)
{
    return send_media_filename(MSG_4_REQ_RES_PLAY_MEDIA_FILE, filename);
}

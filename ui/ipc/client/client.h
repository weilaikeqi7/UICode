#ifndef UI_IPC_CLIENT_H
#define UI_IPC_CLIENT_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/protocol/wire_requests.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UI_IPC_REQF_NONE     0
#define UI_IPC_REQF_VALIDATE 1

typedef enum {
    UI_IPC_REQ_FIXED = 0,
    UI_IPC_REQ_EMPTY = 1,
    UI_IPC_REQ_VAR   = 2,
} ui_ipc_req_kind_t;

typedef enum {
#define UI_REQ(snake, pascal, msg_type, flags, payload_t) UI_IPC_REQ_ID_##pascal,
#define UI_REQ_EMPTY(snake, pascal, msg_type)             UI_IPC_REQ_ID_##pascal,
#define UI_REQ_VAR(snake, pascal, msg_type)               UI_IPC_REQ_ID_##pascal,
#include "ui/ipc/client/request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR
    UI_IPC_REQ_ID_COUNT
} ui_ipc_req_id_t;

typedef ROE_S32 (*ui_ipc_req_validator_fn_t)(const void * payload);

typedef struct {
    ROE_SL                    msg_type;
    ROE_U16                   payload_size;
    ROE_U8                    kind;
    ROE_U8                    flags;
    const char *              name;
    ui_ipc_req_validator_fn_t validator;
} ui_ipc_req_desc_t;

/* 统一生成 91 条强类型发送函数（全部 const 指针或 void） */
#define UI_REQ(snake, pascal, msg_type, flags, payload_t) \
    ROE_S32 ui_ipc_send_##snake(const payload_t * req);
#define UI_REQ_EMPTY(snake, pascal, msg_type) \
    ROE_S32 ui_ipc_send_##snake(void);
#define UI_REQ_VAR(snake, pascal, msg_type)
#include "ui/ipc/client/request_list.h"
#undef UI_REQ
#undef UI_REQ_EMPTY
#undef UI_REQ_VAR

/* 2 条变长文件名发送函数 */
ROE_S32 ui_ipc_send_delete_media_file(const char * filename);
ROE_S32 ui_ipc_send_play_media_file(const char * filename);

/* 描述表查询与表驱动统一入口（与具名函数共享同一校验与组帧管线） */
const ui_ipc_req_desc_t * ui_ipc_request_desc(ui_ipc_req_id_t id);
const char * ui_ipc_request_name(ui_ipc_req_id_t id);
ROE_S32 ui_ipc_request(ui_ipc_req_id_t id, const void * payload);

/* 底层原始发送入口 */
ROE_S32 ui_ipc_send_raw(ROE_SL msg_type,
                        const void * payload,
                        ROE_SIZE payload_size,
                        const char * const * strings,
                        ROE_U8 string_count);

/* 5 条业务参数校验函数声明 */
ROE_S32 ui_ipc_validate_camera_exposure(const void * payload);
ROE_S32 ui_ipc_validate_record_media_file(const void * payload);
ROE_S32 ui_ipc_validate_infrared_manual_remove_bad_pixel(const void * payload);
ROE_S32 ui_ipc_validate_infrared_sd_nuc(const void * payload);
ROE_S32 ui_ipc_validate_get_media_file_list(const void * payload);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_CLIENT_H */

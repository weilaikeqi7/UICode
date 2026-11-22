/*
 * 【客户端层｜出站请求 API】出站链路起点：
 *   业务调用 ui_ipc_send_xxx -> [可选业务校验] -> codec 组帧 -> transport 发送。
 * 93 条请求由 request_list.h（X-Macro 单一真源）四处展开生成：
 *   client.h 枚举与函数声明、client.c 描述表与函数体，
 * 四处永远一致；新增请求-响应需同步改动：protocol.h、protocol_static_asserts.h、
 * wire_requests.h / wire_responses.h、request_list.h、validator.c、handlers.h、dispatcher.c。
 * 线程上下文：UI 线程调用（发送最终同步走到 tx 实现）。
 * 返回值约定：ROE_SUCCESS 表示帧已交给 transport（不代表固件已处理，
 * 结果以异步响应回调为准）；ROE_FAILURE 为参数/校验/发送失败。
 */
#ifndef UI_IPC_CLIENT_H
#define UI_IPC_CLIENT_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/protocol/wire_requests.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 请求标志位：VALIDATE 表示发送前须调用 ui_ipc_validate_<snake> 业务校验。 */
#define UI_IPC_REQF_NONE     0
#define UI_IPC_REQF_VALIDATE 1

/* 请求载荷形态：FIXED 定长结构体 / EMPTY 无载荷 / VAR 变长（仅 2 条文件名请求，
 * 必须走具名函数，不能经 ui_ipc_request 通用入口）。 */
typedef enum {
    UI_IPC_REQ_FIXED = 0,
    UI_IPC_REQ_EMPTY = 1,
    UI_IPC_REQ_VAR   = 2,
} ui_ipc_req_kind_t;

/* 请求 ID 枚举：与 request_list.h 展开顺序一致，作描述表下标。 */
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

/* 业务校验函数签名：payload 为对应 wire 请求结构体指针，
 * 返回 ROE_SUCCESS 放行 / ROE_FAILURE 拒绝发送。 */
typedef ROE_S32 (*ui_ipc_req_validator_fn_t)(const void * payload);

/* 请求描述符（client.c 静态表，只读）：msg_type 线上消息号，
 * payload_size 定长载荷 sizeof（EMPTY/VAR 为 0），name 用于日志，
 * validator 无校验时为 NULL。 */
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

/* 2 条变长文件名发送函数：filename 须非 NULL 且长度 < 255B（含 '\0' 后 <= 255B），
 * 否则组帧失败并返回 ROE_FAILURE。 */
ROE_S32 ui_ipc_send_delete_media_file(const char * filename);
ROE_S32 ui_ipc_send_play_media_file(const char * filename);

/* 描述表查询与表驱动统一入口（与具名函数共享同一校验与组帧管线）：
 * id 越界时 ui_ipc_request_desc 返回 NULL、ui_ipc_request_name 返回 "Unknown"。 */
const ui_ipc_req_desc_t * ui_ipc_request_desc(ui_ipc_req_id_t id);
const char * ui_ipc_request_name(ui_ipc_req_id_t id);
ROE_S32 ui_ipc_request(ui_ipc_req_id_t id, const void * payload);

/* 底层原始发送入口：仅放行 0x03 请求号段（[MSG_4_REQ_RES_INIT, MSG_4_REQ_RES_BUTT)），
 * 且绕过 request_validators.c 的业务校验器，调用方须自行保证载荷合法。 */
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

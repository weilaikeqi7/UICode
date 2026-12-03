/*
 * 【客户端层｜实现】出站请求管线：ui_ipc_send_xxx（X-Macro 生成）
 * -> ui_ipc_request 查静态描述表 -> 可选业务校验 -> ui_ipc_send_raw
 * -> ui_ipc_encode_frame 组帧 -> ui_ipc_transport_send。
 * 全部在 UI 线程调用；描述表为编译期常量，无锁无堆分配，
 * 帧缓冲为栈上 UiIpcMessageBuffer（约 648B）。
 */
#include "ui/ipc/client/client.h"
#include "ui/base/log.h"
#include "ui/ipc/codec/decoder.h"
#include "ui/ipc/transport/transport.h"

/* 按 flags 拼接校验器：flags=0 展开为 UI_IPC_VALIDATOR_0 -> NULL；
 * flags=1 展开为 UI_IPC_VALIDATOR_1 -> ui_ipc_validate_<snake>。
 * 两级 CAT 是标准宏技巧：先让 flags 实参展开成字面 0/1 再拼接，
 * 否则会得到 UI_IPC_VALIDATOR_flags 这样的错误符号。 */
#define UI_IPC_VALIDATOR_0(snake) NULL
#define UI_IPC_VALIDATOR_1(snake) ui_ipc_validate_##snake
#define UI_IPC_VALIDATOR_CAT_(a, b) a##b
#define UI_IPC_VALIDATOR_CAT(a, b)  UI_IPC_VALIDATOR_CAT_(a, b)

/* 93 条请求描述表：指定初始化器 [ID]= 保证表项与枚举严格对应，
 * 清单重排也不会错位；sizeof(payload_t) 在编译期锁定载荷尺寸。 */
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

/* 底层原始发送：限定 0x03 请求号段（通知只能由固件发出），
 * 组帧到栈缓冲后交 transport；成功仅代表帧已发出，结果看异步响应。 */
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

/* 表驱动统一入口：EMPTY 忽略 payload；FIXED 先过业务校验再按表内
 * sizeof 发送（调用方无需传尺寸，杜绝尺寸错配）。 */
ROE_S32 ui_ipc_request(ui_ipc_req_id_t id, const void * payload)
{
    const ui_ipc_req_desc_t * desc = ui_ipc_request_desc(id);
    if(desc == NULL) return ROE_FAILURE;

    if(desc->kind == UI_IPC_REQ_EMPTY) {
        ROE_S32 ret = ui_ipc_send_raw(desc->msg_type, NULL, 0U, NULL, 0U);
        if(ret == ROE_SUCCESS) {
            UI_LOG_INFO("[IPC][SEND] %s(0x%lx) sent", desc->name, (unsigned long)desc->msg_type);
        }
        return ret;
    }
    if(desc->kind == UI_IPC_REQ_FIXED) {
        if(payload == NULL) return ROE_FAILURE;
        if(desc->validator != NULL && desc->validator(payload) != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][SEND] validation rejected %s", desc->name);
            return ROE_FAILURE;
        }
        ROE_S32 ret = ui_ipc_send_raw(desc->msg_type, payload, desc->payload_size, NULL, 0U);
        if(ret == ROE_SUCCESS) {
            UI_LOG_INFO("[IPC][SEND] %s(0x%lx) sent", desc->name, (unsigned long)desc->msg_type);
        }
        return ret;
    }
    /* 变长请求必须走具名函数 */
    return ROE_FAILURE;
}

/* 第二次展开清单：生成 91 条具名发送函数体（薄封装，全部收敛到
 * ui_ipc_request，校验/组帧逻辑单点维护）；VAR 在此为空展开。 */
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

/* 变长文件名请求公共路径：定长载荷为空，文件名走组帧器 strings 通道
 * （1B 长度前缀含 '\0' + 内容），与 wire_requests.h 的柔性数组布局一致。 */
static ROE_S32 send_media_filename(ROE_SL msg_type, const char * filename)
{
    if(filename == NULL) return ROE_FAILURE;
    const char * strings[1] = {filename};
    ROE_S32 ret = ui_ipc_send_raw(msg_type, NULL, 0U, strings, 1U);
    if(ret == ROE_SUCCESS) {
        UI_LOG_INFO("[IPC][SEND] 0x%lx sent file:%s", (unsigned long)msg_type, filename);
    }
    return ret;
}

ROE_S32 ui_ipc_send_delete_media_file(const char * filename)
{
    return send_media_filename(MSG_4_REQ_RES_DEL_MEDIA_FILE, filename);
}

ROE_S32 ui_ipc_send_play_media_file(const char * filename)
{
    return send_media_filename(MSG_4_REQ_RES_PLAY_MEDIA_FILE, filename);
}

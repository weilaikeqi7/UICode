/*
 * 发送侧组帧回归测试：不连真队列，只比对组帧后的字节。
 *
 * 用 #define msgsnd 拦下系统调用，把 ui_ipc_send 组好的帧抓出来，
 * 与按协议手工算出的期望字节逐一比较。覆盖：
 *   1. 纯定长载荷
 *   2. 无载荷（只有 18 字节头）
 *   3. 带变长文件名字符串段
 *   4. 超长文件名必须被拒绝（旧实现 fill_extendstring_to_msg 的边界）
 *   5. NULL 载荷 / 非法类型 / 载荷超长必须被拒绝
 *
 * 编译（WSL）：
 *   gcc -Iui -Iui/ipc/protocol -Iui/ipc/requests -Iui/core -Ilvgl/include \
 *       -DLV_USE_LOG=1 tools/frame_format_test.c ui/ipc/requests/request_sender.c \
 *       -o /tmp/frame_format_test
 */

#include <stdio.h>
#include <string.h>

#include "ui/ipc/requests/request_sender.h"
#include "ui/ipc/requests/request_internal.h"
#include "ui/ipc/protocol/message.h"

/* 拦截 msgsnd：记录帧内容，返回可编程的结果。 */
static unsigned char g_captured[sizeof(UiIpcMessageBuffer)];
static size_t g_captured_bytes = 0;
static long g_captured_type = 0;
static int g_msgsnd_calls = 0;
static int g_msgsnd_result = 0;
static int g_msgsnd_flags = -1;

int test_msgsnd(int qid, const void * msgp, size_t msgsz, int msgflg);

#define msgsnd test_msgsnd
#include "ui/ipc/requests/request_sender.c"
#undef msgsnd

int test_msgsnd(int qid, const void * msgp, size_t msgsz, int msgflg)
{
    (void)qid;
    g_msgsnd_calls++;
    g_captured_bytes = msgsz;
    g_msgsnd_flags = msgflg;
    memcpy(&g_captured_type, msgp, sizeof(g_captured_type));
    memcpy(g_captured, (const unsigned char *)msgp + sizeof(ROE_SL), msgsz);
    return g_msgsnd_result;
}

static int g_failures = 0;

static void check(const char * name, int condition)
{
    printf("%-46s %s\n", name, condition ? "PASS" : "FAIL");
    if(!condition) g_failures++;
}

static void reset_capture(void)
{
    memset(g_captured, 0xAA, sizeof(g_captured));
    g_captured_bytes = 0;
    g_captured_type = 0;
    g_msgsnd_calls = 0;
    g_msgsnd_flags = -1;
    g_msgsnd_result = 0;
}

/* 期望帧：dataLength(4) | header(18) | payload | strings */
static size_t expected_frame(unsigned char * out,
                             ROE_SL type,
                             const void * payload,
                             size_t payload_size,
                             const char * const * strings,
                             unsigned string_count)
{
    size_t used = 0;
    out[used++] = UI_IPC_MESSAGE_VERSION;
    out[used++] = (unsigned char)(type & 0xFFU);
    memset(out + used, 0, 16);  /* 时间戳不参与比较 */
    used += 16;
    if(payload_size) {
        memcpy(out + used, payload, payload_size);
        used += payload_size;
    }
    for(unsigned i = 0; i < string_count; i++) {
        const size_t len = strlen(strings[i]);
        out[used++] = (unsigned char)(len + 1U);
        memcpy(out + used, strings[i], len + 1U);
        used += len + 1U;
    }
    return used;
}

static int frame_matches(ROE_SL type,
                         const void * payload,
                         size_t payload_size,
                         const char * const * strings,
                         unsigned string_count)
{
    unsigned char expected[640];
    const size_t expected_used = expected_frame(expected, type, payload, payload_size, strings, string_count);

    if(g_captured_type != (long)type) return 0;
    if(g_captured_bytes != expected_used + 4U) return 0;

    ROE_S32 length_field = 0;
    memcpy(&length_field, g_captured, sizeof(length_field));
    if(length_field != (ROE_S32)expected_used) return 0;

    /* 头部前 2 字节 + 载荷与字符串段逐字节比较，跳过 16 字节时间戳。 */
    if(memcmp(g_captured + 4, expected, 2) != 0) return 0;
    if(memcmp(g_captured + 4 + 18, expected + 18, expected_used - 18) != 0) return 0;
    return 1;
}

int main(void)
{
    /* 1. 纯定长载荷 */
    reset_capture();
    UiRequestAdjustVideoZoom zoom = {.direction = 1};
    ROE_S32 rc = UiIpcSendVideoZoomRequest(7, &zoom);
    check("fixed payload: rc == ROE_SUCCESS", rc == ROE_SUCCESS);
    check("fixed payload: msgsnd called once", g_msgsnd_calls == 1);
    check("fixed payload: IPC_NOWAIT flag", g_msgsnd_flags == IPC_NOWAIT);
    check("fixed payload: bytes match protocol", frame_matches(MSG_4_REQ_RES_VIDEO_ZOOM, &zoom, sizeof(zoom), NULL, 0));
    check("fixed payload: total 23 bytes", g_captured_bytes == 23);

    /* 2. 无载荷 */
    reset_capture();
    rc = UiIpcSendShutdownRequest(7);
    check("empty payload: rc == ROE_SUCCESS", rc == ROE_SUCCESS);
    check("empty payload: bytes match protocol", frame_matches(MSG_4_REQ_RES_SHUTDOWN, NULL, 0, NULL, 0));
    check("empty payload: total 22 bytes", g_captured_bytes == 22);

    /* 3. 带文件名字符串段（长度前缀含 '\0'） */
    reset_capture();
    const char * name = "20261030_153000.jpg";
    rc = UiIpcSendPlayMediaFileRequest(7, (const ROE_S8 *)name);
    const char * names[] = {name};
    check("string payload: rc == ROE_SUCCESS", rc == ROE_SUCCESS);
    check("string payload: bytes match protocol", frame_matches(MSG_4_REQ_RES_PLAY_MEDIA_FILE, NULL, 0, names, 1));
    check("string payload: total 42 bytes", g_captured_bytes == 22 + 1 + strlen(name) + 1);

    /*
     * 空字符串：发 01 00（长度 1 + '\0'）。
     * 旧实现只发一个 0 长度字节，接收侧 validate_length_prefixed_strings
     * 要求每条长度 >= 1，那是对端必拒的非法帧，此处按修正后的行为断言。
     */
    reset_capture();
    const char * empty = "";
    rc = UiIpcSendDeleteMediaFileRequest(7, (const ROE_S8 *)empty);
    const char * empties[] = {empty};
    check("empty string: rc == ROE_SUCCESS", rc == ROE_SUCCESS);
    check("empty string: bytes match protocol", frame_matches(MSG_4_REQ_RES_DEL_MEDIA_FILE, NULL, 0, empties, 1));
    check("empty string: total 24 bytes", g_captured_bytes == 24);

    /* 4. 边界：文件名长度 254 可行（前缀 255），255 必须拒绝 */
    static char long_name[300];
    memset(long_name, 'a', sizeof(long_name));
    long_name[254] = '\0';
    reset_capture();
    rc = UiIpcSendPlayMediaFileRequest(7, (const ROE_S8 *)long_name);
    check("filename length 254: accepted", rc == ROE_SUCCESS);
    check("filename length 254: prefix byte is 255", g_captured[4 + 18] == 255);

    long_name[254] = 'a';
    long_name[255] = '\0';
    reset_capture();
    rc = UiIpcSendPlayMediaFileRequest(7, (const ROE_S8 *)long_name);
    check("filename length 255: rejected", rc == ROE_FAILURE);
    check("filename length 255: nothing sent", g_msgsnd_calls == 0);

    /* 5. 非法输入 */
    reset_capture();
    check("NULL fixed payload: rejected", UiIpcSendVideoZoomRequest(7, NULL) == ROE_FAILURE);
    check("NULL filename: rejected", UiIpcSendPlayMediaFileRequest(7, NULL) == ROE_FAILURE);
    check("negative queue id: rejected", UiIpcSendVideoZoomRequest(-1, &zoom) == ROE_FAILURE);
    check("notify type on request path: rejected",
          ui_ipc_send(7, MSG_4_NOTIFY_COMPASS_DATA, &zoom, sizeof(zoom), ROE_NULL, 0) == ROE_FAILURE);
    check("nothing sent after rejections", g_msgsnd_calls == 0);

    /* 6. msgsnd 失败必须向上传播 */
    reset_capture();
    g_msgsnd_result = -1;
    check("msgsnd failure: propagated", UiIpcSendVideoZoomRequest(7, &zoom) == ROE_FAILURE);

    /* 7. 表驱动入口与具名函数必须发出完全相同的字节（时间戳除外） */
    reset_capture();
    UiIpcSendVideoZoomRequest(7, &zoom);
    unsigned char named_frame[sizeof(g_captured)];
    memcpy(named_frame, g_captured, sizeof(named_frame));
    const size_t named_bytes = g_captured_bytes;
    const long named_type = g_captured_type;

    reset_capture();
    rc = ui_ipc_request(7, UI_REQ_ID_VideoZoom, &zoom);
    check("table-driven send: rc == ROE_SUCCESS", rc == ROE_SUCCESS);
    check("table-driven send: same msgType", g_captured_type == named_type);
    check("table-driven send: same length", g_captured_bytes == named_bytes);
    /* 跳过 dataLength 之后头部的 16 字节时间戳，其余逐字节相同 */
    check("table-driven send: identical bytes",
          memcmp(named_frame, g_captured, 4 + 2) == 0 &&
          memcmp(named_frame + 4 + 18, g_captured + 4 + 18, named_bytes - 4 - 18) == 0);

    reset_capture();
    UiIpcSendShutdownRequest(7);
    memcpy(named_frame, g_captured, sizeof(named_frame));
    const size_t named_empty_bytes = g_captured_bytes;
    reset_capture();
    rc = ui_ipc_request(7, UI_REQ_ID_Shutdown, NULL);
    check("table-driven empty: rc == ROE_SUCCESS", rc == ROE_SUCCESS);
    check("table-driven empty: same length", g_captured_bytes == named_empty_bytes);
    check("table-driven empty: identical bytes",
          memcmp(named_frame, g_captured, 4 + 2) == 0 &&
          memcmp(named_frame + 4 + 18, g_captured + 4 + 18, named_empty_bytes - 4 - 18) == 0);

    /* 8. 变长载荷不是一个 const void * 能描述的：表驱动入口必须拒绝 */
    reset_capture();
    check("table-driven rejects VAR (PlayMediaFile)",
          ui_ipc_request(7, UI_REQ_ID_PlayMediaFile, NULL) == ROE_FAILURE);
    check("table-driven rejects VAR (DeleteMediaFile)",
          ui_ipc_request(7, UI_REQ_ID_DeleteMediaFile, NULL) == ROE_FAILURE);
    check("table-driven rejects invalid id",
          ui_ipc_request(7, UI_REQ_ID_COUNT, NULL) == ROE_FAILURE);
    check("rejections sent nothing", g_msgsnd_calls == 0);

    /* 9. 生成的组帧壳必须仍然调用业务校验：校验被丢掉是这次重构最容易出的错 */
    reset_capture();
    UiRequestRecordMediaFile rec_on = {.recordSwitch = 1};
    UiRequestRecordMediaFile rec_bad = {.recordSwitch = 2};
    check("validated request accepts legal value",
          UiIpcSendRecordMediaFileRequest(7, &rec_on) == ROE_SUCCESS);
    check("validated request sent exactly one frame", g_msgsnd_calls == 1);
    check("validated frame length = 4 len + 18 header + 1 payload", g_captured_bytes == 4 + 18 + 1);
    check("validated frame payload byte", g_captured[4 + 18] == 1);

    reset_capture();
    check("validated request rejects illegal value",
          UiIpcSendRecordMediaFileRequest(7, &rec_bad) == ROE_FAILURE);
    check("validated request rejects NULL", UiIpcSendRecordMediaFileRequest(7, NULL) == ROE_FAILURE);
    check("rejected values sent nothing", g_msgsnd_calls == 0);

    /* 按值传参：生成的壳取局部变量地址，线上字节必须和旧手写版一致 */
    reset_capture();
    check("by-value request sends", UiIpcSendPlayAdjacentMediaFileRequest(7, 1) == ROE_SUCCESS);
    check("by-value frame length = 4 len + 18 header + 1 payload", g_captured_bytes == 4 + 18 + 1);
    check("by-value frame payload byte", g_captured[4 + 18] == 1);

    printf("\n%s (%d failure%s)\n", g_failures ? "FAILED" : "ALL PASSED",
           g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}

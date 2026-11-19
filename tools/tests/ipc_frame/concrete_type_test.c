/*
 * 校验器与发送侧的 concreteMsgType 算法一致性回归。
 *
 * 重构前校验器用「msgType - base_type」，发送侧用「msgType & 0xFF」。
 * 两者只在基址低 24 位为 0 时等价。本测试把每一个已定义的协议类型都过一遍，
 * 确认统一成 ui_ipc_concrete_type() 之后，没有任何类型的判定结果发生变化。
 *
 * 同时也验证 ui_ipc_validate_message() 对真实帧的接受/拒绝行为。
 */

#include <stdio.h>
#include <string.h>

#include "ui/ipc/requests/request_sender.h"
#include "ui/ipc/validation/message_validator.h"

static int g_failures = 0;

static void check(const char * name, int condition)
{
    printf("%-56s %s\n", name, condition ? "PASS" : "FAIL");
    if(!condition) g_failures++;
}

/* 旧校验器算法，仅用于对照。 */
static ROE_U8 legacy_concrete_type(ROE_SL msgType)
{
    const ROE_SL base = msgType >= MSG_4_REQ_RES_INIT ? MSG_4_REQ_RES_INIT : MSG_4_NOTIFY_INIT;
    return (ROE_U8)(msgType - base);
}

#define CHECK_TYPE(t)                                                          \
    do {                                                                       \
        g_type_count++;                                                        \
        if(ui_ipc_concrete_type(t) != legacy_concrete_type(t)) {               \
            printf("MISMATCH %s = 0x%08lX new:%u legacy:%u\n", #t,             \
                   (unsigned long)(t), ui_ipc_concrete_type(t),                \
                   legacy_concrete_type(t));                                   \
            g_type_mismatches++;                                               \
        }                                                                      \
    } while(0)

static int g_type_count = 0;
static int g_type_mismatches = 0;

int main(void)
{
    /* 通知类 */
    CHECK_TYPE(MSG_4_NOTIFY_COMPASS_DATA);
    CHECK_TYPE(MSG_4_NOTIFY_CAPTURE_STATUS);
    CHECK_TYPE(MSG_4_NOTIFY_RECORD_STATUS);
    CHECK_TYPE(MSG_4_NOTIFY_RANGE_FINDER_STATUS);
    CHECK_TYPE(MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO);
    CHECK_TYPE(MSG_4_NOTIFY_MAIN_MENU_OPERATE);
    CHECK_TYPE(MSG_4_NOTIFY_VIDEO_ZOOM_INFO);
    CHECK_TYPE(MSG_4_NOTIFY_GNSS_DATA);
    /* 请求/响应类 */
    CHECK_TYPE(MSG_4_REQ_RES_LOG_IN_OUT);
    CHECK_TYPE(MSG_4_REQ_RES_VIDEO_ZOOM);
    CHECK_TYPE(MSG_4_REQ_RES_SHUTDOWN);
    CHECK_TYPE(MSG_4_REQ_RES_GET_MEDIA_FILE_LIST);
    CHECK_TYPE(MSG_4_REQ_RES_PLAY_MEDIA_FILE);
    CHECK_TYPE(MSG_4_REQ_RES_DEL_MEDIA_FILE);
    CHECK_TYPE(MSG_4_REQ_RES_GET_USER_COMMON_CONFIG);
    CHECK_TYPE(MSG_4_REQ_RES_GET_VERSION_INFO);
    CHECK_TYPE(MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA);
    CHECK_TYPE(MSG_4_REQ_RES_EXIT_MENU_MODE);

    printf("protocol types compared: %d, mismatches: %d\n", g_type_count, g_type_mismatches);
    check("concrete type algorithm unchanged for all types", g_type_mismatches == 0);

    /* 用校验器实际跑一帧：合法帧必须接受，篡改 concreteMsgType 必须拒绝。 */
    unsigned char buf[sizeof(UiIpcRawData)];
    memset(buf, 0, sizeof(buf));
    UiIpcRawData * raw = (UiIpcRawData *)buf;

    UiRequestAdjustVideoZoom zoom = {.direction = 1};
    UiIpcMessageHeader * header = (UiIpcMessageHeader *)raw->data;
    header->version = UI_IPC_MESSAGE_VERSION;
    header->concreteMsgType = ui_ipc_concrete_type(MSG_4_REQ_RES_VIDEO_ZOOM);
    memcpy(raw->data + sizeof(UiIpcMessageHeader), &zoom, sizeof(zoom));
    raw->dataLength = (ROE_S32)(sizeof(UiIpcMessageHeader) + sizeof(zoom));

    const ROE_SIZE received = (ROE_SIZE)raw->dataLength + sizeof(raw->dataLength);
    check("validator accepts well-formed frame",
          ui_ipc_validate_message(MSG_4_REQ_RES_VIDEO_ZOOM, raw, received) == ROE_SUCCESS);

    header->concreteMsgType = (ROE_U8)(header->concreteMsgType + 1U);
    check("validator rejects wrong concreteMsgType",
          ui_ipc_validate_message(MSG_4_REQ_RES_VIDEO_ZOOM, raw, received) == ROE_FAILURE);

    header->concreteMsgType = ui_ipc_concrete_type(MSG_4_REQ_RES_VIDEO_ZOOM);
    header->version = (ROE_U8)(UI_IPC_MESSAGE_VERSION + 1U);
    check("validator rejects wrong version",
          ui_ipc_validate_message(MSG_4_REQ_RES_VIDEO_ZOOM, raw, received) == ROE_FAILURE);

    printf("\n%s (%d failure%s)\n", g_failures ? "FAILED" : "ALL PASSED",
           g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}

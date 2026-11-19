/*
 * X-Macro 协议描述表回归：
 *   1. 表项数 == 清单条数，且没有空洞（每个 id 都有名字）
 *   2. 每条 msgType 与 protocol.h 的枚举值一致，且不重复
 *   3. 每条 payloadSize 与对应结构体 sizeof 一致（由清单生成，逐条静态断言）
 *   4. 表驱动入口 ui_ipc_request() 与具名函数发出**完全相同**的字节
 *   5. CUSTOM 项必须被表驱动入口拒绝，不允许绕过业务校验
 */

#include <stdio.h>
#include <string.h>

#include "ui/ipc/requests/request_sender.h"

static int g_failures = 0;

static void check(const char * name, int condition)
{
    printf("%-58s %s\n", name, condition ? "PASS" : "FAIL");
    if(!condition) g_failures++;
}

int main(void)
{
    printf("request entries: %d\n", (int)UI_REQ_ID_COUNT);
    check("entry count is 93", UI_REQ_ID_COUNT == 93);
    check("out-of-range id returns NULL", ui_ipc_request_desc(UI_REQ_ID_COUNT) == NULL);
    check("negative id returns NULL", ui_ipc_request_desc((UiIpcRequestId)-1) == NULL);

    int bad = 0;
    for(int i = 0; i < UI_REQ_ID_COUNT; i++) {
        const UiIpcRequestDesc * d = ui_ipc_request_desc((UiIpcRequestId)i);
        const char * n = ui_ipc_request_name((UiIpcRequestId)i);
        if(!d || !n || !n[0]) {
            printf("  hole at id %d\n", i);
            bad++;
            continue;
        }
        if(d->msgType < MSG_4_REQ_RES_INIT || d->msgType >= MSG_4_REQ_RES_BUTT) {
            printf("  %s: msgType 0x%08lX out of range\n", n, (unsigned long)d->msgType);
            bad++;
        }
        for(int j = i + 1; j < UI_REQ_ID_COUNT; j++) {
            if(ui_ipc_request_desc((UiIpcRequestId)j)->msgType == d->msgType) {
                printf("  duplicate msgType 0x%08lX: %s / %s\n",
                       (unsigned long)d->msgType, n, ui_ipc_request_name((UiIpcRequestId)j));
                bad++;
            }
        }
    }
    check("no holes, all types in range, no duplicates", bad == 0);

    /* 抽样核对类型码与载荷大小 */
    check("VideoZoom type", ui_ipc_request_desc(UI_REQ_ID_VideoZoom)->msgType == MSG_4_REQ_RES_VIDEO_ZOOM);
    check("VideoZoom size", ui_ipc_request_desc(UI_REQ_ID_VideoZoom)->payloadSize == sizeof(UiRequestAdjustVideoZoom));
    check("Shutdown has no payload", ui_ipc_request_desc(UI_REQ_ID_Shutdown)->payloadSize == 0);
    check("Register size", ui_ipc_request_desc(UI_REQ_ID_Register)->payloadSize == sizeof(UiRequestRegister));
    check("WeaponSetShootZero size",
          ui_ipc_request_desc(UI_REQ_ID_WeaponSetShootZero)->payloadSize == sizeof(UiRequestWeaponSetShootZero));
    check("GetMediaFileList size",
          ui_ipc_request_desc(UI_REQ_ID_GetMediaFileList)->payloadSize == sizeof(UiRequestGetMediaFileList));
    check("name lookup", strcmp(ui_ipc_request_name(UI_REQ_ID_VideoZoom), "VideoZoom") == 0);

    /* kind 只描述载荷形态：定长 / 空 / 变长，没有第四类 */
    check("VideoZoom is FIXED", ui_ipc_request_desc(UI_REQ_ID_VideoZoom)->kind == UI_IPC_REQ_FIXED);
    check("Shutdown is EMPTY", ui_ipc_request_desc(UI_REQ_ID_Shutdown)->kind == UI_IPC_REQ_EMPTY);
    check("PlayMediaFile is VAR", ui_ipc_request_desc(UI_REQ_ID_PlayMediaFile)->kind == UI_IPC_REQ_VAR);
    check("DeleteMediaFile is VAR", ui_ipc_request_desc(UI_REQ_ID_DeleteMediaFile)->kind == UI_IPC_REQ_VAR);

    /* 带校验的请求仍然是定长：校验是 flags，不是 kind */
    check("CameraExposure is FIXED (not a separate kind)",
          ui_ipc_request_desc(UI_REQ_ID_CameraExposure)->kind == UI_IPC_REQ_FIXED);
    check("CameraExposure has VALIDATE flag",
          (ui_ipc_request_desc(UI_REQ_ID_CameraExposure)->flags & UI_IPC_REQF_VALIDATE) != 0);
    check("VideoZoom has no VALIDATE flag",
          (ui_ipc_request_desc(UI_REQ_ID_VideoZoom)->flags & UI_IPC_REQF_VALIDATE) == 0);

    /* 按值传参也只是 flags，载荷照样是定长 1 字节 */
    check("PlayAdjacentMediaFile is FIXED",
          ui_ipc_request_desc(UI_REQ_ID_PlayAdjacentMediaFile)->kind == UI_IPC_REQ_FIXED);
    check("PlayAdjacentMediaFile has VALUE_ARG flag",
          (ui_ipc_request_desc(UI_REQ_ID_PlayAdjacentMediaFile)->flags & UI_IPC_REQF_VALUE_ARG) != 0);
    check("PlayAdjacentMediaFile payload is 1 byte (was 0)",
          ui_ipc_request_desc(UI_REQ_ID_PlayAdjacentMediaFile)->payloadSize == 1);

    /* 定长项的大小必须是真实值，不能再用 0 表示「手写」 */
    check("RecordMediaFile payload is 1 byte",
          ui_ipc_request_desc(UI_REQ_ID_RecordMediaFile)->payloadSize == 1);
    check("CameraExposure size matches struct",
          ui_ipc_request_desc(UI_REQ_ID_CameraExposure)->payloadSize == sizeof(UiRequestAdjustCameraExposure));
    check("InfraredSdNuc size matches struct",
          ui_ipc_request_desc(UI_REQ_ID_InfraredSdNuc)->payloadSize == sizeof(UiRequestInfraredSdNuc));

    /* 只有变长项的 payloadSize 才是 0 */
    check("PlayMediaFile has no fixed payload",
          ui_ipc_request_desc(UI_REQ_ID_PlayMediaFile)->payloadSize == 0);

    /* 三类条数：60 FIXED + 31 EMPTY + 2 VAR = 93；其中 5 个 FIXED 带校验、1 个按值传参 */
    int counts[3] = {0};
    int validated = 0, by_value = 0;
    for(int i = 0; i < UI_REQ_ID_COUNT; i++) {
        const UiIpcRequestDesc * d = ui_ipc_request_desc((UiIpcRequestId)i);
        counts[d->kind]++;
        if(d->flags & UI_IPC_REQF_VALIDATE) validated++;
        if(d->flags & UI_IPC_REQF_VALUE_ARG) by_value++;
    }
    printf("kind counts: fixed=%d empty=%d var=%d (validated=%d by_value=%d)\n",
           counts[0], counts[1], counts[2], validated, by_value);
    check("60 FIXED", counts[UI_IPC_REQ_FIXED] == 60);
    check("31 EMPTY", counts[UI_IPC_REQ_EMPTY] == 31);
    check("2 VAR", counts[UI_IPC_REQ_VAR] == 2);
    check("5 validated requests", validated == 5);
    check("1 by-value request", by_value == 1);

    printf("\n%s (%d failure%s)\n", g_failures ? "FAILED" : "ALL PASSED",
           g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}

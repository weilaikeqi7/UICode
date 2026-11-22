#include "ui/products/zk1756/sim/zk_sim.h"
#include "ui/base/log.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_requests.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/ipc/transport/transport.h"
#include "ui/kit/focus_mgr.h"
#include "ui/products/zk1756/features/menu_nav.h"
#include "ui/products/zk1756/features/playback_ctrl.h"
#include "ui/products/zk1756/features/zk_features.h"

#include <stdio.h>
#include <string.h>

#define ZK_MOCK_COUNT 12U

static const char * const k_mock_durations[ZK_MOCK_COUNT] = {
    "00:01:08", "00:00:42", "00:12:30", "00:00:15", "00:03:57",
    "00:21:04", "00:00:33", "00:07:19", "00:02:46", "00:05:11",
    "00:09:38", "00:00:27",
};

static const char * const k_mock_dates[ZK_MOCK_COUNT] = {
    "2026-10-28 18:05:28", "2026-10-28 17:52:11", "2026-10-27 21:30:44",
    "2026-10-27 09:14:02", "2026-10-26 23:41:37", "2026-10-26 15:08:19",
    "2026-10-25 11:22:56", "2026-10-24 19:47:23", "2026-10-24 08:03:41",
    "2026-10-23 16:31:05", "2026-10-23 07:55:49", "2026-10-22 20:12:30",
};

#define ZK_SIM_PUSH_WIRE(msg_type, wire_obj) \
    ui_ipc_sim_push_frame((msg_type), \
                          (const uint8_t *)&(wire_obj) + sizeof(UiIpcMessageHeader), \
                          sizeof(wire_obj) - sizeof(UiIpcMessageHeader), \
                          NULL, 0U)

/* 模拟器本地环回响应器：在无主控进程时为菜单请求自动合成合法响应 */
static void sim_tx_loopback_cb(const UiIpcMessageBuffer * msg,
                               ROE_SIZE message_bytes,
                               void * user_data)
{
    (void)message_bytes;
    (void)user_data;
    if(msg == NULL) return;

    const UiIpcRawData * raw = (const UiIpcRawData *)msg->msgData;
    const void * payload = (raw->dataLength >= (ROE_S32)sizeof(UiIpcMessageHeader))
                               ? (const void *)(raw->data + sizeof(UiIpcMessageHeader))
                               : NULL;

    switch(msg->msgType) {
    case MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG: {
        const UiRequestWeaponMarkConfigOperate * req =
            (const UiRequestWeaponMarkConfigOperate *)payload;
        UiResponseWeaponMarkConfigOperate rsp;
        memset(&rsp, 0, sizeof(rsp));
        rsp.result = 0U;
        rsp.videoChannel = req ? req->videoChannel : 0U;
        rsp.defaultWeaponIndex = 1U;
        rsp.weaponIndex = (req && req->weaponIndex > 0U) ? req->weaponIndex : 1U;
        rsp.reticleTypeIndex = 1U;
        rsp.reticleColorIndex = 1U;
        rsp.defaultDistanceIndex = 1U;
        rsp.shootDistanceCount = 3U;
        rsp.shootDistances[0] = 100U;
        rsp.shootDistances[1] = 200U;
        rsp.shootDistances[2] = 300U;
        (void)ZK_SIM_PUSH_WIRE(msg->msgType, rsp);
        break;
    }
    case MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE: {
        const UiRequestWeaponOperateShootDistance * req =
            (const UiRequestWeaponOperateShootDistance *)payload;
        UiResponseWeaponOperateShootDistance rsp;
        memset(&rsp, 0, sizeof(rsp));
        rsp.result = 0U;
        rsp.videoChannel = req ? req->videoChannel : 0U;
        rsp.weaponIndex = (req && req->weaponIndex > 0U) ? req->weaponIndex : 1U;
        rsp.distanceIndex = (req && req->distanceIndex > 0U) ? req->distanceIndex : 1U;
        rsp.distanceValue = (req && req->distanceValue > 0U) ? req->distanceValue : 100U;
        rsp.defaultDistanceIndex = 1U;
        rsp.shootDistanceCount = 3U;
        rsp.shootDistances[0] = 100U;
        rsp.shootDistances[1] = 200U;
        rsp.shootDistances[2] = 300U;
        (void)ZK_SIM_PUSH_WIRE(msg->msgType, rsp);
        break;
    }
    case MSG_4_REQ_RES_GET_VERSION_INFO: {
        ROE_U8 result = 0U;
        const char * strs[1] = { "ZK1756_V01.01" };
        (void)ui_ipc_sim_push_frame(msg->msgType, &result, sizeof(result), strs, 1U);
        break;
    }
    case MSG_4_REQ_RES_GET_WIFI_INFO: {
        ROE_U8 result = 0U;
        const char * strs[3] = { "ZK1756_AP", "12345678", "rtsp://192.168.1.1/live" };
        (void)ui_ipc_sim_push_frame(msg->msgType, &result, sizeof(result), strs, 3U);
        break;
    }
    default:
        break;
    }
}

static void inject_ipc_selftest_frames(bool open_menu)
{
    UI_LOG_USER("[SIM][SELFTEST] injecting zk1756 synthetic IPC frames (open_menu=%d)",
                (int)open_menu);

    /* 1. 外设实时信息（SD + 电量） */
    {
        UiNotificationPeripheralRealTimeInfo rt = {
            .sdPercent = 33U,
            .externalPower = 0U,
            .batteryPercent = 85U,
            .sdAvailableGB = 42.8f,
        };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO, rt);
    }
    /* 2. 设备状态（WiFi / BT） */
    {
        UiNotificationDeviceStatus ds = { .wifi = 1U, .bluetooth = 0U, .sle = 0U };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_DEVICE_STATUS, ds);
    }
    /* 3. 罗盘姿态 + 初始磁偏角 */
    {
        UiNotificationCompassData cd = { .pitch = 3.5f, .roll = -2.0f, .yaw = 45.0f };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_COMPASS_DATA, cd);
        UiNotificationInitialMagneticDeclination md = { .magneticDeclination = -5.25f };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_MAGNETIC_DECLINATION, md);
    }
    /* 4. 测距状态与读数 */
    {
        UiNotificationRangeFinderStatus rfs = { .state = 1U };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_RANGE_FINDER_STATUS, rfs);
        UiNotificationRangeData rd;
        memset(&rd, 0, sizeof(rd));
        rd.targetCount = 1U;
        rd.firstDistance = 328.5f;
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_RANGE_DATA, rd);
    }
    /* 5. 视频变倍、冻结、伪彩 */
    {
        UiNotificationVideoZoomInfo vz = { .precision = 1U, .zoomValue = 2.0f };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_VIDEO_ZOOM_INFO, vz);
        UiNotificationVideoOutputFreezing vf = { .state = 0U };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_VIDEO_OUTPUT_FREEZING, vf);
        UiNotificationInfraredPseudoColorMode pc = { .mode = 0U };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE, pc);
    }
    /* 6. 分划板总览信息 + 坏点阈值/计数 + 热像素修正 */
    {
        UiNotificationReticleOverallInfo ro = {
            .weaponTypeCount = 10U,
            .reticleTypeCount = 10U,
            .colorCount = 10U,
            .displaySwitch = 1U,
            .rotateSwitch = 0U,
            .ballisticSwitch = 1U,
            .currentWeaponIndex = 1U,
            .defaultDistanceIndex = 1U,
            .defaultDistance = 100U,
        };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_RETICLE_OVERALL_INFO, ro);

        UiNotificationInfraredBadPixelThreshold bpt = {
            .minValue = 10U, .maxValue = 500U, .defaultValue = 128U
        };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD, bpt);
        UiNotificationInfraredBadPixelCount bpc = { .badPixelCount = 4U };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM, bpc);
        UiNotificationInfraredHotPixelRepairCorrection hpc = { .value = 12U };
        (void)ZK_SIM_PUSH_WIRE(
            MSG_4_NOTIFY_INFRARED_HOT_PIXEL_REPAIRED_CORRECTED_VALUE, hpc);
    }
    /* 7. 用户通用与媒体配置响应 */
    {
        UiResponseGetUserCommonConfig ucc = {
            .result = 0U,
            .showDateTime = 1U,
            .standbyTimeout = 300U,
            .shutdownTimeout = 600U,
            .distanceUnit = 0U,
            .batteryLevel = 0U,
        };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_REQ_RES_GET_USER_COMMON_CONFIG, ucc);

        UiResponseGetUserMediaConfig umc = {
            .result = 0U,
            .burstCount = 3U,
            .maxRecordDuration = 600U,
            .recoilPreRecordSwitch = 1U,
            .recoilPreRecordDuration = 10U,
            .micSwitch = 1U,
        };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG, umc);
    }
    /* 8. 按需通过 IPC 打开主菜单 */
    if(open_menu) {
        UiNotificationMainMenuOperate mmo = { .action = 1U, .option = 0U };
        (void)ZK_SIM_PUSH_WIRE(MSG_4_NOTIFY_MAIN_MENU_OPERATE, mmo);
    }
}

static void on_sim_start(const ui_app_args_t * args)
{
    ui_ipc_sim_set_tx_observer(sim_tx_loopback_cb, NULL);
    if(args != NULL && args->sim_ipc_selftest) {
        inject_ipc_selftest_frames(args->sim_ipc_menu);
    }
}

static void on_sim_mock(const ui_app_args_t * args, const char * mock_dir)
{
    (void)args;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;

    zk_pb_view_item_t items[ZK_MOCK_COUNT];
    memset(items, 0, sizeof(items));

    const char * dir = (mock_dir != NULL && mock_dir[0] != '\0')
                           ? mock_dir
                           : "ui/products/zk1756/mock_thumbs";

    for(uint32_t i = 0; i < ZK_MOCK_COUNT; i++) {
        snprintf(items[i].file, sizeof(items[i].file), "mock_%02u.mp4", (unsigned)(i + 1U));
        memcpy(ctx->state.playback_files[i], items[i].file, sizeof(ctx->state.playback_files[i]));
        snprintf(items[i].thumb_path, sizeof(items[i].thumb_path),
                 "A:%s/mock_%02u.jpg", dir, (unsigned)(i + 1U));
        snprintf(items[i].size, sizeof(items[i].size),
                 "%u.%02uMB", (unsigned)(1U + i), (unsigned)((i * 17U) % 100U));
        snprintf(items[i].duration, sizeof(items[i].duration), "%s", k_mock_durations[i]);
        snprintf(items[i].time, sizeof(items[i].time), "%s", k_mock_dates[i]);
        items[i].media_type = (i == 1U || i == 4U) ? 0U : 1U;
    }

    zk_playback_view_t * pv = &ctx->views.playback;
    ui_media_browser_state_t * pb = &ctx->state.playback;
    uint16_t rows_per_page = (uint16_t)pb->paging.page_rows;
    uint16_t count = (ZK_MOCK_COUNT < rows_per_page) ? ZK_MOCK_COUNT : rows_per_page;

    pb->paging.page = 1U;
    pb->paging.page_count = 1U;
    pb->paging.total_files = ZK_MOCK_COUNT;
    pb->paging.item_count = count;

    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(ctx->state.reticle_overlay_state[i] == 1U &&
           ctx->views.status_bar.reticle_overlay_boxes[i] != NULL) {
            lv_obj_set_hidden(ctx->views.status_bar.reticle_overlay_boxes[i], true);
        }
    }
    ctx->state.in_playback_page = true;
    ctx->state.playback_page_active = true;

    zk_playback_view_set_items(pv, items, count);
    zk_playback_view_update_storage(pv, ZK_MOCK_COUNT);
    zk_playback_view_update_pager(pv, pb);

    lv_screen_load(pv->screen);
    zk_playback_view_rebuild_focus(pv, pv->btn_all.root);
}

static void on_sim_keys_done(const ui_app_args_t * args)
{
    (void)args;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;

    lv_obj_t * focused = ui_focus_get_focused();
    int top_idx = -1;
    for(int i = 0; i < (int)ZK_TOP_COUNT; i++) {
        if(ctx->views.menu.top_roots[i] == focused) {
            top_idx = i;
            break;
        }
    }
    UI_LOG_USER("[SIM][INVARIANT] top_open:%d focused:%d top_idx:%d title:'%s' pb_active:%d",
                (int)zk_menu_view_is_top_open(&ctx->views.menu),
                focused != NULL ? 1 : 0,
                top_idx,
                ctx->views.menu.l1_title_src,
                (int)ctx->state.playback_page_active);
}

static const ui_sim_hooks_t k_zk_sim_hooks = {
    .on_sim_start         = on_sim_start,
    .on_sim_mock          = on_sim_mock,
    .on_sim_keys_done     = on_sim_keys_done,
    .sim_keys_bottom_left = false,
};

const ui_sim_hooks_t * zk_sim_get_hooks(void)
{
    return &k_zk_sim_hooks;
}

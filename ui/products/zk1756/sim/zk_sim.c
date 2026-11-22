/*
 * zk1756 模拟器桩实现（仅模拟器宿主 sim_main 消费，真机不触发）。
 *
 * 三个钩子：
 * - on_sim_start：挂 TX 环回观察器（仅环回 4 条请求，见 sim_tx_loopback_cb），
 *   把 UI 发出的部分请求就地合成合法响应（替代真实主控进程）；
 *   --ipc-selftest / --ipc-menu 时批量注入合成通知/响应帧，走完整解码/分发/
 *   桥/视图链路，用于端到端回归。
 * - on_sim_mock：绕过 IPC 直接构造 12 条回放假数据并切到回放屏（缩略图模式
 *   显示 12 条，表格模式受 page_rows=10 限制仅显示前 10 条），供无主控环境下调试。
 * - on_sim_keys_done：自动按键脚本跑完后打印菜单/焦点不变量日志。
 *
 * 按键脚本键槽映射速查：0=UP, 1=ENTER, 2=DOWN, 3=ESC（与 product_descriptor.c 一致）。
 */
#include "ui/products/zk1756/sim/zk_sim.h"
#include "ui/base/keypad_indev.h"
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
#include "ui/products/zk1756/views/layout_metrics.h"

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

/* 注入一帧合成消息：跳过 Wire 结构体开头的 18B 协议帧头（由注入器统一补），
 * 只送 payload 部分 */
#define ZK_SIM_PUSH_WIRE(msg_type, wire_obj) \
    ui_ipc_sim_push_frame((msg_type), \
                          (const uint8_t *)&(wire_obj) + sizeof(UiIpcMessageHeader), \
                          sizeof(wire_obj) - sizeof(UiIpcMessageHeader), \
                          NULL, 0U)

/*
 * 模拟器本地环回响应器：在无主控进程时为菜单请求自动合成合法响应。
 * 注意：仅环回 4 条请求（WEAPON_OPERATE_MARK_CONFIG、WEAPON_OPERATE_SHOOT_DISTANCE、
 * GET_VERSION_INFO、GET_WIFI_INFO），其余请求直接忽略。
 */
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
        /* 切枪/查询响应：回显请求里的枪号（协议 1-based，0 视为缺省补 1），
         * 固定合成 100/200/300M 三档距离供分划板状态机走完整流程 */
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
        /* 变长字符串响应走 sim_push_frame 的 strs 通道（result + 字符串表） */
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

/* 按真实主控上电时序注入一组覆盖各桥回调的合成通知/响应帧 */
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

/* 模拟器启动钩子：挂环回响应器；带自检参数时再注入合成帧 */
static void on_sim_start(const ui_app_args_t * args)
{
    ui_ipc_sim_set_tx_observer(sim_tx_loopback_cb, NULL);
    if(args != NULL && args->sim_ipc_selftest) {
        inject_ipc_selftest_frames(args->sim_ipc_menu);
    }
}

/*
 * mock 回放钩子：不经 IPC，直接填 12 条假文件元数据 + 本地缩略图路径
 * （缩略图模式每页 12 条全显示；表格模式每页 10 行，仅显示前 10 条），
 * 设置单页分页状态并加载回放屏。同时按真实回放页行为隐藏分划叠加层、
 * 置 in_playback_page，保证 mock 场景与真机页面互斥约束一致。
 */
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
        /* 混排两种媒体类型：下标 1/4 为照片(0)，其余为视频(1) */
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

/* 按键脚本结束钩子：打印菜单开合/焦点/回放激活等不变量，供回归脚本断言 */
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

/* 模拟器虚拟按键点击前置钩子：真机上菜单由主控 MSG_4_NOTIFY_MAIN_MENU_OPERATE
 * 打开；纯模拟器下若停留在主屏、菜单关闭、无弹窗、未在回放页且焦点组为空，
 * 点击 UP/ENTER/DOWN（非 ESC 槽位 3）即本地唤出顶层菜单第 1 页并消费本次点击。 */
static bool on_sim_key_click(uint8_t slot)
{
    if(slot == 3U) return false;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return false;

    lv_group_t * grp = ui_keypad_get_group();
    if(lv_screen_active() == ctx->views.main_screen &&
       !zk_menu_view_is_top_open(&ctx->views.menu) &&
       !ctx->state.in_playback_page &&
       ui_popup_stack_depth(&ctx->views.popup_stack) == 0U &&
       (grp == NULL || lv_group_get_obj_count(grp) == 0U)) {
        zk_menu_show_top_page1(ctx);
        return true;
    }
    return false;
}

static const ui_sim_hooks_t k_zk_sim_hooks = {
    .on_sim_start         = on_sim_start,
    .on_sim_mock          = on_sim_mock,
    .on_sim_keys_done     = on_sim_keys_done,
    .on_sim_key_click     = on_sim_key_click,
    .sim_keys_bottom_left = false,
    .sim_keys_offset_y    = ZK_SIM_KEYS_OFFSET_Y,
};

const ui_sim_hooks_t * zk_sim_get_hooks(void)
{
    return &k_zk_sim_hooks;
}

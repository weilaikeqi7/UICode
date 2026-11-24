/*
 * rg_sim.c —— rg26c 模拟器钩子实现
 *
 * 三条能力：
 *  1) sim_tx_loopback_cb：观察 UI 发出的请求，对版本/WIFI/伪彩三类
 *     立即合成应答，让菜单流程在无业务端时可走通；
 *  2) inject_rg26c_selftest_frames：一次性注入覆盖各 HUD 通道的合成
 *     通知（能力/配置/姿态/测距/GNSS/自检…），驱动全链路自测；
 *  3) on_sim_mock / on_sim_keys_done：回放假列表与焦点不变量日志。
 */
#include "ui/products/rg26c/sim/rg_sim.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_requests.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/ipc/transport/transport.h"
#include "ui/products/rg26c/features/menu_ctrl.h"
#include "ui/products/rg26c/features/playback_ctrl.h"
#include "ui/products/rg26c/features/rg_features.h"

#include <stdio.h>
#include <string.h>

/* 注入定长 wire 结构体时跳过 18B UiIpcMessageHeader：
 * sim_push_frame 只收 payload，头部由组帧层 ui_ipc_encode_frame 重建，派发层仅校验分发 */
#define RG_SIM_PUSH_WIRE(msg_type, wire_obj) \
    ui_ipc_sim_push_frame((msg_type), \
                          (const uint8_t *)&(wire_obj) + sizeof(UiIpcMessageHeader), \
                          sizeof(wire_obj) - sizeof(UiIpcMessageHeader), \
                          NULL, 0U)

/* TX 观察回环：无业务端时对三类请求就地合成成功应答；
 * 其余请求静默丢弃（UI 侧表现为无响应，不影响导航） */
static void sim_tx_loopback_cb(const UiIpcMessageBuffer * msg,
                               ROE_SIZE message_bytes,
                               void * user_data)
{
    (void)message_bytes;
    (void)user_data;
    if(msg == NULL) return;

    switch(msg->msgType) {
    case MSG_4_REQ_RES_GET_VERSION_INFO: {
        ROE_U8 result = 0U;
        const char * strs[1] = { "RG26C_V01.01" };
        (void)ui_ipc_sim_push_frame(msg->msgType, &result, sizeof(result), strs, 1U);
        break;
    }
    case MSG_4_REQ_RES_GET_WIFI_INFO: {
        ROE_U8 result = 0U;
        const char * strs[3] = { "RG26C_AP", "12345678", "rtsp://192.168.1.1/live" };
        (void)ui_ipc_sim_push_frame(msg->msgType, &result, sizeof(result), strs, 3U);
        break;
    }
    case MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING: {
        UiResponseAdjustInfraredPseudoColor rsp;
        memset(&rsp, 0, sizeof(rsp));
        rsp.result = 0U;
        (void)RG_SIM_PUSH_WIRE(msg->msgType, rsp);
        break;
    }
    default:
        break;
    }
}

/* 合成通知自测：按编号覆盖各 HUD/菜单通道；帧只入队，
 * 由 UI tick 的 process_pending_events 消费（与真机同一入站路径） */
static void inject_rg26c_selftest_frames(const ui_app_args_t * args)
{
    bool open_menu = (args != NULL && args->sim_ipc_menu);
    UI_LOG_USER("[SIM][SELFTEST] injecting rg26c synthetic IPC frames (open_menu=%d)",
                (int)open_menu);

    /* 0. 外设能力通知（按 --no-gnss / --no-compass 动态裁剪） */
    {
        UiNotificationDeviceAbility ab;
        memset(&ab, 0, sizeof(ab));
        ab.cameraVideoInputCount   = 1U;
        ab.lowLightVideoInputCount = 1U;
        ab.infraredVideoInputCount = 1U;
        ab.mcfVideoInputCount      = 1U;
        ab.mainDisplayCount        = 1U;
        ab.audioInputCount         = 1U;
        ab.audioOutputCount        = 1U;
        ab.usbCount                = 1U;
        ab.wifiCount               = 1U;
        ab.compassCount            = (args != NULL && args->sim_no_compass) ? 0U : 1U;
        ab.gnssCount               = (args != NULL && (args->sim_no_gnss || args->sim_no_compass)) ? 0U : 1U;
        ab.rangeFinderCount        = 1U;
        ab.panTiltCount            = 1U;
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_DEVICE_ABILITY, ab);
    }
    /* 1. 初始配置（测试 language=3 阿拉伯语不越界丢包） */
    {
        UiNotificationDeviceInitConfig cfg;
        memset(&cfg, 0, sizeof(cfg));
        cfg.satelliteSystem = 1U;
        cfg.language = 3U;
        cfg.hotTrackSwitch = 0U;
        cfg.targetRecognitionSwitch = 1U;
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO, cfg);
    }
    /* 2. 资源目录通知（验证 album + thumbnail 拼接） */
    {
        const char * const paths[4] = { "/mnt/sdcard/DCIM", ".thumbs", "reticle", "translate" };
        (void)ui_ipc_sim_push_frame(MSG_4_NOTIFY_RESOURCE_PATH_INFO, NULL, 0U, paths, 4U);
    }
    /* 3. 罗盘姿态 */
    {
        UiNotificationCompassData cd = { .pitch = 3.25f, .roll = 12.5f, .yaw = 45.0f };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_COMPASS_DATA, cd);
    }
    /* 4. 拍照与录制 */
    {
        UiNotificationCaptureStatus cap = { .action = 1U };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_CAPTURE_STATUS, cap);
        UiNotificationRecordStatus rec = { .countUpTime = 65 };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_RECORD_STATUS, rec);
    }
    /* 5. 视频变倍、观察模式、主显示 OLED 状态 */
    {
        UiNotificationVideoZoomInfo vz = { .precision = 1U, .zoomValue = 7.5f };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_VIDEO_ZOOM_INFO, vz);
        UiNotificationObserveMode om = { .mainScreenMode = 1U, .pipMode = 0U };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_OBSERVE_MODE, om);
        UiNotificationMainDisplayStatus mds = { .state = 1U };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_MAIN_DISPLAY_STATUS, mds);
    }
    /* 6. 非菜单态硬件按键按下（验证带边条模式下 ENTER 图标变按下态且不移动菜单焦点） */
    {
        UiNotificationKeyEventInfo key = { .inMenu = 0U, .keyCode = 4U, .keyEvent = 1U };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_KEY_EVENT_INFO, key);
    }
    /* 7. 测距数据与倒计时 */
    {
        UiNotificationRangeData rd;
        memset(&rd, 0, sizeof(rd));
        rd.targetCount = 1U;
        rd.hasLocation = 0U;
        rd.firstDistance = 123.4f;
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_RANGE_DATA, rd);

        UiNotificationRangeCountdown rcd = { .countDown = 65U };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_RANGE_COUNT_DOWN, rcd);
    }
    /* 8. 外接电池与实时外设信息 */
    {
        UiNotificationPeripheralBatteryInfo bat = {
            .deviceType = 1U, .deviceId = 0U, .batteryPercent = 55U
        };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO, bat);

        UiNotificationPeripheralRealTimeInfo rt = {
            .sdPercent = 42U, .externalPower = 1U, .batteryPercent = 88U, .sdAvailableGB = 25.5f
        };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO, rt);
    }
    /* 9. 伪彩切换响应 + GNSS + 自检 */
    {
        UiResponseAdjustInfraredPseudoColor pc = { .result = 0U };
        (void)RG_SIM_PUSH_WIRE(MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING, pc);

        UiNotificationGnssData gnss;
        memset(&gnss, 0, sizeof(gnss));
        gnss.valid = 1U;
        gnss.satelliteCount = 12U;
        gnss.gaussZone = 3U;
        gnss.gaussX = 123456.75;
        gnss.gaussY = 654321.25;
        gnss.longitude = 116.3975f;
        gnss.latitude = 39.9087f;
        gnss.altitude = 45.5f;
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_GNSS_DATA, gnss);

        UiNotificationPeripheralSelfTestInfo st;
        memset(&st, 0, sizeof(st));
        st.selfCheckState = 0U;
        for(uint32_t i = 0; i < RG_SELF_TEST_ITEMS; i++) {
            st.selfItem[i] = 1U;
        }
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO, st);
    }
    /* 10. 按需展开菜单 */
    if(open_menu) {
        UiNotificationMainMenuOperate mmo = { .action = 1U, .option = 0U };
        (void)RG_SIM_PUSH_WIRE(MSG_4_NOTIFY_MAIN_MENU_OPERATE, mmo);
    }
}

static void on_sim_start(const ui_app_args_t * args)
{
    /* 主控替身桥接（--host-port）已接管出站观察者：本地回环会把请求自己答掉，
     * 让控制器看不到真实请求流，所以此时必须让位。 */
    if(args == NULL || args->sim_host_port <= 0) {
        ui_ipc_sim_set_tx_observer(sim_tx_loopback_cb, NULL);
    }
    if(args != NULL && args->sim_ipc_selftest) {
        inject_rg26c_selftest_frames(args);
    }
}

/* --mock：不发 IPC，直接构造一页假视频列表喂给回放响应处理函数，
 * 缩略图指向产品 mock_thumbs 目录（可命令行覆盖） */
static void on_sim_mock(const ui_app_args_t * args, const char * mock_dir)
{
    (void)args;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;

    const char * dir = (mock_dir != NULL && mock_dir[0] != '\0')
                           ? mock_dir
                           : "ui/products/rg26c/mock_thumbs";
    snprintf(ctx->state.thumb_path, sizeof(ctx->state.thumb_path), "%s", dir);

    ui_ipc_media_list_t list;
    memset(&list, 0, sizeof(list));
    uint16_t rows = ctx->state.playback.paging.page_rows;
    list.result = 0U;
    list.total_count = rows;
    list.count = (ROE_U8)rows;

    for(uint16_t i = 0; i < rows; i++) {
        ui_ipc_media_item_t * it = &list.items[i];
        it->type = 1U;
        it->size = (ROE_S64)(1 + i) * 1024 * 1024;
        it->duration = (ROE_S32)(68U + i * 137U);
        it->create_time = 1761600000U + i * 3600U;
        snprintf(it->filename, sizeof(it->filename), "mock_%02u.mp4", (unsigned)(i + 1U));
    }

    ctx->state.in_playback_list = true;
    ctx->state.in_video_play = false;
    ctx->state.pb_req_type = 1U;
    lv_screen_load(ctx->views.playback.screen);
    rg_playback_on_rsp_file_list(ctx, &list);
}

/* 按键脚本跑完后的不变量检查：顶层菜单态要求"唯一 hot 图标 == 焦点对象"，
 * 其它态只要求存在焦点；hot 计数 >1 说明高亮残留（回归 bug 信号） */
static void on_sim_keys_done(const ui_app_args_t * args)
{
    (void)args;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;

    int hot = 0;
    int hot_index = -1;
    for(uint8_t i = 0; i < ctx->state.top_icon_count; i++) {
        if(ctx->views.menu.top_icon_hot[i]) {
            hot++;
            hot_index = (int)i;
        }
    }

    lv_group_t * grp = ui_keypad_get_group();
    lv_obj_t * focused_obj = grp ? lv_group_get_focused(grp) : NULL;
    bool top_focused_match = (hot_index >= 0 && focused_obj == ctx->views.menu.top_icons[hot_index]);
    bool any_focused = (focused_obj != NULL);

    UI_LOG_USER("[SIM][FOCUS] menu_state:%u focused:%d hot_icons:%d last_hot:%d",
                (unsigned)ctx->state.current_menu_state,
                (ctx->state.current_menu_state == RG_MENU_NONE) ? (int)top_focused_match : (int)any_focused,
                hot,
                hot_index);
    UI_LOG_USER("[SIM][INVARIANT] top_open:%d menu_state:%u focused:%d hot_icons:%d pb_active:%d",
                (int)ctx->state.top_menu_open,
                (unsigned)ctx->state.current_menu_state,
                (int)any_focused,
                hot,
                (int)ctx->state.in_playback_list);
}

/* 模拟器虚拟按键点击前置钩子：真机上菜单由主控 MSG_4_NOTIFY_MAIN_MENU_OPERATE
 * 驱动；无业务端的纯模拟器中，若停留在主屏、菜单隐藏、无全局弹窗且焦点组为空，
 * 点击任意虚拟键（ENTER/UP/DOWN）即本地唤出 L1 顶层菜单并消费本次点击，避免
 * 再把同一键二次注入刚打开的菜单（如点一次 ENTER 误进二级子菜单）。 */
static bool on_sim_key_click(uint8_t slot)
{
    (void)slot;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return false;

    lv_obj_t * menu = ctx->views.menu.menu_box;
    lv_group_t * grp = ui_keypad_get_group();
    if(menu != NULL && lv_obj_is_hidden(menu) &&
       lv_obj_get_screen(menu) == lv_screen_active() &&
       ctx->state.dialog_layer_mask == 0U &&
       (grp == NULL || lv_group_get_obj_count(grp) == 0U)) {
        rg_menu_open_top(ctx);
        return true;
    }
    return false;
}

/* sim_keys_bottom_left=true：按键提示浮层放左下角避让边条
 * （zk/bs 为 false=底部居中） */
/* 主控替身 STATE_DUMP：把产品私有业务状态导成 JSON（供控制器断言菜单/回放/弹窗态）。
 * 只报确定性字段，不报时间/随机量，便于基线零容差比对。 */
static const char * state_json(char * buf, size_t cap)
{
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL || buf == NULL || cap == 0U) return NULL;

    int hot = 0;
    int hot_index = -1;
    for(uint8_t i = 0; i < ctx->state.top_icon_count; i++) {
        if(ctx->views.menu.top_icon_hot[i]) {
            hot++;
            hot_index = (int)i;
        }
    }

    lv_group_t * grp = ui_keypad_get_group();
    lv_obj_t * focused = grp ? lv_group_get_focused(grp) : NULL;
    lv_obj_t * menu = ctx->views.menu.menu_box;
    int menu_hidden = (menu != NULL) ? (int)lv_obj_is_hidden(menu) : 1;

    int n = snprintf(buf, cap,
        "{\"ok\":true,\"menu_state\":%u,\"top_menu_open\":%d,\"menu_hidden\":%d,"
        "\"in_playback_list\":%d,\"in_video_play\":%d,\"dialog_mask\":%u,"
        "\"top_icon_count\":%u,\"hot_icons\":%d,\"hot_index\":%d,"
        "\"focused\":%d,\"page_rows\":%u}",
        (unsigned)ctx->state.current_menu_state,
        (int)ctx->state.top_menu_open,
        menu_hidden,
        (int)ctx->state.in_playback_list,
        (int)ctx->state.in_video_play,
        (unsigned)ctx->state.dialog_layer_mask,
        (unsigned)ctx->state.top_icon_count,
        hot,
        hot_index,
        (focused != NULL) ? 1 : 0,
        (unsigned)ctx->state.playback.paging.page_rows);
    if(n < 0) return NULL;
    return buf;
}
static const ui_sim_hooks_t k_rg_sim_hooks = {
    .on_sim_start         = on_sim_start,
    .on_sim_mock          = on_sim_mock,
    .on_sim_keys_done     = on_sim_keys_done,
    .on_sim_key_click     = on_sim_key_click,
    .sim_keys_bottom_left = true,
    .sim_keys_offset_y    = -8,
    .state_json           = state_json,
};

const ui_sim_hooks_t * rg_sim_get_hooks(void)
{
    return &k_rg_sim_hooks;
}

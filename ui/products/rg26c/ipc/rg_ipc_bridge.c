/*
 * rg_ipc_bridge.c —— IPC 回调接线实现
 *
 * 模式：多数通知直接调 osd/frame_bar 的 setter 刷新 HUD，需要持久状态/菜单同步的项
 * 写入 rg_state_t（状态唯一真源）；若相关子菜单正开着，
 * 额外 populate 一次让菜单行文本同步（值以设备通知为准，非 UI 猜测）。
 * 复杂业务（弹窗/校准/回放）转发给 menu_ctrl / playback_ctrl。
 * 所有回调运行在 LVGL 主循环线程（dispatcher 已投递），无需加锁。
 */
#include "ui/products/rg26c/ipc/rg_ipc_bridge.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/features/menu_ctrl.h"
#include "ui/products/rg26c/features/playback_ctrl.h"

#include <stdio.h>
#include <string.h>

/* 自检自动退出定时器：全过 1s / 有异常 60s 兜底，到点走同一退出路径 */
static void self_test_timer_cb(lv_timer_t * timer)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)lv_timer_get_user_data(timer);
    if(ctx == NULL) return;
    rg_menu_exit_self_test(ctx);
}

/* ---- 1. 系统与菜单导航通知 ---- */
/* 开机初始配置：卫星制式/目标识别开关/语言。
 * 注意 UI 开关索引与协议相反：协议非 0=开 → UI idx 0=开；
 * 语言只在变化时切换并广播 i18n 监听（触发各视图 relocalize） */
static void on_device_init_config(void * user_ctx, const UiNotificationDeviceInitConfig * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.gnss_sys_idx = msg->satelliteSystem & 3U;
    ctx->state.detect_sw_idx = (msg->targetRecognitionSwitch != 0U) ? 0U : 1U;
    int previous = ui_i18n_current_index();
    int active = ui_i18n_select_by_lang_id((int)msg->language);
    bool lang_changed = active >= 0 && active != previous;
    if(lang_changed) {
        int pack_id = ui_i18n_pack_lang_id(active);
        ctx->state.lang_idx = (pack_id >= 0) ? (uint8_t)pack_id : (uint8_t)active;
        ui_i18n_notify_listeners();
    }
    if(!lang_changed &&
       (ctx->state.current_menu_state == RG_MENU_GNSS ||
        ctx->state.current_menu_state == RG_MENU_IMAGE_MODE)) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, ctx->state.current_menu_state);
    }
}

/* 业务端下发相册/缩略图/翻译目录（可能带 "A:" 盘符）：
 * 落库相册缩略图路径，translate 目录非空时重扫语言包并全量重译 */
static void on_resource_path(void * user_ctx, const ui_ipc_resource_paths_t * paths)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || paths == NULL) return;
    rg_state_set_thumbnail_dir(&ctx->state, paths->album, paths->thumbnail);
    if(paths->translate[0] != '\0') {
        if(ui_i18n_sync_ipc_dir(paths->translate) == 0) {
            int active = ui_i18n_current_index();
            int pack_id = ui_i18n_pack_lang_id(active);
            ctx->state.lang_idx = (pack_id >= 0) ? (uint8_t)pack_id : (uint8_t)active;
            ui_i18n_notify_listeners();
        }
    }
}

/* 物理按键通知：inMenu=1 时把协议键码转成 LVGL 键值注入输入设备
 * （与模拟器键盘走同一 keypad 路径）；否则只刷边条按键图标 */
static void on_key_event(void * user_ctx, const UiNotificationKeyEventInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    /* 严格二选一：inMenu == 1 注入按键导航，否则仅刷新带边条模式的硬件按键图标 */
    if(msg->inMenu == 1U) {
        ui_keypad_inject_ipc_code(msg->keyCode);
    } else {
        rg_frame_bar_set_key_status(&ctx->views.frame_bar, msg->keyCode, msg->keyEvent);
    }
}

/* 业务端遥控菜单：action 0+option 1=关闭全部菜单（代发 exit 请求），
 * action 1=打开顶层菜单（等效按 M 键） */
static void on_main_menu_operate(void * user_ctx, const UiNotificationMainMenuOperate * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    if(msg->action == UI_MENU_ACTION_EXIT) {
        if(msg->option == UI_MENU_EXIT_ONE_LEVEL) {
            rg_menu_go_back_one_level(ctx);
        } else if(msg->option == UI_MENU_EXIT_ALL) {
            rg_menu_close_all(ctx, true);
        }
    } else if(msg->action == UI_MENU_ACTION_OPEN) {
        rg_menu_open_top(ctx);
    }
}

static void on_dialog_box_display(void * user_ctx, const UiNotificationDialogBoxDisplay * msg)
{
    rg_menu_on_dialog_display((rg_app_ctx_t *)user_ctx, msg);
}

/* ---- 2. 视频 / 媒体 / 外设通知 ---- */
static void on_main_display_status(void * user_ctx, const UiNotificationMainDisplayStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_frame_bar_set_oled_status(&ctx->views.frame_bar, msg->state);
}

/* 变倍通知：倍率由设备异步回报（UI 只发方向），除刷 HUD 外，
 * 显示子菜单开着时同步第 3 行（下标 2）的倍率文本 */
static void on_video_zoom(void * user_ctx, const UiNotificationVideoZoomInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    /* 精度来自协议字段：钳到 0..2，防异常值生成超长文本撑坏布局 */
    uint8_t precision = (msg->precision > 2U) ? 2U : msg->precision;
    ctx->state.zoom_value = msg->zoomValue;
    ctx->state.zoom_precision = precision;
    rg_osd_set_zoom(&ctx->views.osd, msg->zoomValue, precision);
    if(ctx->state.current_menu_state == RG_MENU_DISPLAY) {
        lv_label_set_text_fmt(ctx->views.menu.submenu_rows[2].value_label,
                              "x%.*f", (int)precision, (double)msg->zoomValue);
    }
}

/* 观察模式通知：仅接受 0/1/2，非法值忽略并告警（不取模，避免静默显示错误模式） */
static void on_observe_mode(void * user_ctx, const UiNotificationObserveMode * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    if(msg->mainScreenMode > 2U) {
        UI_LOG_WARN("[RG][IPC] invalid mainScreenMode:%u ignored", (unsigned)msg->mainScreenMode);
        return;
    }
    ctx->state.fusion_mode_idx = msg->mainScreenMode;
    /* pipMode: 0=开 1=关，更新画中画电源状态（影响顶层域过滤逻辑） */
    ctx->state.pip_power_idx = (msg->pipMode == 0U) ? 0U : 1U;
    rg_osd_set_observe_mode(&ctx->views.osd, ctx->state.fusion_mode_idx);
    /* 融合模式/画中画切换会影响可见光/红外参数域的可见性，需重建顶层域表与菜单图标。
     * 复用能力变更的收口逻辑：L1 打开时同步焦点组与高亮，防止视觉顺序与焦点组顺序脱节；
     * L2 打开期间只同步图标高亮，不得重建 L1 焦点组——本通知是模式切换请求的异步回包，
     * 到达时用户仍停留在 L2 调值，重建会夺走 L2 行焦点，后续按键被误当成 L1 导航 */
    rg_menu_on_device_ability(ctx);
    if(ctx->state.current_menu_state == RG_MENU_IMAGE_MODE) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_IMAGE_MODE);
    }
}

static void on_capture_status(void * user_ctx, const UiNotificationCaptureStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_capture(&ctx->views.osd, msg->action);
}

static void on_record_status(void * user_ctx, const UiNotificationRecordStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_record(&ctx->views.osd, &ctx->state, msg->countUpTime);
}

/* 设备能力通知：决定融合模式数（有无 MCF 多光谱通道 3/2 种）与
 * GNSS/罗盘/云台域是否存在；能力变化须重建顶层域表和菜单图标环 */
static void on_device_ability(void * user_ctx, const UiNotificationDeviceAbility * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.has_mcf = (msg->mcfVideoInputCount == 1U);
    ctx->state.fusion_mode_count = ctx->state.has_mcf ? 3U : 2U;
    ctx->state.has_gnss = (msg->gnssCount == 1U);
    ctx->state.has_compass = (msg->compassCount == 1U);
    ctx->state.has_pantilt = (msg->panTiltCount == 1U);

    rg_menu_on_device_ability(ctx);
}

/* 自检进度通知：selfCheckState==0 表示仍在自检，只刷 7 项标签就返回；
 * 非 0 为终态——sum==7（7 项全"正常"=1）则 1s 后自动退出，
 * 否则亮"确定"按钮并独占焦点组，60s 无人确认也兜底退出。
 * 每次终态都先删旧定时器，防止重复通知叠加多个定时器。 */
static void on_self_test(void * user_ctx, const UiNotificationPeripheralSelfTestInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    for(uint32_t i = 0; i < RG_SELF_TEST_ITEMS; i++) {
        ctx->state.self_test_items[i] = (msg->selfItem[i] < 3U) ? msg->selfItem[i] : 0U;
    }
    rg_self_test_view_apply_states(&ctx->views.self_test, ctx->state.self_test_items);

    if(msg->selfCheckState == 0U) return;

    rg_osd_set_sd_state(&ctx->views.osd, ctx->state.self_test_items[2] == 1U); /* 下标 2=存储卡 */

    bool all_pass = true;
    for(uint32_t i = 0; i < RG_SELF_TEST_ITEMS; i++) {
        if(ctx->state.self_test_items[i] != 1U) {
            all_pass = false;
            break;
        }
    }

    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }

    if(all_pass) {
        bool on_selftest = ((ctx->state.dialog_layer_mask & RG_DLG_LAYER_SELFTEST) != 0U) ||
                           (ctx->views.self_test.screen != NULL &&
                            lv_screen_active() == ctx->views.self_test.screen);
        if(ctx->views.self_test.confirm_box != NULL) {
            lv_obj_set_hidden(ctx->views.self_test.confirm_box, true);
        }
        if(on_selftest) {
            ctx->state.dialog_layer_mask |= RG_DLG_LAYER_SELFTEST;
            ctx->self_test_timer = lv_timer_create(self_test_timer_cb, 1000U, ctx);
        }
    } else {
        ctx->state.dialog_layer_mask |= RG_DLG_LAYER_SELFTEST;
        if(ctx->views.self_test.screen != NULL &&
           lv_screen_active() != ctx->views.self_test.screen) {
            lv_screen_load(ctx->views.self_test.screen);
        }
        lv_obj_set_hidden(ctx->views.self_test.confirm_box, false);
        rg_menu_sync_dialog_focus(ctx);
        ctx->self_test_timer = lv_timer_create(self_test_timer_cb, 60000U, ctx);
    }
}

static void on_peripheral_realtime(void * user_ctx, const UiNotificationPeripheralRealTimeInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.sd_percent = msg->sdPercent;
    ctx->state.external_power = msg->externalPower;
    ctx->state.battery_percent = msg->batteryPercent;
    rg_osd_set_realtime(&ctx->views.osd, msg->sdPercent, msg->externalPower, msg->batteryPercent);
}

static void on_battery_info(void * user_ctx, const UiNotificationPeripheralBatteryInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_ext_battery(&ctx->views.osd, msg->deviceType, msg->batteryPercent);
}

/* 坏点阈值通知：min/max 供菜单编辑钳位，default 为当前阈值；
 * 坏点面板开着时同步第 2 行（下标 1=阈值行）文本 */
static void on_bad_pixel_threshold(void * user_ctx, const UiNotificationInfraredBadPixelThreshold * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.bp_min = msg->minValue;
    ctx->state.bp_max = msg->maxValue;
    ctx->state.bp_threshold = msg->defaultValue;
    if(ctx->state.badpixel_open) {
        lv_label_set_text_fmt(ctx->views.menu.badpixel_rows[1].value_label,
                              "%u", (unsigned)msg->defaultValue);
    }
}

/* 坏点数量通知：刷面板第 1 行（下标 0=只读数量行） */
static void on_bad_pixel_count(void * user_ctx, const UiNotificationInfraredBadPixelCount * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.bp_count = msg->badPixelCount;
    lv_label_set_text_fmt(ctx->views.menu.badpixel_rows[0].value_label,
                          "%u", (unsigned)msg->badPixelCount);
}

/* ---- 3. 罗盘 / GNSS / 测距 / 云台通知 ---- */
static void on_compass_data(void * user_ctx, const UiNotificationCompassData * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.yaw_deg = msg->yaw;
    ctx->state.pitch_deg = msg->pitch;
    ctx->state.roll_deg = msg->roll;
    rg_osd_set_compass_angles(&ctx->views.osd, msg->yaw, msg->pitch, msg->roll);
}

/* 初始磁偏角通知：协议浮点度数 ×100 转成 0.01° 整数落库（菜单两行
 * 整度/小数编辑共用该整数）；罗盘子菜单开着时重新 populate */
static void on_magnetic_declination(void * user_ctx, const UiNotificationInitialMagneticDeclination * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.declination_total = (int32_t)(msg->magneticDeclination * 100.0f);
    if(ctx->state.current_menu_state == RG_MENU_COMPASS) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_COMPASS);
    }
}

static void on_compass_calibration_score(void * user_ctx, const UiNotificationCompassCalibrationScore * msg)
{
    rg_menu_on_calibration_score((rg_app_ctx_t *)user_ctx, msg);
}

static void on_gnss_data(void * user_ctx, const UiNotificationGnssData * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_gnss_data(&ctx->views.osd, &ctx->state, msg);
}

/* 测距机开关状态：协议非 0=开 → UI idx 0=开（索引相反）；
 * 同步 HUD 图标与开着的测距子菜单 */
static void on_range_finder_status(void * user_ctx, const UiNotificationRangeFinderStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ctx->state.range_power_idx = (msg->state != 0U) ? 0U : 1U;
    rg_osd_set_rangefinder_on(&ctx->views.osd, msg->state != 0U);
    if(ctx->state.current_menu_state == RG_MENU_RANGEFINDER) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_RANGEFINDER);
    }
}

static void on_range_data(void * user_ctx, const UiNotificationRangeData * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_range_data(&ctx->views.osd, msg);
}

static void on_range_countdown(void * user_ctx, const UiNotificationRangeCountdown * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_osd_set_range_countdown(&ctx->views.osd, msg->countDown);
}

/* 云台水平运行状态：state 1=右转中 2=左转中 其它=停止。
 * idx 语义为"下一步可执行动作"：运行中的方向 idx=0（菜单行显示"停止"），
 * 另一方向 idx=1（显示可启动）；停止时两行都显示可启动 */
static void on_pantilt_h_running(void * user_ctx, const UiNotificationPanTiltHorizontalRunningStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    if(msg->state == 1U) {
        ctx->state.ptz_left_idx = 1U;
        ctx->state.ptz_right_idx = 0U;
    } else if(msg->state == 2U) {
        ctx->state.ptz_left_idx = 0U;
        ctx->state.ptz_right_idx = 1U;
    } else {
        ctx->state.ptz_left_idx = 1U;
        ctx->state.ptz_right_idx = 1U;
    }
    if(ctx->state.current_menu_state == RG_MENU_PANTILT) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_PANTILT);
    }
}

/* 云台垂直运行状态：state 1=上仰中 2=下俯中 其它=停止；idx 语义同水平 */
static void on_pantilt_v_running(void * user_ctx, const UiNotificationPanTiltVerticalRunningStatus * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    if(msg->state == 1U) {
        ctx->state.ptz_up_idx = 0U;
        ctx->state.ptz_down_idx = 1U;
    } else if(msg->state == 2U) {
        ctx->state.ptz_up_idx = 1U;
        ctx->state.ptz_down_idx = 0U;
    } else {
        ctx->state.ptz_up_idx = 1U;
        ctx->state.ptz_down_idx = 1U;
    }
    if(ctx->state.current_menu_state == RG_MENU_PANTILT) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_PANTILT);
    }
}

static void on_pantilt_operate(void * user_ctx, const UiNotificationPanTiltOperateInfo * msg)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    rg_frame_bar_set_gimbal_status(&ctx->views.frame_bar, msg->direction, msg->state);
}

/* ---- 4. 响应回调 ---- */
static void on_rsp_get_app_version(void * user_ctx, const ui_ipc_version_info_t * info)
{
    if(info == NULL || info->result != 0U) return;
    rg_menu_on_version_info((rg_app_ctx_t *)user_ctx, info->version);
}

static void on_rsp_get_wifi_info(void * user_ctx, const ui_ipc_wifi_info_t * info)
{
    if(info == NULL || info->result != 0U) return;
    rg_menu_on_wifi_info((rg_app_ctx_t *)user_ctx, info);
}

static void on_rsp_restore_factory(void * user_ctx, const UiResponseRestoreFactory * res)
{
    if(res == NULL) return;
    rg_menu_on_restore_factory_rsp((rg_app_ctx_t *)user_ctx, res->result);
}

static void on_rsp_format_disk(void * user_ctx, const UiResponseFormatDisk * res)
{
    if(res == NULL) return;
    rg_menu_on_format_disk_rsp((rg_app_ctx_t *)user_ctx, res->result);
}

static void on_rsp_infrared_pseudo_color(void * user_ctx, const UiResponseAdjustInfraredPseudoColor * res)
{
    if(res == NULL) return;
    rg_menu_on_pseudocolor_rsp((rg_app_ctx_t *)user_ctx, res->result);
}

static void on_rsp_get_media_list(void * user_ctx, const ui_ipc_media_list_t * list)
{
    rg_playback_on_rsp_file_list((rg_app_ctx_t *)user_ctx, list);
}

static void on_rsp_delete_media(void * user_ctx, const UiResponseDeleteMediaFile * res)
{
    rg_playback_on_rsp_delete((rg_app_ctx_t *)user_ctx, res);
}

static void on_rsp_play_media(void * user_ctx, const UiResponsePlayMediaFile * res)
{
    rg_playback_on_rsp_play((rg_app_ctx_t *)user_ctx, res);
}

static void on_rsp_stop_media_play(void * user_ctx, const UiResponseStopMediaFilePlay * res)
{
    rg_playback_on_rsp_stop((rg_app_ctx_t *)user_ctx, res);
}

static void on_rsp_play_adjacent_media(void * user_ctx, const UiResponsePlayAdjacentMediaFile * res)
{
    rg_playback_on_rsp_adjacent((rg_app_ctx_t *)user_ctx, res);
}

/* 注册全部通知/响应回调：handlers 表按值拷贝进 dispatcher，
 * user_ctx 借用 ctx 单指针，生命周期须覆盖整个注册期 */
void rg_ipc_bridge_init(rg_app_ctx_t * ctx)
{
    ui_ipc_handlers_t h;
    memset(&h, 0, sizeof(h));

    h.notify.on_device_init_config        = on_device_init_config;
    h.notify.on_resource_path             = on_resource_path;
    h.notify.on_key_event                 = on_key_event;
    h.notify.on_main_menu_operate         = on_main_menu_operate;
    h.notify.on_dialog_box_display        = on_dialog_box_display;
    h.notify.on_main_display_status       = on_main_display_status;
    h.notify.on_video_zoom                = on_video_zoom;
    h.notify.on_observe_mode              = on_observe_mode;
    h.notify.on_capture_status            = on_capture_status;
    h.notify.on_record_status             = on_record_status;
    h.notify.on_device_ability            = on_device_ability;
    h.notify.on_self_test                 = on_self_test;
    h.notify.on_peripheral_realtime       = on_peripheral_realtime;
    h.notify.on_battery_info              = on_battery_info;
    h.notify.on_bad_pixel_threshold       = on_bad_pixel_threshold;
    h.notify.on_bad_pixel_count           = on_bad_pixel_count;
    h.notify.on_compass_data              = on_compass_data;
    h.notify.on_magnetic_declination      = on_magnetic_declination;
    h.notify.on_compass_calibration_score = on_compass_calibration_score;
    h.notify.on_gnss_data                 = on_gnss_data;
    h.notify.on_range_finder_status       = on_range_finder_status;
    h.notify.on_range_data                = on_range_data;
    h.notify.on_range_countdown           = on_range_countdown;
    h.notify.on_pantilt_h_running         = on_pantilt_h_running;
    h.notify.on_pantilt_v_running         = on_pantilt_v_running;
    h.notify.on_pantilt_operate           = on_pantilt_operate;

    h.response.on_get_app_version       = on_rsp_get_app_version;
    h.response.on_get_wifi_info         = on_rsp_get_wifi_info;
    h.response.on_restore_factory       = on_rsp_restore_factory;
    h.response.on_format_disk           = on_rsp_format_disk;
    h.response.on_infrared_pseudo_color = on_rsp_infrared_pseudo_color;
    h.response.on_get_media_list        = on_rsp_get_media_list;
    h.response.on_delete_media          = on_rsp_delete_media;
    h.response.on_play_media            = on_rsp_play_media;
    h.response.on_play_adjacent_media   = on_rsp_play_adjacent_media;
    h.response.on_stop_media_play       = on_rsp_stop_media_play;

    ui_ipc_register_handlers(&h, ctx);
}

/* 注销：先删自检定时器（回调捕获了 ctx，晚于 ctx 销毁会悬垂），
 * 再清空 dispatcher 注册表 */
void rg_ipc_bridge_deinit(rg_app_ctx_t * ctx)
{
    if(ctx != NULL && ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    ui_ipc_register_handlers(NULL, NULL);
}

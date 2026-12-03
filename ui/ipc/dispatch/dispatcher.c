/*
 * 【派发层｜实现】入站单点分发器，全部运行在 UI 主线程：
 *   ui_ipc_process_pending_events：每 UI tick 从事件队列非阻塞取帧（限批 8 条）；
 *   ui_ipc_dispatch_frame：先 validator 整帧校验，再按 0x03/0x02 前缀分流；
 *   dispatch_response / dispatch_notification：消息号 -> 回调槽位的 switch 表，
 *     定长报文零拷贝强转回调，5 类变长报文先解码成栈上 DTO 再回调。
 * 未订阅（槽位 NULL）的消息静默跳过并视为消费成功；未知类型丢弃记日志。
 */
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/base/log.h"
#include "ui/ipc/codec/decoder.h"
#include "ui/ipc/codec/validator.h"
#include "ui/ipc/transport/event_queue.h"

#include <stdio.h>
#include <string.h>

/* 格式化负载十六进制预览（供入站消息诊断日志使用）。 */
static void format_payload_hex(const ROE_U8 * payload, ROE_SIZE payload_len,
                               ROE_SIZE max_bytes, char * out, size_t out_size)
{
    if(out == NULL || out_size == 0U) return;
    out[0] = '\0';
    if(payload == NULL || payload_len == 0U) return;

    ROE_SIZE limit = payload_len < max_bytes ? payload_len : max_bytes;
    size_t pos = 0U;
    for(ROE_SIZE i = 0; i < limit; i++) {
        int written = snprintf(out + pos, out_size - pos,
                               i == 0U ? "%02x" : " %02x",
                               (unsigned)payload[i]);
        if(written < 0 || (size_t)written >= out_size - pos) {
            pos = out_size - 1U;
            break;
        }
        pos += (size_t)written;
    }
    if(payload_len > limit && pos + 4U < out_size) {
        (void)snprintf(out + pos, out_size - pos, " ...");
    }
}

/* 记录入站通知的关键字段（固定负载优先打印可读字段，其余统一打负载 hex）。 */
static void log_dispatched_notification(ROE_SL msg_type, const char * name,
                                        const ROE_U8 * data, ROE_SIZE data_len)
{
    ROE_SIZE payload_len = data_len > sizeof(UiIpcMessageHeader)
                               ? (data_len - sizeof(UiIpcMessageHeader))
                               : 0U;
    const ROE_U8 * payload = data + sizeof(UiIpcMessageHeader);

    switch(msg_type) {
    case MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO: {
        const UiNotificationDeviceInitConfig * m = (const UiNotificationDeviceInitConfig *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) sat:%u lang:%u hotTrack:%u recog:%u",
                    name, (unsigned long)msg_type,
                    (unsigned)m->satelliteSystem, (unsigned)m->language,
                    (unsigned)m->hotTrackSwitch, (unsigned)m->targetRecognitionSwitch);
        return;
    }
    case MSG_4_NOTIFY_KEY_EVENT_INFO: {
        const UiNotificationKeyEventInfo * m = (const UiNotificationKeyEventInfo *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) inMenu:%u keyCode:%u keyEvent:%u",
                    name, (unsigned long)msg_type,
                    (unsigned)m->inMenu, (unsigned)m->keyCode, (unsigned)m->keyEvent);
        return;
    }
    case MSG_4_NOTIFY_MAIN_MENU_OPERATE: {
        const UiNotificationMainMenuOperate * m = (const UiNotificationMainMenuOperate *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) action:%u option:%u",
                    name, (unsigned long)msg_type,
                    (unsigned)m->action, (unsigned)m->option);
        return;
    }
    case MSG_4_NOTIFY_DIALOG_BOX_DISP: {
        const UiNotificationDialogBoxDisplay * m = (const UiNotificationDialogBoxDisplay *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) dialogType:%u option:%u",
                    name, (unsigned long)msg_type,
                    (unsigned)m->dialogType, (unsigned)m->option);
        return;
    }
    case MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH: {
        const UiNotificationOsdShowSwitch * m = (const UiNotificationOsdShowSwitch *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) all:%d datetime:%d",
                    name, (unsigned long)msg_type, (int)m->all, (int)m->datetime);
        return;
    }
    case MSG_4_NOTIFY_OBSERVE_MODE: {
        const UiNotificationObserveMode * m = (const UiNotificationObserveMode *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) main:%u pip:%u",
                    name, (unsigned long)msg_type,
                    (unsigned)m->mainScreenMode, (unsigned)m->pipMode);
        return;
    }
    case MSG_4_NOTIFY_VIDEO_ZOOM_INFO: {
        const UiNotificationVideoZoomInfo * m = (const UiNotificationVideoZoomInfo *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) zoom:%.2f prec:%u",
                    name, (unsigned long)msg_type,
                    (double)m->zoomValue, (unsigned)m->precision);
        return;
    }
    case MSG_4_NOTIFY_DEVICE_STATUS: {
        const UiNotificationDeviceStatus * m = (const UiNotificationDeviceStatus *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) wifi:%d bt:%d sle:%d",
                    name, (unsigned long)msg_type,
                    (int)m->wifi, (int)m->bluetooth, (int)m->sle);
        return;
    }
    case MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO: {
        const UiNotificationPeripheralSelfTestInfo * m =
            (const UiNotificationPeripheralSelfTestInfo *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) state:%u items:[%u,%u,%u,%u,%u,%u,%u]",
                    name, (unsigned long)msg_type, (unsigned)m->selfCheckState,
                    (unsigned)m->selfItem[0], (unsigned)m->selfItem[1],
                    (unsigned)m->selfItem[2], (unsigned)m->selfItem[3],
                    (unsigned)m->selfItem[4], (unsigned)m->selfItem[5],
                    (unsigned)m->selfItem[6]);
        return;
    }
    case MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO:
        /* 高频周期状态上报，默认静默以免刷屏淹没关键事件日志 */
        return;
    case MSG_4_NOTIFY_COMPASS_DATA: {
        const UiNotificationCompassData * m = (const UiNotificationCompassData *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) yaw:%.2f pitch:%.2f roll:%.2f",
                    name, (unsigned long)msg_type,
                    (double)m->yaw, (double)m->pitch, (double)m->roll);
        return;
    }
    case MSG_4_NOTIFY_RANGE_DATA: {
        const UiNotificationRangeData * m = (const UiNotificationRangeData *)data;
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) targets:%u hasLoc:%u firstDist:%.2f lastDist:%.2f",
                    name, (unsigned long)msg_type,
                    (unsigned)m->targetCount, (unsigned)m->hasLocation,
                    (double)m->firstDistance, (double)m->lastDistance);
        return;
    }
    default: {
        char hex_buf[192];
        format_payload_hex(payload, payload_len, 48U, hex_buf, sizeof(hex_buf));
        UI_LOG_INFO("[IPC][NTF] %s(0x%lx) payloadLen:%u payload:[%s]",
                    name, (unsigned long)msg_type, (unsigned)payload_len, hex_buf);
        return;
    }
    }
}

/* 记录入站响应（result 及负载 hex 预览；result!=0 保持 WARN 便于一眼定位失败）。 */
static void log_dispatched_response_u8(ROE_SL msg_type, const char * name,
                                       ROE_U8 result, const ROE_U8 * data, ROE_SIZE data_len)
{
    ROE_SIZE payload_len = data_len > sizeof(UiIpcMessageHeader)
                               ? (data_len - sizeof(UiIpcMessageHeader))
                               : 0U;
    const ROE_U8 * payload = data + sizeof(UiIpcMessageHeader);
    char hex_buf[192];
    format_payload_hex(payload, payload_len, 48U, hex_buf, sizeof(hex_buf));

    if(result != 0U) {
        UI_LOG_WARN("[IPC][RSP] %s(0x%lx) failed result:%u payloadLen:%u payload:[%s]",
                    name, (unsigned long)msg_type, (unsigned)result,
                    (unsigned)payload_len, hex_buf);
    } else {
        UI_LOG_INFO("[IPC][RSP] %s(0x%lx) ok result:0 payloadLen:%u payload:[%s]",
                    name, (unsigned long)msg_type,
                    (unsigned)payload_len, hex_buf);
    }
}

/* 每 tick 消费上限：IPC 风暴时保证 LVGL 渲染仍能获得时间片（公平性）。 */
#define UI_IPC_MAX_EVENTS_PER_TICK 8U

/* 回调表按值快照 + 借用 ctx；仅 UI 线程读写，注册须先于派发（启动时序保证），
 * 故无需加锁。 */
static ui_ipc_handlers_t s_handlers;
static void * s_user_ctx;
static int s_has_handlers;

void ui_ipc_register_handlers(const ui_ipc_handlers_t * handlers, void * user_ctx)
{
    if(handlers == NULL) {
        memset(&s_handlers, 0, sizeof(s_handlers));
        s_user_ctx = NULL;
        s_has_handlers = 0;
        return;
    }
    s_handlers = *handlers;
    s_user_ctx = user_ctx;
    s_has_handlers = 1;
}

/* 定长通知派发模板：强转 wire 指针直接回调；未订阅返回 SUCCESS
 * （消息已被"消费"，不算错误，与未知类型的 FAILURE 区分）。 */
#define DISPATCH_NOTIFY_FIXED(CaseEnum, WireType, CbField)                       \
    case CaseEnum:                                                               \
        log_dispatched_notification(msg_type, #CaseEnum, data, data_len);        \
        if(s_has_handlers && s_handlers.notify.CbField != NULL) {                \
            s_handlers.notify.CbField(s_user_ctx, (const WireType *)data);       \
        }                                                                        \
        return ROE_SUCCESS;

/* 定长响应派发模板：适用于 result 为 ROE_U8 的定长响应（按成员名 res->result
 * 访问，不要求紧跟 header）；result 非 0 只记 WARN 仍照常回调——失败结果
 * 交由业务层决定 UI 呈现，SDK 不吞消息。唯一例外是测距操作响应
 * （result 为有符号 ROE_S8），单独展开。 */
#define DISPATCH_RESP_U8(CaseEnum, WireType, CbField)                            \
    case CaseEnum: {                                                             \
        const WireType * res = (const WireType *)data;                           \
        log_dispatched_response_u8(msg_type, #CaseEnum, res->result,             \
                                   data, data_len);                              \
        if(s_has_handlers && s_handlers.response.CbField != NULL) {              \
            s_handlers.response.CbField(s_user_ctx, res);                        \
        }                                                                        \
        return ROE_SUCCESS;                                                      \
    }

/* 通知分发表（0x02xxxxxx）。两个变长 case 在栈上构造 DTO 后回调，
 * DTO 生命周期仅限本 case 作用域。 */
static ROE_S32 dispatch_notification(ROE_SL msg_type, const ROE_U8 * data, ROE_SIZE data_len)
{
    switch(msg_type) {
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO, UiNotificationDeviceInitConfig, on_device_init_config)
    case MSG_4_NOTIFY_RESOURCE_PATH_INFO: {
        ui_ipc_resource_paths_t paths;
        if(ui_ipc_decode_resource_paths((const UiNotificationResourcePathInfo *)data, &paths) != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][NTF] MSG_4_NOTIFY_RESOURCE_PATH_INFO(0x%lx) decode failed",
                        (unsigned long)msg_type);
            return ROE_FAILURE;
        }
        UI_LOG_INFO("[IPC][NTF] MSG_4_NOTIFY_RESOURCE_PATH_INFO(0x%lx) album:%s thumb:%s reticle:%s translate:%s",
                    (unsigned long)msg_type, paths.album, paths.thumbnail,
                    paths.reticle, paths.translate);
        UI_LOG_USER("[MEDIA][NTF] resource paths album:%s thumbnail:%s", paths.album, paths.thumbnail);
        if(s_has_handlers && s_handlers.notify.on_resource_path != NULL) {
            s_handlers.notify.on_resource_path(s_user_ctx, &paths);
        }
        return ROE_SUCCESS;
    }
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_KEY_EVENT_INFO, UiNotificationKeyEventInfo, on_key_event)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_MAIN_MENU_OPERATE, UiNotificationMainMenuOperate, on_main_menu_operate)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_DIALOG_BOX_DISP, UiNotificationDialogBoxDisplay, on_dialog_box_display)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_RETICLE_OVERALL_INFO, UiNotificationReticleOverallInfo, on_reticle_overall)
    case MSG_4_NOTIFY_RETICLE_INFO_UPDATING: {
        ui_ipc_reticle_update_t update;
        if(ui_ipc_decode_reticle_update((const UiNotificationReticleInfoUpdate *)data, &update) != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][NTF] MSG_4_NOTIFY_RETICLE_INFO_UPDATING(0x%lx) decode failed",
                        (unsigned long)msg_type);
            return ROE_FAILURE;
        }
        UI_LOG_INFO("[IPC][NTF] MSG_4_NOTIFY_RETICLE_INFO_UPDATING(0x%lx) count:%u",
                    (unsigned long)msg_type, (unsigned)update.count);
        if(s_has_handlers && s_handlers.notify.on_reticle_info_update != NULL) {
            s_handlers.notify.on_reticle_info_update(s_user_ctx, &update);
        }
        return ROE_SUCCESS;
    }
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH, UiNotificationOsdShowSwitch, on_osd_show_switch)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_MAIN_DISPLAY_STATUS, UiNotificationMainDisplayStatus, on_main_display_status)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_VIDEO_ZOOM_INFO, UiNotificationVideoZoomInfo, on_video_zoom)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_VIDEO_OUTPUT_FREEZING, UiNotificationVideoOutputFreezing, on_video_freezing)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_VIDEO_OUTPUT_MIRROR_FLIP, UiNotificationVideoOutputMirrorFlip, on_video_mirror_flip)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_VIDEO_OUTPUT_ROTATING, UiNotificationVideoOutputRotating, on_video_rotating)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_VIDEO_INPUT_DEVICE_STATUS, UiNotificationVideoInputDeviceStatus, on_video_input_device_status)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_OBSERVE_MODE, UiNotificationObserveMode, on_observe_mode)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE, UiNotificationInfraredPseudoColorMode, on_infrared_pseudo_color)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_CAPTURE_STATUS, UiNotificationCaptureStatus, on_capture_status)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_RECORD_STATUS, UiNotificationRecordStatus, on_record_status)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_MEDIA_FILE_PLAY_OPERATE, UiNotificationMediaFilePlayOperate, on_media_play_operate)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_DEVICE_ABILITY, UiNotificationDeviceAbility, on_device_ability)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_DEVICE_STATUS, UiNotificationDeviceStatus, on_device_status)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO, UiNotificationPeripheralSelfTestInfo, on_self_test)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO, UiNotificationPeripheralRealTimeInfo, on_peripheral_realtime)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO, UiNotificationPeripheralBatteryInfo, on_battery_info)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_CAMERA_MODULE_AUXILIARY_LIGHTING, UiNotificationAuxiliaryLighting, on_auxiliary_lighting)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD, UiNotificationInfraredBadPixelThreshold, on_bad_pixel_threshold)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM, UiNotificationInfraredBadPixelCount, on_bad_pixel_count)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_INFRARED_HOT_PIXEL_REPAIRED_CORRECTED_VALUE, UiNotificationInfraredHotPixelRepairCorrection, on_hot_pixel_correction)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_COMPASS_DATA, UiNotificationCompassData, on_compass_data)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_MAGNETIC_DECLINATION, UiNotificationInitialMagneticDeclination, on_magnetic_declination)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE, UiNotificationCompassCalibrationScore, on_compass_calibration_score)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_GNSS_DATA, UiNotificationGnssData, on_gnss_data)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_RANGE_FINDER_STATUS, UiNotificationRangeFinderStatus, on_range_finder_status)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_RANGE_DATA, UiNotificationRangeData, on_range_data)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_RANGE_COUNT_DOWN, UiNotificationRangeCountdown, on_range_countdown)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_PANTILT_HORIZONTAL_ANGLE, UiNotificationPanTiltHorizontalAngle, on_pantilt_h_angle)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_PANTILT_VERTICAL_ANGLE, UiNotificationPanTiltVerticalAngle, on_pantilt_v_angle)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_PANTILT_HORIZONTAL_RUNNING_STATUS, UiNotificationPanTiltHorizontalRunningStatus, on_pantilt_h_running)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_PANTILT_VERTICAL_RUNNING_STATUS, UiNotificationPanTiltVerticalRunningStatus, on_pantilt_v_running)
    DISPATCH_NOTIFY_FIXED(MSG_4_NOTIFY_PANTILT_OPERATE_INFO, UiNotificationPanTiltOperateInfo, on_pantilt_operate)
    default:
        UI_LOG_WARN("[IPC][DROP] unhandled notify type:0x%lx", (unsigned long)msg_type);
        return ROE_FAILURE;
    }
}

/* 响应分发表（0x03xxxxxx），与请求共用消息号；变长 case 同通知侧处理。 */
static ROE_S32 dispatch_response(ROE_SL msg_type, const ROE_U8 * data, ROE_SIZE data_len)
{
    switch(msg_type) {
    /* 系统 */
    DISPATCH_RESP_U8(MSG_4_REQ_RES_LOG_IN_OUT, UiResponseRegister, on_register)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_SHUTDOWN, UiResponseShutdown, on_shutdown)
    case MSG_4_REQ_RES_GET_VERSION_INFO: {
        ui_ipc_version_info_t info;
        if(ui_ipc_decode_version_info((const UiResponseGetAppVersion *)data, &info) != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][RSP] MSG_4_REQ_RES_GET_VERSION_INFO(0x%lx) decode failed",
                        (unsigned long)msg_type);
            return ROE_FAILURE;
        }
        if(info.result != 0U) {
            UI_LOG_WARN("[IPC][RSP] MSG_4_REQ_RES_GET_VERSION_INFO(0x%lx) failed result:%u version:%s",
                        (unsigned long)msg_type, (unsigned)info.result, info.version);
        } else {
            UI_LOG_INFO("[IPC][RSP] MSG_4_REQ_RES_GET_VERSION_INFO(0x%lx) ok result:0 version:%s",
                        (unsigned long)msg_type, info.version);
        }
        if(s_has_handlers && s_handlers.response.on_get_app_version != NULL) {
            s_handlers.response.on_get_app_version(s_user_ctx, &info);
        }
        return ROE_SUCCESS;
    }
    DISPATCH_RESP_U8(MSG_4_REQ_RES_SET_SYSTEM_TIME, UiResponseSetSystemTime, on_set_system_time)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_FORMAT_DISK_PARTITION, UiResponseFormatDisk, on_format_disk)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_RESTORE_FACTORY_SETTING, UiResponseRestoreFactory, on_restore_factory)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG, UiResponseSaveLanguageConfig, on_save_language_config)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_USER_COMMON_CONFIG, UiResponseGetUserCommonConfig, on_get_user_common_config)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_SET_USER_COMMON_CONFIG, UiResponseSetUserCommonConfig, on_set_user_common_config)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG, UiResponseGetUserMediaConfig, on_get_user_media_config)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG, UiResponseSetUserMediaConfig, on_set_user_media_config)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_EXIT_MENU_MODE, UiResponseExitMenu, on_exit_menu)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_EXIT_DIALOG_BOX, UiResponseExitDialogBox, on_exit_dialog_box)

    /* 分划板 */
    DISPATCH_RESP_U8(MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG, UiResponseSetReticleCommonConfig, on_set_reticle_common_config)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE, UiResponseWeaponSetReticleStyle, on_weapon_set_reticle_style)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR, UiResponseWeaponSetReticleColor, on_weapon_set_reticle_color)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA, UiResponseWeaponSetReticleBrightness, on_weapon_set_reticle_brightness)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_SAVE_CONFIG, UiResponseWeaponSaveConfig, on_weapon_save_config)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG, UiResponseWeaponMarkConfigOperate, on_weapon_mark_config_operate)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE, UiResponseWeaponSetDefaultShootDistance, on_weapon_set_default_shoot_distance)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE, UiResponseWeaponOperateShootDistance, on_weapon_operate_shoot_distance)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION, UiResponseWeaponSetShootPosition, on_weapon_set_shoot_position)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO, UiResponseWeaponSetShootZero, on_weapon_set_shoot_zero)

    /* 视频输出与输入 */
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA, UiResponseGetVideoOutputParameters, on_get_video_output_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST, UiResponseAdjustMainDisplayBrightness, on_main_display_brightness)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST, UiResponseAdjustMainDisplayContrast, on_main_display_contrast)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH, UiResponseAdjustExtendDisplaySwitch, on_extend_display_switch)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_PIP_SWITCH, UiResponseAdjustPipSwitch, on_pip_switch)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_VIDEO_ZOOM, UiResponseAdjustVideoZoom, on_video_zoom)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE, UiResponseFreezeVideoInput, on_video_freeze)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH, UiResponseAdjustRecognitionSwitch, on_recognition_switch)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA, UiResponseGetVideoInputParameters, on_get_video_input_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING, UiResponseSwitchMainObserveMode, on_main_observe_mode)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING, UiResponseSwitchPipObserveMode, on_pip_observe_mode)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA, UiResponseGetVideoInputCameraParameters, on_get_camera_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING, UiResponseAdjustDayNight, on_day_night)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST, UiResponseAdjustCameraBrightness, on_camera_brightness)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST, UiResponseAdjustCameraContrast, on_camera_contrast)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST, UiResponseAdjustCameraSaturation, on_camera_saturation)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAMERA_HUE_ADJUST, UiResponseAdjustCameraHue, on_camera_hue)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH, UiResponseAdjustFogSwitch, on_fog_switch)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST, UiResponseAdjustFogIntensity, on_fog_intensity)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST, UiResponseAdjustCameraExposure, on_camera_exposure)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA, UiResponseGetVideoInputLowLightParameters, on_get_low_light_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA, UiResponseGetVideoInputInfraredParameters, on_get_infrared_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING, UiResponseAdjustInfraredPseudoColor, on_infrared_pseudo_color)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST, UiResponseAdjustInfraredBrightness, on_infrared_brightness)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST, UiResponseAdjustInfraredContrast, on_infrared_contrast)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST, UiResponseInfraredEnhanceImage, on_infrared_enhance_image)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING, UiResponseInfraredScenarioMode, on_infrared_scenario_mode)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH, UiResponseInfraredHotspotTrackingSwitch, on_infrared_hotspot_tracking)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_VIDEO_INPUT_REMOTE_PARA, UiResponseGetVideoInputRemoteParameters, on_get_remote_video_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_AUDIO_PARA, UiResponseGetAudioParameters, on_get_audio_para)

    /* 媒体文件 */
    DISPATCH_RESP_U8(MSG_4_REQ_RES_CAPTURE_MEDIA_FILE, UiResponseCaptureMediaFile, on_capture_media)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_RECORD_MEDIA_FILE, UiResponseRecordMediaFile, on_record_media)
    case MSG_4_REQ_RES_GET_MEDIA_FILE_LIST: {
        ui_ipc_media_list_t list;
        if(ui_ipc_decode_media_list((const UiResponseGetMediaFileList *)data, &list) != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][RSP] MSG_4_REQ_RES_GET_MEDIA_FILE_LIST(0x%lx) decode failed",
                        (unsigned long)msg_type);
            return ROE_FAILURE;
        }
        UI_LOG_USER("[MEDIA][RSP] list result:%u total:%u count:%u",
                    (unsigned)list.result, (unsigned)list.total_count, (unsigned)list.count);
        if(list.result != 0U) {
            UI_LOG_WARN("[IPC][RSP] MSG_4_REQ_RES_GET_MEDIA_FILE_LIST(0x%lx) failed result:%u total:%u count:%u",
                        (unsigned long)msg_type, (unsigned)list.result,
                        (unsigned)list.total_count, (unsigned)list.count);
        } else {
            UI_LOG_INFO("[IPC][RSP] MSG_4_REQ_RES_GET_MEDIA_FILE_LIST(0x%lx) ok result:0 total:%u count:%u",
                        (unsigned long)msg_type, (unsigned)list.total_count, (unsigned)list.count);
        }
        if(s_has_handlers && s_handlers.response.on_get_media_list != NULL) {
            s_handlers.response.on_get_media_list(s_user_ctx, &list);
        }
        return ROE_SUCCESS;
    }
    DISPATCH_RESP_U8(MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST, UiResponseExitPlaybackList, on_exit_playback_list)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_DEL_MEDIA_FILE, UiResponseDeleteMediaFile, on_delete_media)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_PLAY_MEDIA_FILE, UiResponsePlayMediaFile, on_play_media)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE, UiResponsePlayAdjacentMediaFile, on_play_adjacent_media)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY, UiResponseStopMediaFilePlay, on_stop_media_play)

    /* 外设与网络/红外/罗盘/GNSS/测距/云台 */
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_USB_PARA, UiResponseGetPeripheralUsbParameters, on_get_usb_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_NETWORK_PARA, UiResponseGetPeripheralNetworkParameters, on_get_network_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_WIFI_SWITCH, UiResponseAdjustWifiSwitch, on_wifi_switch)
    case MSG_4_REQ_RES_GET_WIFI_INFO: {
        ui_ipc_wifi_info_t info;
        if(ui_ipc_decode_wifi_info((const UiResponseGetWifiInfo *)data, &info) != ROE_SUCCESS) {
            UI_LOG_WARN("[IPC][RSP] MSG_4_REQ_RES_GET_WIFI_INFO(0x%lx) decode failed",
                        (unsigned long)msg_type);
            return ROE_FAILURE;
        }
        if(info.result != 0U) {
            UI_LOG_WARN("[IPC][RSP] MSG_4_REQ_RES_GET_WIFI_INFO(0x%lx) failed result:%u",
                        (unsigned long)msg_type, (unsigned)info.result);
        } else {
            UI_LOG_INFO("[IPC][RSP] MSG_4_REQ_RES_GET_WIFI_INFO(0x%lx) ok result:0 ssid:%s url:%s",
                        (unsigned long)msg_type, info.ssid, info.video_url);
        }
        if(s_has_handlers && s_handlers.response.on_get_wifi_info != NULL) {
            s_handlers.response.on_get_wifi_info(s_user_ctx, &info);
        }
        return ROE_SUCCESS;
    }
    DISPATCH_RESP_U8(MSG_4_REQ_RES_BLUETOOTH_SWITCH, UiResponseAdjustBluetoothSwitch, on_bluetooth_switch)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_STAR_FLASH_SWITCH, UiResponseAdjustStarFlashSwitch, on_star_flash_switch)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_CAMERA_MODULE_PARA, UiResponseGetPeripheralCameraModuleParameters, on_get_camera_module_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA, UiResponseGetPeripheralLowLightModuleParameters, on_get_low_light_module_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA, UiResponseGetPeripheralInfraredModuleParameters, on_get_infrared_module_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL, UiResponseInfraredManualRemoveBadPixel, on_infrared_manual_remove_bad_pixel)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD, UiResponseInfraredSetBadPixelThreshold, on_infrared_set_bad_pixel_threshold)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE, UiResponseInfraredBadPixelOperate, on_infrared_bad_pixel_operate)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE, UiResponseInfraredHotPixelRepair, on_infrared_hot_pixel_repair)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_INFRARED_SD_NUC, UiResponseInfraredSdNuc, on_infrared_sd_nuc)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_REMOTE_VIDEO_MODULE_PARA, UiResponseGetPeripheralRemoteVideoModuleParameters, on_get_remote_module_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA, UiResponseGetPeripheralCompassParameters, on_get_compass_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_COMPASS_SWITCH, UiResponseAdjustCompassSwitch, on_compass_switch)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION, UiResponseSetCompassDeclination, on_set_compass_declination)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_COMPASS_SAVE_CONFIG, UiResponseSaveCompassConfig, on_save_compass_config)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_COMPASS_START_CALIBRATION, UiResponseStartCompassCalibration, on_start_compass_calibration)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION, UiResponseStopCompassCalibration, on_stop_compass_calibration)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_GNSS_PARA, UiResponseGetPeripheralGnssParameters, on_get_gnss_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GNSS_SWITCH, UiResponseAdjustGnssSwitch, on_gnss_switch)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING, UiResponseAdjustGnssSystem, on_gnss_system)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING, UiResponseAdjustCoordinateSystem, on_coordinate_system)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_RANGE_FINDER_PARA, UiResponseGetPeripheralRangeFinderParameters, on_get_range_finder_para)
    case MSG_4_REQ_RES_RANGE_FINDER_OPERATE: {
        const UiResponseRangeFinderOperate * res = (const UiResponseRangeFinderOperate *)data;
        if(res->result != 0) {
            /* 修正有符号 ROE_S8 日志格式（0成功 -1未开 -2正在测距 -3失败） */
            UI_LOG_WARN("[IPC][RSP] MSG_4_REQ_RES_RANGE_FINDER_OPERATE(0x%lx) failed result:%d",
                        (unsigned long)msg_type, (int)res->result);
        } else {
            UI_LOG_INFO("[IPC][RSP] MSG_4_REQ_RES_RANGE_FINDER_OPERATE(0x%lx) ok result:0",
                        (unsigned long)msg_type);
        }
        if(s_has_handlers && s_handlers.response.on_range_finder_operate != NULL) {
            s_handlers.response.on_range_finder_operate(s_user_ctx, res);
        }
        return ROE_SUCCESS;
    }
    DISPATCH_RESP_U8(MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST, UiResponseAdjustRangeFrequency, on_range_frequency)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST, UiResponseAdjustRangeDuration, on_range_duration)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA, UiResponseGetPeripheralPanTiltParameters, on_get_pantilt_para)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_PANTILT_MOVING_CONTROL, UiResponsePanTiltMoveControl, on_pantilt_move_control)
    DISPATCH_RESP_U8(MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST, UiResponsePanTiltSpeedControl, on_pantilt_speed_control)
    default:
        UI_LOG_WARN("[IPC][DROP] unhandled response type:0x%lx", (unsigned long)msg_type);
        return ROE_FAILURE;
    }
}

/* 单帧入口：校验失败即丢弃（只记日志，不向固件回错误）。
 * ">= MSG_4_REQ_RES_INIT" 即 0x03 前缀判响应，其余为通知。 */
ROE_S32 ui_ipc_dispatch_frame(ROE_SL msg_type,
                              const UiIpcRawData * raw_data,
                              ROE_SIZE received_bytes)
{
    if(ui_ipc_validate_message(msg_type, raw_data, received_bytes) != ROE_SUCCESS) {
        UI_LOG_WARN("[IPC][DROP] invalid frame type:0x%lx bytes:%u",
                    (unsigned long)msg_type, (unsigned)received_bytes);
        return ROE_FAILURE;
    }

    ROE_SIZE data_len = received_bytes - sizeof(raw_data->dataLength);
    if(msg_type >= MSG_4_REQ_RES_INIT) {
        return dispatch_response(msg_type, raw_data->data, data_len);
    }
    return dispatch_notification(msg_type, raw_data->data, data_len);
}

/* UI 主循环每 tick 调用：非阻塞 pop（空队列立即结束），限批消费。
 * event 为栈上值副本，dispatch 期间 rx 线程可继续复用队列槽位。
 * 单帧失败不影响后续帧（返回 FAILURE 只丢弃该帧）。 */
ROE_SIZE ui_ipc_process_pending_events(void)
{
    ui_ipc_event_t event;
    ROE_SIZE processed = 0U;

    while(processed < UI_IPC_MAX_EVENTS_PER_TICK && ui_ipc_event_queue_pop(&event) == ROE_SUCCESS) {
        (void)ui_ipc_dispatch_frame(event.msg_type, &event.raw_data, event.received_bytes);
        processed++;
    }
    return processed;
}

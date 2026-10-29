#include "notification_handler.h"
#include "notification_types.h"
#include "ui/ipc/product_port.h"
#include "request_sender.h"
#include "ui/core/types.h"
#include "ui/core/app_state.h"
#include "lvgl/lvgl.h"

#include <string.h>

ROE_S32 UiIpcHandleNotificationInitialMagneticDeclination(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;

    const UiNotificationInitialMagneticDeclination * notification =
        (const UiNotificationInitialMagneticDeclination *)msgData;
    app_magnetic_t * magnetic = &g_app.mag_state;
    magnetic->value_deg = notification->magneticDeclination;
    float abs_value = (magnetic->value_deg < 0.0f) ? -magnetic->value_deg : magnetic->value_deg;
    magnetic->sign = (magnetic->value_deg < 0.0f) ? '-' : '+';
    magnetic->deg_hundreds = (int)(abs_value / 100.0f) % 10;
    magnetic->deg_tens = (int)(abs_value / 10.0f) % 10;
    magnetic->deg_ones = (int)abs_value % 10;
    magnetic->frac_tenths = (int)(abs_value * 10.0f) % 10;
    magnetic->frac_hundredths = (int)(abs_value * 100.0f) % 10;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_INITIAL_DECLINATION, magnetic);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationObserveMode(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    /* 观察模式不写入 g_app.video.mode：那个字段是伪彩索引（0..7），
     * 与观察模式不是一回事，写错会让菜单可见性判断错乱。只转发。 */
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_OBSERVE_MODE,
                             (const UiNotificationObserveMode *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPeripheralSelfTestInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_SELF_TEST,
                             (const UiNotificationPeripheralSelfTestInfo *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationCompassData(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_COMPASS,
                             (const UiNotificationCompassData *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationGnssData(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    /* 协议文档 §3.7.6.1：质量、卫星数、高斯带号、X、Y、经度、纬度、海拔。 */
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_GNSS,
                             (const UiNotificationGnssData *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPeripheralRealTimeInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_PERIPHERAL_REALTIME,
                             (const UiNotificationPeripheralRealTimeInfo *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationCompassCalibrationScore(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_CALIBRATION_SCORE,
                             (const UiNotificationCompassCalibrationScore *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDialogBoxDisplay(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_action_t action = ui_ipc_product_port_emit(
        UI_IPC_PRODUCT_EVENT_DIALOG_DISPLAY, (const UiNotificationDialogBoxDisplay *)msgData);
    if(action == UI_IPC_PRODUCT_ACTION_SEND_EXIT_DIALOG) {
        UiIpcSendExitDialogBoxRequest(global_parameters.send_msg_queue_id);
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationMainMenuOperate(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_MAIN_MENU_OPERATE,
                             (const UiNotificationMainMenuOperate *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationKeyEventInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_KEY_EVENT,
                             (const UiNotificationKeyEventInfo *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationResourcePathInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationResourcePathInfo * notification = (const UiNotificationResourcePathInfo *)msgData;
    const ROE_U8 * data = notification->pathData;
    char * destinations[] = {g_app.resources.album,
                             g_app.resources.thumbnail,
                             g_app.resources.reticle,
                             g_app.resources.translate};
    const size_t capacities[] = {sizeof(g_app.resources.album),
                                 sizeof(g_app.resources.thumbnail),
                                 sizeof(g_app.resources.reticle),
                                 sizeof(g_app.resources.translate)};

    for(size_t i = 0; i < 4; i++) {
        ROE_U8 path_len = *data++;
        size_t copy_len = path_len;
        if(copy_len >= capacities[i]) copy_len = capacities[i] - 1U;
        memcpy(destinations[i], data, copy_len);
        destinations[i][copy_len] = '\0';
        data += path_len;
    }
    LV_LOG_USER("[MEDIA][NTF] resource paths album:%s thumbnail:%s",
                g_app.resources.album, g_app.resources.thumbnail);
    /* 迁入产品用它设置播放列表的媒体目录与缩略图目录。 */
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RESOURCE_PATH, &g_app.resources);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationReticleOverallInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RETICLE_OVERALL,
                             (const UiNotificationReticleOverallInfo *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPanTiltHorizontalAngle(ROE_U8 * msgData)
{
    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 UiIpcHandleNotificationPanTiltVerticalAngle(ROE_U8 * msgData)
{
    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 UiIpcHandleNotificationPanTiltHorizontalRunningStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_PANTILT_H_RUNNING,
                             (const UiNotificationPanTiltHorizontalRunningStatus *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPanTiltVerticalRunningStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_PANTILT_V_RUNNING,
                             (const UiNotificationPanTiltVerticalRunningStatus *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDeviceAbility(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    /* 18 个 U8 的设备能力清单，迁入产品据此动态创建菜单图标。 */
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_DEVICE_ABILITY,
                             (const UiNotificationDeviceAbility *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredBadPixelThreshold(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationInfraredBadPixelThreshold * threshold =
        (const UiNotificationInfraredBadPixelThreshold *)msgData;
    g_app.bad_point.threshold = threshold->defaultValue;
    g_app.bad_point.threshold_max = threshold->maxValue;
    g_app.bad_point.threshold_min = threshold->minValue;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_BAD_PIXEL_THRESHOLD, threshold);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredBadPixelCount(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationInfraredBadPixelCount * count = (const UiNotificationInfraredBadPixelCount *)msgData;
    g_app.bad_point.bpnum = count->badPixelCount;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_BAD_PIXEL_COUNT, count);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDeviceInitConfig(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationDeviceInitConfig * config = (const UiNotificationDeviceInitConfig *)msgData;
    /* 语言索引只影响共享菜单层（zk1756/bs7535，3 种语言），越界时记默认值就够了，
     * 不要把整条通知丢掉：payload 里还有卫星系统和目标识别开关，产品侧要靠它们。
     * RG26C 自带 4 种语言（中文/英文/俄文/阿拉伯文），主控下发 language=3 是合法值。 */
    if(config->language < (ROE_U8)g_app.ui.language_item.count) {
        g_app.ui.language_item.index = config->language;
    }
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_DEVICE_INIT_CONFIG,
                             (const UiNotificationDeviceInitConfig *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPeripheralBatteryInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_BATTERY_INFO,
                             (const UiNotificationPeripheralBatteryInfo *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPanTiltOperateInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_PANTILT_OPERATE,
                             (const UiNotificationPanTiltOperateInfo *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationMainDisplayStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_MAIN_DISPLAY_STATUS,
                             (const UiNotificationMainDisplayStatus *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredHotPixelRepairCorrection(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_HOT_PIXEL_CORRECTION,
                             (const UiNotificationInfraredHotPixelRepairCorrection *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationReticleInfoUpdate(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationReticleInfoUpdate * update = (const UiNotificationReticleInfoUpdate *)msgData;
    ROE_S8 count = update->reticleCount;
    const ROE_U8 * data = update->reticleData;
    if(count < 0) return ROE_FAILURE;
    if(count > UI_MAX_DIVIDING_PLATES_NUM) count = UI_MAX_DIVIDING_PLATES_NUM;

    for(ROE_S8 i = 0; i < count; i++) {
        const UiReticleEntry * entry = (const UiReticleEntry *)data;
        data += sizeof(UiReticleEntry) + entry->nameLength;
        if(entry->state == -1) continue;
        if(entry->state != 0 && entry->state != 1) continue;
        g_app.reticle_state[i] = (ROE_U8)entry->state;
        if(g_app.play_page_flag != 0) continue;

        ui_ipc_reticle_entry_view_t view = {0};
        view.item_index = (ROE_U8)i;
        view.state = entry->state;
        view.display_x = entry->displayX;
        view.display_y = entry->displayY;
        view.cutting_x = entry->cuttingX;
        view.cutting_y = entry->cuttingY;
        view.cutting_width = entry->cuttingWidth;
        view.cutting_height = entry->cuttingHeight;
        size_t name_len = entry->nameLength;
        if(name_len >= sizeof(view.name)) name_len = sizeof(view.name) - 1U;
        memcpy(view.name, entry->name, name_len);
        view.name[name_len] = '\0';
        ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RETICLE_ENTRY_UPDATE, &view);
    }
    return ROE_SUCCESS;
}

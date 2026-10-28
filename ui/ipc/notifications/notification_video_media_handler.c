#include "notification_handler.h"
#include "notification_types.h"
#include "ui/ipc/product_port.h"
#include "ui/core/app_state.h"

ROE_S32 UiIpcHandleNotificationRangeData(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationRangeData * data = (UiNotificationRangeData *)msgData;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RANGE_DATA, data);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationRangeCountdown(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RANGE_COUNTDOWN,
                             (const UiNotificationRangeCountdown *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationCaptureStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_CAPTURE_STATUS,
                             (const UiNotificationCaptureStatus *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationRecordStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RECORD_STATUS,
                             (const UiNotificationRecordStatus *)msgData);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationVideoZoomInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationVideoZoomInfo * zoom = (const UiNotificationVideoZoomInfo *)msgData;
    g_app.video.zoom.zoomValue = zoom->zoomValue;
    g_app.video.zoom.precision = zoom->precision;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_VIDEO_ZOOM, zoom);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationRangeFinderStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationRangeFinderStatus * status = (const UiNotificationRangeFinderStatus *)msgData;
    if(status->state == 0) g_app.video.rangefinder_on = 0; /* OFF */
    else if(status->state == 1) g_app.video.rangefinder_on = 1; /* ON */
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_RANGEFINDER_STATUS, status);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationVideoInputDeviceStatus(ROE_U8 * msgData)
{
    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 UiIpcHandleNotificationAuxiliaryLighting(ROE_U8 * msgData)
{
    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 UiIpcHandleNotificationVideoOutputFreezing(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationVideoOutputFreezing * freeze = (const UiNotificationVideoOutputFreezing *)msgData;
    g_app.video.freeze_on = freeze->state;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_VIDEO_FREEZING, freeze);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationVideoOutputMirrorFlip(ROE_U8 * msgData)
{
    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 UiIpcHandleNotificationVideoOutputRotating(ROE_U8 * msgData)
{
    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 UiIpcHandleNotificationMediaFilePlayOperate(ROE_U8 * msgData)
{
    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 UiIpcHandleNotificationOsdShowSwitch(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationOsdShowSwitch * osd = (const UiNotificationOsdShowSwitch *)msgData;
    g_app.video.osd.all = osd->all;
    g_app.video.osd.datetime = osd->datetime;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_OSD_SWITCH, osd);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDeviceStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationDeviceStatus * status = (const UiNotificationDeviceStatus *)msgData;
    if(status->bluetooth == -1 || status->bluetooth == 0 || status->bluetooth == 1) {
        if(status->bluetooth != -1) g_app.video.device_switch.bluetooth = status->bluetooth;
    }
    if(status->wifi == -1 || status->wifi == 0 || status->wifi == 1) {
        if(status->wifi != -1) g_app.video.device_switch.wifi = status->wifi;
    }
    if(status->sle == -1 || status->sle == 0 || status->sle == 1) {
        if(status->sle != -1) g_app.video.device_switch.sle = status->sle;
    }
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_DEVICE_STATUS, status);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredPseudoColorMode(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    const UiNotificationInfraredPseudoColorMode * mode = (const UiNotificationInfraredPseudoColorMode *)msgData;
    g_app.video.mode = mode->mode;
    ui_ipc_product_port_emit(UI_IPC_PRODUCT_EVENT_PSEUDO_COLOR, mode);
    return ROE_SUCCESS;
}

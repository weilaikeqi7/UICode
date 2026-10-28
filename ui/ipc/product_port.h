#ifndef UI_IPC_PRODUCT_PORT_H
#define UI_IPC_PRODUCT_PORT_H

#include "ui/core/roe_types.h"
#include "ui/ipc/protocol/notification_types.h"
#include "ui/ipc/protocol/response_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    ROE_U8 item_index;
    ROE_S8 state;
    ROE_S16 display_x;
    ROE_S16 display_y;
    ROE_S16 cutting_x;
    ROE_S16 cutting_y;
    ROE_U16 cutting_width;
    ROE_U16 cutting_height;
    char name[256];
} ui_ipc_reticle_entry_view_t;

typedef struct {
    char ssid[256];
    char password[256];
    char video_url[256];
} ui_ipc_wifi_info_t;

typedef enum {
    UI_IPC_PRODUCT_EVENT_INITIAL_DECLINATION,
    UI_IPC_PRODUCT_EVENT_SELF_TEST,
    UI_IPC_PRODUCT_EVENT_COMPASS,
    UI_IPC_PRODUCT_EVENT_PERIPHERAL_REALTIME,
    UI_IPC_PRODUCT_EVENT_DIALOG_DISPLAY,
    UI_IPC_PRODUCT_EVENT_MAIN_MENU_OPERATE,
    UI_IPC_PRODUCT_EVENT_KEY_EVENT,
    UI_IPC_PRODUCT_EVENT_RETICLE_OVERALL,
    UI_IPC_PRODUCT_EVENT_BAD_PIXEL_THRESHOLD,
    UI_IPC_PRODUCT_EVENT_BAD_PIXEL_COUNT,
    UI_IPC_PRODUCT_EVENT_HOT_PIXEL_CORRECTION,
    UI_IPC_PRODUCT_EVENT_RETICLE_INFO_UPDATE,
    UI_IPC_PRODUCT_EVENT_RETICLE_ENTRY_UPDATE,
    UI_IPC_PRODUCT_EVENT_RANGE_DATA,
    UI_IPC_PRODUCT_EVENT_CAPTURE_STATUS,
    UI_IPC_PRODUCT_EVENT_RECORD_STATUS,
    UI_IPC_PRODUCT_EVENT_VIDEO_ZOOM,
    UI_IPC_PRODUCT_EVENT_RANGEFINDER_STATUS,
    UI_IPC_PRODUCT_EVENT_VIDEO_FREEZING,
    UI_IPC_PRODUCT_EVENT_OSD_SWITCH,
    UI_IPC_PRODUCT_EVENT_DEVICE_STATUS,
    UI_IPC_PRODUCT_EVENT_PSEUDO_COLOR,
    UI_IPC_PRODUCT_EVENT_WIFI_INFO,
    UI_IPC_PRODUCT_EVENT_APP_VERSION,
    UI_IPC_PRODUCT_EVENT_USER_COMMON_CONFIG,
    UI_IPC_PRODUCT_EVENT_USER_MEDIA_CONFIG,
    /* 以下为增量补齐：原先这些通知的 handler 只是空实现，
     * 只返回成功、既不解析也不广播，导致迁入产品无法通过端口拿到数据。
     * 追加在末尾，不影响已有枚举值。 */
    UI_IPC_PRODUCT_EVENT_OBSERVE_MODE,
    UI_IPC_PRODUCT_EVENT_RANGE_COUNTDOWN,
    UI_IPC_PRODUCT_EVENT_RESOURCE_PATH,
    UI_IPC_PRODUCT_EVENT_CALIBRATION_SCORE,
    UI_IPC_PRODUCT_EVENT_PANTILT_OPERATE,
    UI_IPC_PRODUCT_EVENT_PANTILT_H_RUNNING,
    UI_IPC_PRODUCT_EVENT_PANTILT_V_RUNNING,
    UI_IPC_PRODUCT_EVENT_MAIN_DISPLAY_STATUS,
    UI_IPC_PRODUCT_EVENT_BATTERY_INFO,
    UI_IPC_PRODUCT_EVENT_DEVICE_INIT_CONFIG,
    /* 命令类响应：载荷是对应 UiResponseXxx，含 result 字段。 */
    UI_IPC_PRODUCT_EVENT_RESET_RESULT,
    UI_IPC_PRODUCT_EVENT_FORMAT_RESULT,
    UI_IPC_PRODUCT_EVENT_WIFI_SWITCH_RESULT,
    UI_IPC_PRODUCT_EVENT_RANGE_FINDER_OPERATE,
    UI_IPC_PRODUCT_EVENT_DEVICE_ABILITY,
    UI_IPC_PRODUCT_EVENT_PSEUDOCOLOR_RESULT,
    UI_IPC_PRODUCT_EVENT_GNSS,
} ui_ipc_product_event_t;

typedef enum {
    UI_IPC_PRODUCT_ACTION_NONE = 0,
    UI_IPC_PRODUCT_ACTION_SEND_EXIT_DIALOG = 1,
} ui_ipc_product_action_t;

/* Payload is borrowed for this synchronous call; its type is documented at each emit call. */
typedef ui_ipc_product_action_t (*ui_ipc_product_event_cb_t)(ui_ipc_product_event_t event,
                                                               const void * payload);

void ui_ipc_product_port_register(ui_ipc_product_event_cb_t callback);
ui_ipc_product_action_t ui_ipc_product_port_emit(ui_ipc_product_event_t event, const void * payload);

#ifdef __cplusplus
}
#endif

#endif

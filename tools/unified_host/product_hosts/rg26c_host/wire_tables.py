"""rg26c 主机侧线格式表 —— 由 tools/gen_wire_tables.py 生成，禁止手改。

来源：ui/ipc/protocol/protocol.h、ui/ipc/protocol/wire_*.h、
      ui/ipc/client/request_list.h
"""

MSG = {
    "MSG_4_NOTIFY_INIT": 0x02000000,
    "MSG_4_NOTIFY_SYSTEM_OFFSET": 0x02010000,
    "MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO": 0x02010000,
    "MSG_4_NOTIFY_RESOURCE_PATH_INFO": 0x02010001,
    "MSG_4_NOTIFY_KEY_EVENT_INFO": 0x02010002,
    "MSG_4_NOTIFY_MAIN_MENU_OPERATE": 0x02010003,
    "MSG_4_NOTIFY_DIALOG_BOX_DISP": 0x02010004,
    "MSG_4_NOTIFY_SYSTEM_BUTT": 0x02010005,
    "MSG_4_NOTIFY_RETICLE_OFFSET": 0x02020000,
    "MSG_4_NOTIFY_RETICLE_OVERALL_INFO": 0x02020000,
    "MSG_4_NOTIFY_RETICLE_INFO_UPDATING": 0x02020001,
    "MSG_4_NOTIFY_RETICLE_BUTT": 0x02020002,
    "MSG_4_NOTIFY_VIDEO_OUTPUT_OFFSET": 0x02030000,
    "MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH": 0x02030000,
    "MSG_4_NOTIFY_MAIN_DISPLAY_STATUS": 0x02030001,
    "MSG_4_NOTIFY_VIDEO_ZOOM_INFO": 0x02030002,
    "MSG_4_NOTIFY_VIDEO_OUTPUT_FREEZING": 0x02030003,
    "MSG_4_NOTIFY_VIDEO_OUTPUT_MIRROR_FLIP": 0x02030004,
    "MSG_4_NOTIFY_VIDEO_OUTPUT_ROTATING": 0x02030005,
    "MSG_4_NOTIFY_VIDEO_OUTPUT_BUTT": 0x02030006,
    "MSG_4_NOTIFY_VIDEO_INPUT_OFFSET": 0x02040000,
    "MSG_4_NOTIFY_VIDEO_INPUT_DEVICE_STATUS": 0x02040000,
    "MSG_4_NOTIFY_OBSERVE_MODE": 0x02040001,
    "MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE": 0x02040002,
    "MSG_4_NOTIFY_VIDEO_INPUT_BUTT": 0x02040003,
    "MSG_4_NOTIFY_AUDIO_OFFSET": 0x02050000,
    "MSG_4_NOTIFY_AUDIO_BUTT": 0x02050001,
    "MSG_4_NOTIFY_MEDIA_FILE_OFFSET": 0x02060000,
    "MSG_4_NOTIFY_CAPTURE_STATUS": 0x02060000,
    "MSG_4_NOTIFY_RECORD_STATUS": 0x02060001,
    "MSG_4_NOTIFY_MEDIA_FILE_PLAY_OPERATE": 0x02060002,
    "MSG_4_NOTIFY_MEDIA_FILE_BUTT": 0x02060003,
    "MSG_4_NOTIFY_PERIPHERAL_OFFSET": 0x02070000,
    "MSG_4_NOTIFY_PERIPHERAL_GENERAL_OFFSET": 0x02070000,
    "MSG_4_NOTIFY_DEVICE_ABILITY": 0x02070000,
    "MSG_4_NOTIFY_DEVICE_STATUS": 0x02070001,
    "MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO": 0x02070002,
    "MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO": 0x02070003,
    "MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO": 0x02070004,
    "MSG_4_NOTIFY_PERIPHERAL_GENERAL_BUTT": 0x02070005,
    "MSG_4_NOTIFY_PERIPHERAL_NETWORK_OFFSET": 0x02070100,
    "MSG_4_NOTIFY_PERIPHERAL_NETWORK_BUTT": 0x02070101,
    "MSG_4_NOTIFY_PERIPHERAL_CAMERA_MODULE_OFFSET": 0x02080100,
    "MSG_4_NOTIFY_CAMERA_MODULE_AUXILIARY_LIGHTING": 0x02080100,
    "MSG_4_NOTIFY_PERIPHERAL_CAMERA_MODULE_BUTT": 0x02080101,
    "MSG_4_NOTIFY_PERIPHERAL_INFRARED_MODULE_OFFSET": 0x02080200,
    "MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD": 0x02080200,
    "MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM": 0x02080201,
    "MSG_4_NOTIFY_INFRARED_HOT_PIXEL_REPAIRED_CORRECTED_VALUE": 0x02080202,
    "MSG_4_NOTIFY_PERIPHERAL_INFRARED_MODULE_BUTT": 0x02080203,
    "MSG_4_NOTIFY_PERIPHERAL_COMPASS_OFFSET": 0x02090100,
    "MSG_4_NOTIFY_COMPASS_DATA": 0x02090100,
    "MSG_4_NOTIFY_MAGNETIC_DECLINATION": 0x02090101,
    "MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE": 0x02090102,
    "MSG_4_NOTIFY_PERIPHERAL_COMPASS_BUTT": 0x02090103,
    "MSG_4_NOTIFY_PERIPHERAL_GNSS_OFFSET": 0x02090200,
    "MSG_4_NOTIFY_GNSS_DATA": 0x02090200,
    "MSG_4_NOTIFY_PERIPHERAL_GNSS_BUTT": 0x02090201,
    "MSG_4_NOTIFY_PERIPHERAL_RANGE_FINDER_OFFSET": 0x02090300,
    "MSG_4_NOTIFY_RANGE_FINDER_STATUS": 0x02090300,
    "MSG_4_NOTIFY_RANGE_DATA": 0x02090301,
    "MSG_4_NOTIFY_RANGE_COUNT_DOWN": 0x02090302,
    "MSG_4_NOTIFY_PERIPHERAL_RANGE_FINDER_BUTT": 0x02090303,
    "MSG_4_NOTIFY_PERIPHERAL_PANTILT_OFFSET": 0x02090400,
    "MSG_4_NOTIFY_PANTILT_HORIZONTAL_ANGLE": 0x02090400,
    "MSG_4_NOTIFY_PANTILT_VERTICAL_ANGLE": 0x02090401,
    "MSG_4_NOTIFY_PANTILT_HORIZONTAL_RUNNING_STATUS": 0x02090402,
    "MSG_4_NOTIFY_PANTILT_VERTICAL_RUNNING_STATUS": 0x02090403,
    "MSG_4_NOTIFY_PANTILT_OPERATE_INFO": 0x02090404,
    "MSG_4_NOTIFY_PERIPHERAL_PANTILT_BUTT": 0x02090405,
    "MSG_4_REQ_RES_INIT": 0x03000000,
    "MSG_4_REQ_RES_SYSTEM_OFFSET": 0x03010000,
    "MSG_4_REQ_RES_SYSTEM_GENERAL_OFFSET": 0x03010000,
    "MSG_4_REQ_RES_LOG_IN_OUT": 0x03010000,
    "MSG_4_REQ_RES_SHUTDOWN": 0x03010001,
    "MSG_4_REQ_RES_GET_VERSION_INFO": 0x03010002,
    "MSG_4_REQ_RES_SET_SYSTEM_TIME": 0x03010003,
    "MSG_4_REQ_RES_FORMAT_DISK_PARTITION": 0x03010004,
    "MSG_4_REQ_RES_SYSTEM_GENERAL_BUTT": 0x03010005,
    "MSG_4_REQ_RES_SYSTEM_CONFIG_OFFSET": 0x03010100,
    "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING": 0x03010100,
    "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG": 0x03010101,
    "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG": 0x03010102,
    "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG": 0x03010103,
    "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG": 0x03010104,
    "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG": 0x03010105,
    "MSG_4_REQ_RES_SYSTEM_CONFIG_BUTT": 0x03010106,
    "MSG_4_REQ_RES_SYSTEM_USER_INTERFACE_OFFSET": 0x03010200,
    "MSG_4_REQ_RES_EXIT_MENU_MODE": 0x03010200,
    "MSG_4_REQ_RES_EXIT_DIALOG_BOX": 0x03010201,
    "MSG_4_REQ_RES_SYSTEM_USER_INTERFACE_BUTT": 0x03010202,
    "MSG_4_REQ_RES_RETICLE_OFFSET": 0x03020000,
    "MSG_4_REQ_RES_RETICLE_GENERAL_OFFSET": 0x03020000,
    "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG": 0x03020000,
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE": 0x03020001,
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR": 0x03020002,
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA": 0x03020003,
    "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG": 0x03020004,
    "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG": 0x03020005,
    "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE": 0x03020006,
    "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE": 0x03020007,
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION": 0x03020008,
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO": 0x03020009,
    "MSG_4_REQ_RES_RETICLE_GENERAL_BUTT": 0x0302000a,
    "MSG_4_REQ_RES_VIDEO_OUTPUT_OFFSET": 0x03030000,
    "MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA": 0x03030000,
    "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST": 0x03030001,
    "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST": 0x03030002,
    "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH": 0x03030003,
    "MSG_4_REQ_RES_PIP_SWITCH": 0x03030004,
    "MSG_4_REQ_RES_VIDEO_ZOOM": 0x03030005,
    "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE": 0x03030006,
    "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH": 0x03030007,
    "MSG_4_REQ_RES_VIDEO_OUTPUT_BUTT": 0x03030008,
    "MSG_4_REQ_RES_VIDEO_INPUT_OFFSET": 0x03040000,
    "MSG_4_REQ_RES_VIDEO_INPUT_GENERAL_OFFSET": 0x03040000,
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA": 0x03040000,
    "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING": 0x03040001,
    "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING": 0x03040002,
    "MSG_4_REQ_RES_VIDEO_INPUT_GENERAL_BUTT": 0x03040003,
    "MSG_4_REQ_RES_VIDEO_INPUT_CAMERA_OFFSET": 0x03040100,
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA": 0x03040100,
    "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING": 0x03040101,
    "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST": 0x03040102,
    "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST": 0x03040103,
    "MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST": 0x03040104,
    "MSG_4_REQ_RES_CAMERA_HUE_ADJUST": 0x03040105,
    "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH": 0x03040106,
    "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST": 0x03040107,
    "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST": 0x03040108,
    "MSG_4_REQ_RES_VIDEO_INPUT_CAMERA_BUTT": 0x03040109,
    "MSG_4_REQ_RES_VIDEO_INPUT_LOW_LIGHT_OFFSET": 0x03040200,
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA": 0x03040200,
    "MSG_4_REQ_RES_VIDEO_INPUT_LOW_LIGHT_BUTT": 0x03040201,
    "MSG_4_REQ_RES_VIDEO_INPUT_INFRARED_OFFSET": 0x03040300,
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA": 0x03040300,
    "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING": 0x03040301,
    "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST": 0x03040302,
    "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST": 0x03040303,
    "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST": 0x03040304,
    "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING": 0x03040305,
    "MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH": 0x03040306,
    "MSG_4_REQ_RES_VIDEO_INPUT_INFRARED_BUTT": 0x03040307,
    "MSG_4_REQ_RES_VIDEO_INPUT_REMOTE_OFFSET": 0x03040400,
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_REMOTE_PARA": 0x03040400,
    "MSG_4_REQ_RES_VIDEO_INPUT_REMOTE_BUTT": 0x03040401,
    "MSG_4_REQ_RES_AUDIO_OFFSET": 0x03050000,
    "MSG_4_REQ_RES_AUDIO_GENERAL_OFFSET": 0x03050000,
    "MSG_4_REQ_RES_GET_AUDIO_PARA": 0x03050000,
    "MSG_4_REQ_RES_AUDIO_BUTT": 0x03050001,
    "MSG_4_REQ_RES_MEDIA_FILE_OFFSET": 0x03060000,
    "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE": 0x03060000,
    "MSG_4_REQ_RES_RECORD_MEDIA_FILE": 0x03060001,
    "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST": 0x03060002,
    "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST": 0x03060003,
    "MSG_4_REQ_RES_DEL_MEDIA_FILE": 0x03060004,
    "MSG_4_REQ_RES_PLAY_MEDIA_FILE": 0x03060005,
    "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE": 0x03060006,
    "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY": 0x03060007,
    "MSG_4_REQ_RES_MEDIA_FILE_BUTT": 0x03060008,
    "MSG_4_REQ_RES_PERIPHERAL_OFFSET": 0x03070000,
    "MSG_4_REQ_RES_PERIPHERAL_USB_OFFSET": 0x03070100,
    "MSG_4_REQ_RES_GET_PERIPHERAL_USB_PARA": 0x03070100,
    "MSG_4_REQ_RES_PERIPHERAL_USB_BUTT": 0x03070101,
    "MSG_4_REQ_RES_PERIPHERAL_NETWORK_OFFSET": 0x03070200,
    "MSG_4_REQ_RES_GET_PERIPHERAL_NETWORK_PARA": 0x03070200,
    "MSG_4_REQ_RES_WIFI_SWITCH": 0x03070201,
    "MSG_4_REQ_RES_GET_WIFI_INFO": 0x03070202,
    "MSG_4_REQ_RES_BLUETOOTH_SWITCH": 0x03070203,
    "MSG_4_REQ_RES_STAR_FLASH_SWITCH": 0x03070204,
    "MSG_4_REQ_RES_PERIPHERAL_NETWORK_BUTT": 0x03070205,
    "MSG_4_REQ_RES_PERIPHERAL_CAMERA_MODULE_OFFSET": 0x03080100,
    "MSG_4_REQ_RES_GET_PERIPHERAL_CAMERA_MODULE_PARA": 0x03080100,
    "MSG_4_REQ_RES_PERIPHERAL_CAMERA_MODULE_BUTT": 0x03080101,
    "MSG_4_REQ_RES_PERIPHERAL_LOW_LIGHT_MODULE_OFFSET": 0x03080200,
    "MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA": 0x03080200,
    "MSG_4_REQ_RES_PERIPHERAL_LOW_LIGHT_MODULE_BUTT": 0x03080201,
    "MSG_4_REQ_RES_PERIPHERAL_INFRARED_MODULE_OFFSET": 0x03080300,
    "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA": 0x03080300,
    "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL": 0x03080301,
    "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD": 0x03080302,
    "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE": 0x03080303,
    "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE": 0x03080304,
    "MSG_4_REQ_RES_INFRARED_SD_NUC": 0x03080305,
    "MSG_4_REQ_RES_PERIPHERAL_INFRARED_MODULE_BUTT": 0x03080306,
    "MSG_4_REQ_RES_PERIPHERAL_REMOTE_VIDEO_MODULE_OFFSET": 0x03080400,
    "MSG_4_REQ_RES_GET_PERIPHERAL_REMOTE_VIDEO_MODULE_PARA": 0x03080400,
    "MSG_4_REQ_RES_PERIPHERAL_REMOTE_VIDEO_MODULE_BUTT": 0x03080401,
    "MSG_4_REQ_RES_PERIPHERAL_COMPASS_OFFSET": 0x03090100,
    "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA": 0x03090100,
    "MSG_4_REQ_RES_COMPASS_SWITCH": 0x03090101,
    "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION": 0x03090102,
    "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG": 0x03090103,
    "MSG_4_REQ_RES_COMPASS_START_CALIBRATION": 0x03090104,
    "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION": 0x03090105,
    "MSG_4_REQ_RES_PERIPHERAL_COMPASS_BUTT": 0x03090106,
    "MSG_4_REQ_RES_PERIPHERAL_GNSS_OFFSET": 0x03090200,
    "MSG_4_REQ_RES_GET_PERIPHERAL_GNSS_PARA": 0x03090200,
    "MSG_4_REQ_RES_GNSS_SWITCH": 0x03090201,
    "MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING": 0x03090202,
    "MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING": 0x03090203,
    "MSG_4_REQ_RES_PERIPHERAL_GNSS_BUTT": 0x03090204,
    "MSG_4_REQ_RES_PERIPHERAL_RANGE_FINDER_OFFSET": 0x03090300,
    "MSG_4_REQ_RES_GET_PERIPHERAL_RANGE_FINDER_PARA": 0x03090300,
    "MSG_4_REQ_RES_RANGE_FINDER_OPERATE": 0x03090301,
    "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST": 0x03090302,
    "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST": 0x03090303,
    "MSG_4_REQ_RES_PERIPHERAL_RANGE_FINDER_BUTT": 0x03090304,
    "MSG_4_REQ_RES_PERIPHERAL_PANTILT_OFFSET": 0x03090400,
    "MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA": 0x03090400,
    "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL": 0x03090401,
    "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST": 0x03090402,
    "MSG_4_REQ_RES_PERIPHERAL_PANTILT_BUTT": 0x03090403,
    "MSG_4_REQ_RES_BUTT": 0x03090404,
}

STRUCTS = {
    "UiNotificationDeviceInitConfig": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("satelliteSystem", "ROE_U8", 1),
            ("language", "ROE_U8", 1),
            ("hotTrackSwitch", "ROE_U8", 1),
            ("targetRecognitionSwitch", "ROE_U8", 1),
        ],
    },
    "UiNotificationResourcePathInfo": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("pathData", "ROE_U8", -1),
        ],
    },
    "UiNotificationKeyEventInfo": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("inMenu", "ROE_U8", 1),
            ("keyCode", "ROE_U8", 1),
            ("keyEvent", "ROE_U8", 1),
        ],
    },
    "UiNotificationMainMenuOperate": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("action", "ROE_U8", 1),
            ("option", "ROE_U8", 1),
        ],
    },
    "UiNotificationDialogBoxDisplay": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("dialogType", "ROE_U8", 1),
            ("option", "ROE_U8", 1),
        ],
    },
    "UiNotificationReticleOverallInfo": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("weaponTypeCount", "ROE_U8", 1),
            ("reticleTypeCount", "ROE_U8", 1),
            ("colorCount", "ROE_U8", 1),
            ("displaySwitch", "ROE_U8", 1),
            ("rotateSwitch", "ROE_U8", 1),
            ("lumaAdaptiveAdjustSwitch", "ROE_U8", 1),
            ("ballisticSwitch", "ROE_U8", 1),
            ("currentWeaponIndex", "ROE_U8", 1),
            ("maxDistanceCount", "ROE_U8", 1),
            ("defaultDistanceIndex", "ROE_U8", 1),
            ("defaultDistance", "ROE_U16", 1),
        ],
    },
    "UiNotificationReticleInfoUpdate": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("reticleCount", "ROE_S8", 1),
            ("reticleData", "ROE_U8", -1),
        ],
    },
    "UiReticleEntry": {
        "source": "wire_notifications.h",
        "fields": [
            ("state", "ROE_S8", 1),
            ("width", "ROE_U16", 1),
            ("height", "ROE_U16", 1),
            ("displayX", "ROE_S16", 1),
            ("displayY", "ROE_S16", 1),
            ("cuttingX", "ROE_S16", 1),
            ("cuttingY", "ROE_S16", 1),
            ("cuttingWidth", "ROE_U16", 1),
            ("cuttingHeight", "ROE_U16", 1),
            ("nameLength", "ROE_U8", 1),
            ("name", "ROE_U8", -1),
        ],
    },
    "UiNotificationOsdShowSwitch": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("all", "ROE_S8", 1),
            ("datetime", "ROE_S8", 1),
        ],
    },
    "UiNotificationMainDisplayStatus": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("state", "ROE_U8", 1),
        ],
    },
    "UiNotificationVideoZoomInfo": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("zoomValue", "ROE_FLOAT", 1),
            ("precision", "ROE_U8", 1),
        ],
    },
    "UiNotificationVideoOutputFreezing": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("state", "ROE_U8", 1),
        ],
    },
    "UiNotificationVideoOutputMirrorFlip": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("lrMirror", "ROE_U8", 1),
            ("udMirror", "ROE_U8", 1),
        ],
    },
    "UiNotificationVideoOutputRotating": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("angle", "ROE_U16", 1),
        ],
    },
    "UiNotificationVideoInputDeviceStatus": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("cameraType", "ROE_U8", 1),
            ("state", "ROE_U8", 1),
        ],
    },
    "UiNotificationObserveMode": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("mainScreenMode", "ROE_U8", 1),
            ("pipMode", "ROE_U8", 1),
        ],
    },
    "UiNotificationInfraredPseudoColorMode": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("mode", "ROE_U8", 1),
        ],
    },
    "UiNotificationCaptureStatus": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("action", "ROE_U8", 1),
        ],
    },
    "UiNotificationRecordStatus": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("countUpTime", "ROE_S32", 1),
        ],
    },
    "UiNotificationMediaFilePlayOperate": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("action", "ROE_U8", 1),
        ],
    },
    "UiNotificationDeviceAbility": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("cameraVideoInputCount", "ROE_U8", 1),
            ("lowLightVideoInputCount", "ROE_U8", 1),
            ("infraredVideoInputCount", "ROE_U8", 1),
            ("remoteVideoInputCount", "ROE_U8", 1),
            ("mcfVideoInputCount", "ROE_U8", 1),
            ("mainDisplayCount", "ROE_U8", 1),
            ("extendedDisplayCount", "ROE_U8", 1),
            ("remoteDisplayCount", "ROE_U8", 1),
            ("audioInputCount", "ROE_U8", 1),
            ("audioOutputCount", "ROE_U8", 1),
            ("usbCount", "ROE_U8", 1),
            ("wifiCount", "ROE_U8", 1),
            ("bleCount", "ROE_U8", 1),
            ("sleCount", "ROE_U8", 1),
            ("compassCount", "ROE_U8", 1),
            ("gnssCount", "ROE_U8", 1),
            ("rangeFinderCount", "ROE_U8", 1),
            ("panTiltCount", "ROE_U8", 1),
        ],
    },
    "UiNotificationDeviceStatus": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("wifi", "ROE_S8", 1),
            ("bluetooth", "ROE_S8", 1),
            ("sle", "ROE_S8", 1),
        ],
    },
    "UiNotificationPeripheralSelfTestInfo": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("selfCheckState", "ROE_U8", 1),
            ("selfItem", "ROE_U8", 7),
            ("reserved", "ROE_U8", 1),
        ],
    },
    "UiNotificationPeripheralRealTimeInfo": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("sdPercent", "ROE_U8", 1),
            ("externalPower", "ROE_U8", 1),
            ("batteryPercent", "ROE_U8", 1),
            ("sdAvailableGB", "ROE_FLOAT", 1),
        ],
    },
    "UiNotificationPeripheralBatteryInfo": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("deviceType", "ROE_U8", 1),
            ("deviceId", "ROE_U8", 1),
            ("batteryPercent", "ROE_U8", 1),
        ],
    },
    "UiNotificationAuxiliaryLighting": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("type", "ROE_U8", 1),
            ("brightness", "ROE_U8", 1),
        ],
    },
    "UiNotificationInfraredBadPixelThreshold": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("minValue", "ROE_U32", 1),
            ("maxValue", "ROE_U32", 1),
            ("defaultValue", "ROE_U32", 1),
        ],
    },
    "UiNotificationInfraredBadPixelCount": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("badPixelCount", "ROE_U32", 1),
        ],
    },
    "UiNotificationInfraredHotPixelRepairCorrection": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("value", "ROE_U32", 1),
        ],
    },
    "UiNotificationCompassData": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("yaw", "ROE_FLOAT", 1),
            ("pitch", "ROE_FLOAT", 1),
            ("roll", "ROE_FLOAT", 1),
        ],
    },
    "UiNotificationInitialMagneticDeclination": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("magneticDeclination", "ROE_FLOAT", 1),
        ],
    },
    "UiNotificationCompassCalibrationScore": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("score", "ROE_U8", 1),
            ("totalPoints", "ROE_U32", 1),
            ("calibratedPoints", "ROE_U32", 1),
        ],
    },
    "UiNotificationGnssData": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("valid", "ROE_U8", 1),
            ("satelliteCount", "ROE_U8", 1),
            ("gaussZone", "ROE_U8", 1),
            ("gaussX", "ROE_DOUBLE", 1),
            ("gaussY", "ROE_DOUBLE", 1),
            ("longitude", "ROE_FLOAT", 1),
            ("latitude", "ROE_FLOAT", 1),
            ("altitude", "ROE_FLOAT", 1),
        ],
    },
    "UiNotificationRangeFinderStatus": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("state", "ROE_U8", 1),
        ],
    },
    "UiNotificationRangeData": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("targetCount", "ROE_U8", 1),
            ("hasLocation", "ROE_U8", 1),
            ("firstDistance", "ROE_FLOAT", 1),
            ("firstLongitude", "ROE_FLOAT", 1),
            ("firstLatitude", "ROE_FLOAT", 1),
            ("firstAltitude", "ROE_FLOAT", 1),
            ("firstGaussZone", "ROE_U8", 1),
            ("firstGaussX", "ROE_DOUBLE", 1),
            ("firstGaussY", "ROE_DOUBLE", 1),
            ("lastDistance", "ROE_FLOAT", 1),
            ("lastLongitude", "ROE_FLOAT", 1),
            ("lastLatitude", "ROE_FLOAT", 1),
            ("lastAltitude", "ROE_FLOAT", 1),
            ("lastGaussZone", "ROE_U8", 1),
            ("lastGaussX", "ROE_DOUBLE", 1),
            ("lastGaussY", "ROE_DOUBLE", 1),
        ],
    },
    "UiNotificationRangeCountdown": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("countDown", "ROE_U16", 1),
        ],
    },
    "UiNotificationPanTiltHorizontalAngle": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("angle", "ROE_FLOAT", 1),
        ],
    },
    "UiNotificationPanTiltVerticalAngle": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("angle", "ROE_FLOAT", 1),
        ],
    },
    "UiNotificationPanTiltHorizontalRunningStatus": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("state", "ROE_U8", 1),
        ],
    },
    "UiNotificationPanTiltVerticalRunningStatus": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("state", "ROE_U8", 1),
        ],
    },
    "UiNotificationPanTiltOperateInfo": {
        "source": "wire_notifications.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("direction", "ROE_U8", 1),
            ("state", "ROE_U8", 1),
        ],
    },
    "UiRequestRegister": {
        "source": "wire_requests.h",
        "fields": [
            ("reg", "ROE_U8", 1),
        ],
    },
    "UiRequestSetSystemTime": {
        "source": "wire_requests.h",
        "fields": [
            ("year", "ROE_S16", 1),
            ("month", "ROE_S8", 1),
            ("day", "ROE_S8", 1),
            ("hour", "ROE_S8", 1),
            ("minute", "ROE_S8", 1),
            ("second", "ROE_S8", 1),
        ],
    },
    "UiRequestSaveLanguageConfig": {
        "source": "wire_requests.h",
        "fields": [
            ("langType", "ROE_U8", 1),
        ],
    },
    "UiRequestSetUserCommonConfig": {
        "source": "wire_requests.h",
        "fields": [
            ("saveFlag", "ROE_U8", 1),
            ("showDateTime", "ROE_S8", 1),
            ("standbyTimeout", "ROE_S16", 1),
            ("shutdownTimeout", "ROE_S16", 1),
            ("distanceUnit", "ROE_S8", 1),
            ("batteryLevel", "ROE_S8", 1),
        ],
    },
    "UiRequestSetUserMediaConfig": {
        "source": "wire_requests.h",
        "fields": [
            ("saveFlag", "ROE_U8", 1),
            ("burstCount", "ROE_S8", 1),
            ("maxRecordDuration", "ROE_S16", 1),
            ("recoilPreRecordSwitch", "ROE_S8", 1),
            ("recoilPreRecordDuration", "ROE_S16", 1),
            ("micSwitch", "ROE_S8", 1),
        ],
    },
    "UiRequestSetReticleCommonConfig": {
        "source": "wire_requests.h",
        "fields": [
            ("saveFlag", "ROE_U8", 1),
            ("showReticle", "ROE_S8", 1),
            ("rotateReticle", "ROE_S8", 1),
            ("brightnessBall", "ROE_S8", 1),
            ("ballisticSolve", "ROE_S8", 1),
        ],
    },
    "UiRequestWeaponSetReticleStyle": {
        "source": "wire_requests.h",
        "fields": [
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("reticleTypeIndex", "ROE_U8", 1),
        ],
    },
    "UiRequestWeaponSetReticleColor": {
        "source": "wire_requests.h",
        "fields": [
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("reticleColorIndex", "ROE_U8", 1),
        ],
    },
    "UiRequestWeaponSetReticleBrightness": {
        "source": "wire_requests.h",
        "fields": [
            ("brightness", "ROE_U8", 1),
        ],
    },
    "UiRequestWeaponMarkConfigOperate": {
        "source": "wire_requests.h",
        "fields": [
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("opType", "ROE_U8", 1),
        ],
    },
    "UiRequestWeaponSetDefaultShootDistance": {
        "source": "wire_requests.h",
        "fields": [
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("defaultDistanceIndex", "ROE_U8", 1),
        ],
    },
    "UiRequestWeaponOperateShootDistance": {
        "source": "wire_requests.h",
        "fields": [
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("distanceIndex", "ROE_U8", 1),
            ("distanceValue", "ROE_U16", 1),
            ("opType", "ROE_U8", 1),
            ("syncMoveReticle", "ROE_U8", 1),
        ],
    },
    "UiRequestWeaponSetShootPosition": {
        "source": "wire_requests.h",
        "fields": [
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("distanceIndex", "ROE_U8", 1),
            ("moveDir", "ROE_S8", 1),
        ],
    },
    "UiRequestWeaponSetShootZero": {
        "source": "wire_requests.h",
        "fields": [
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("distanceIndex", "ROE_U8", 1),
            ("zeroType", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustMainDisplayBrightness": {
        "source": "wire_requests.h",
        "fields": [
            ("brightness", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustMainDisplayContrast": {
        "source": "wire_requests.h",
        "fields": [
            ("contrast", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustExtendDisplaySwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustPipSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustVideoZoom": {
        "source": "wire_requests.h",
        "fields": [
            ("direction", "ROE_U8", 1),
        ],
    },
    "UiRequestFreezeVideoInput": {
        "source": "wire_requests.h",
        "fields": [
            ("freeze", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustRecognitionSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestSwitchMainObserveMode": {
        "source": "wire_requests.h",
        "fields": [
            ("mainObserveMode", "ROE_U8", 1),
        ],
    },
    "UiRequestSwitchPipObserveMode": {
        "source": "wire_requests.h",
        "fields": [
            ("pipObserveMode", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustDayNight": {
        "source": "wire_requests.h",
        "fields": [
            ("mode", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustCameraBrightness": {
        "source": "wire_requests.h",
        "fields": [
            ("brightness", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustCameraContrast": {
        "source": "wire_requests.h",
        "fields": [
            ("contrast", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustCameraSaturation": {
        "source": "wire_requests.h",
        "fields": [
            ("saturation", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustCameraHue": {
        "source": "wire_requests.h",
        "fields": [
            ("hue", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustFogSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustFogIntensity": {
        "source": "wire_requests.h",
        "fields": [
            ("intensity", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustCameraExposure": {
        "source": "wire_requests.h",
        "fields": [
            ("exposureType", "ROE_U8", 1),
            ("exposureTimeUs", "ROE_U32", 1),
            ("manualIspDigitalGain", "ROE_U8", 1),
            ("manualSensorDigitalGain", "ROE_U8", 1),
            ("manualSensorAnalogGain", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustInfraredPseudoColor": {
        "source": "wire_requests.h",
        "fields": [
            ("mode", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustInfraredBrightness": {
        "source": "wire_requests.h",
        "fields": [
            ("brightness", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustInfraredContrast": {
        "source": "wire_requests.h",
        "fields": [
            ("contrast", "ROE_U8", 1),
        ],
    },
    "UiRequestInfraredEnhanceImage": {
        "source": "wire_requests.h",
        "fields": [
            ("strength", "ROE_U8", 1),
        ],
    },
    "UiRequestInfraredScenarioMode": {
        "source": "wire_requests.h",
        "fields": [
            ("mode", "ROE_U8", 1),
        ],
    },
    "UiRequestInfraredHotspotTrackingSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestRecordMediaFile": {
        "source": "wire_requests.h",
        "fields": [
            ("recordSwitch", "ROE_U8", 1),
        ],
    },
    "UiRequestGetMediaFileList": {
        "source": "wire_requests.h",
        "fields": [
            ("year", "ROE_S16", 1),
            ("month", "ROE_S8", 1),
            ("day", "ROE_S8", 1),
            ("hour", "ROE_S8", 1),
            ("minute", "ROE_S8", 1),
            ("second", "ROE_S8", 1),
            ("startIndex", "ROE_U32", 1),
            ("requestCount", "ROE_U8", 1),
            ("requestedFileType", "ROE_S8", 1),
        ],
    },
    "UiRequestDeleteMediaFile": {
        "source": "wire_requests.h",
        "fields": [
            ("fileNameLength", "ROE_U8", 1),
            ("fileName", "ROE_U8", -1),
        ],
    },
    "UiRequestPlayMediaFile": {
        "source": "wire_requests.h",
        "fields": [
            ("fileNameLength", "ROE_U8", 1),
            ("fileName", "ROE_U8", -1),
        ],
    },
    "UiRequestPlayAdjacentMediaFile": {
        "source": "wire_requests.h",
        "fields": [
            ("direction", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustWifiSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustBluetoothSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustStarFlashSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestInfraredManualRemoveBadPixel": {
        "source": "wire_requests.h",
        "fields": [
            ("operationType", "ROE_U8", 1),
            ("functionOperation", "ROE_U8", 1),
            ("cursorOperation", "ROE_U8", 1),
            ("badPixelOperation", "ROE_U8", 1),
        ],
    },
    "UiRequestInfraredSetBadPixelThreshold": {
        "source": "wire_requests.h",
        "fields": [
            ("threshold", "ROE_U32", 1),
        ],
    },
    "UiRequestInfraredBadPixelOperate": {
        "source": "wire_requests.h",
        "fields": [
            ("opType", "ROE_U8", 1),
        ],
    },
    "UiRequestInfraredHotPixelRepair": {
        "source": "wire_requests.h",
        "fields": [
            ("opType", "ROE_U8", 1),
        ],
    },
    "UiRequestInfraredSdNuc": {
        "source": "wire_requests.h",
        "fields": [
            ("operationType", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustCompassSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestSetCompassDeclination": {
        "source": "wire_requests.h",
        "fields": [
            ("declination", "ROE_FLOAT", 1),
        ],
    },
    "UiRequestStartCompassCalibration": {
        "source": "wire_requests.h",
        "fields": [
            ("method", "ROE_U8", 1),
            ("number", "ROE_S16", 1),
        ],
    },
    "UiRequestStopCompassCalibration": {
        "source": "wire_requests.h",
        "fields": [
            ("saveFlag", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustGnssSwitch": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustGnssSystem": {
        "source": "wire_requests.h",
        "fields": [
            ("system", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustCoordinateSystem": {
        "source": "wire_requests.h",
        "fields": [
            ("system", "ROE_U8", 1),
        ],
    },
    "UiRequestRangeFinderOperate": {
        "source": "wire_requests.h",
        "fields": [
            ("sw", "ROE_S8", 1),
            ("rangeSwitch", "ROE_S8", 1),
        ],
    },
    "UiRequestAdjustRangeFrequency": {
        "source": "wire_requests.h",
        "fields": [
            ("freq", "ROE_U8", 1),
        ],
    },
    "UiRequestAdjustRangeDuration": {
        "source": "wire_requests.h",
        "fields": [
            ("duration", "ROE_S8", 1),
        ],
    },
    "UiRequestPanTiltMoveControl": {
        "source": "wire_requests.h",
        "fields": [
            ("direction", "ROE_U8", 1),
            ("ctrlType", "ROE_U8", 1),
        ],
    },
    "UiRequestPanTiltSpeedControl": {
        "source": "wire_requests.h",
        "fields": [
            ("direction", "ROE_U8", 1),
            ("ctrlType", "ROE_U8", 1),
        ],
    },
    "UiResponseRegister": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseShutdown": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetAppVersion": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("versionLength", "ROE_U8", 1),
            ("version", "ROE_U8", -1),
        ],
    },
    "UiResponseSetSystemTime": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseFormatDisk": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseRestoreFactory": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseSaveLanguageConfig": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetUserCommonConfig": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("showDateTime", "ROE_U8", 1),
            ("standbyTimeout", "ROE_U16", 1),
            ("shutdownTimeout", "ROE_U16", 1),
            ("distanceUnit", "ROE_U8", 1),
            ("batteryLevel", "ROE_U8", 1),
        ],
    },
    "UiResponseSetUserCommonConfig": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("showDateTime", "ROE_U8", 1),
            ("standbyTimeout", "ROE_U16", 1),
            ("shutdownTimeout", "ROE_U16", 1),
            ("distanceUnit", "ROE_U8", 1),
            ("batteryLevel", "ROE_U8", 1),
        ],
    },
    "UiResponseGetUserMediaConfig": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("burstCount", "ROE_U8", 1),
            ("maxRecordDuration", "ROE_U16", 1),
            ("recoilPreRecordSwitch", "ROE_U8", 1),
            ("recoilPreRecordDuration", "ROE_U16", 1),
            ("micSwitch", "ROE_U8", 1),
        ],
    },
    "UiResponseSetUserMediaConfig": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("burstCount", "ROE_U8", 1),
            ("maxRecordDuration", "ROE_U16", 1),
            ("recoilPreRecordSwitch", "ROE_U8", 1),
            ("recoilPreRecordDuration", "ROE_U16", 1),
            ("micSwitch", "ROE_U8", 1),
        ],
    },
    "UiResponseExitMenu": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseExitDialogBox": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseSetReticleCommonConfig": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("currentShowReticle", "ROE_U8", 1),
            ("currentRotateReticle", "ROE_U8", 1),
            ("currentBrightnessBall", "ROE_U8", 1),
            ("currentBallisticSolve", "ROE_U8", 1),
        ],
    },
    "UiResponseWeaponSetReticleStyle": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("reticleTypeIndex", "ROE_U8", 1),
        ],
    },
    "UiResponseWeaponSetReticleColor": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("reticleColorIndex", "ROE_U8", 1),
        ],
    },
    "UiResponseWeaponSetReticleBrightness": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseWeaponSaveConfig": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseWeaponMarkConfigOperate": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("videoChannel", "ROE_U8", 1),
            ("defaultWeaponIndex", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("reticleTypeIndex", "ROE_U8", 1),
            ("reticleColorIndex", "ROE_U8", 1),
            ("shootDistanceCount", "ROE_U8", 1),
            ("defaultDistanceIndex", "ROE_U8", 1),
            ("shootDistances", "ROE_U16", 20),
        ],
    },
    "UiResponseWeaponSetDefaultShootDistance": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("defaultDistanceIndex", "ROE_U8", 1),
            ("defaultDistance", "ROE_U16", 1),
            ("defaultAbsX", "ROE_S16", 1),
            ("defaultAbsY", "ROE_S16", 1),
            ("defaultRelX", "ROE_S16", 1),
            ("defaultRelY", "ROE_S16", 1),
        ],
    },
    "UiResponseWeaponOperateShootDistance": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("distanceIndex", "ROE_U8", 1),
            ("distanceValue", "ROE_U16", 1),
            ("absX", "ROE_S16", 1),
            ("absY", "ROE_S16", 1),
            ("relX", "ROE_S16", 1),
            ("relY", "ROE_S16", 1),
            ("shootDistanceCount", "ROE_U8", 1),
            ("defaultDistanceIndex", "ROE_U8", 1),
            ("shootDistances", "ROE_U16", 20),
        ],
    },
    "UiResponseWeaponSetShootPosition": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("distanceIndex", "ROE_U8", 1),
            ("distanceValue", "ROE_U16", 1),
            ("absX", "ROE_S16", 1),
            ("absY", "ROE_S16", 1),
            ("relX", "ROE_S16", 1),
            ("relY", "ROE_S16", 1),
        ],
    },
    "UiResponseWeaponSetShootZero": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("videoChannel", "ROE_U8", 1),
            ("weaponIndex", "ROE_U8", 1),
            ("distanceIndex", "ROE_U8", 1),
            ("distanceValue", "ROE_U16", 1),
            ("absX", "ROE_S16", 1),
            ("absY", "ROE_S16", 1),
            ("relX", "ROE_S16", 1),
            ("relY", "ROE_S16", 1),
        ],
    },
    "UiResponseGetVideoOutputParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustMainDisplayBrightness": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustMainDisplayContrast": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustExtendDisplaySwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustPipSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustVideoZoom": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseFreezeVideoInput": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustRecognitionSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetVideoInputParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseSwitchMainObserveMode": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseSwitchPipObserveMode": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetVideoInputCameraParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("minExposureTimeUs", "ROE_U32", 1),
            ("maxExposureTimeUs", "ROE_U32", 1),
        ],
    },
    "UiResponseAdjustDayNight": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustCameraBrightness": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustCameraContrast": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustCameraSaturation": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustCameraHue": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustFogSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustFogIntensity": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustCameraExposure": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetVideoInputLowLightParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetVideoInputInfraredParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("pseudoColorCount", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustInfraredPseudoColor": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustInfraredBrightness": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustInfraredContrast": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseInfraredEnhanceImage": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseInfraredScenarioMode": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseInfraredHotspotTrackingSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetVideoInputRemoteParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("pseudoColorCount", "ROE_U8", 1),
        ],
    },
    "UiResponseGetAudioParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseCaptureMediaFile": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseRecordMediaFile": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("recordSwitch", "ROE_U8", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetMediaFileList": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("totalCount", "ROE_U32", 1),
            ("fileCount", "ROE_U8", 1),
            ("fileData", "ROE_U8", -1),
        ],
    },
    "UiMediaFileInfo": {
        "source": "wire_responses.h",
        "fields": [
            ("type", "ROE_U8", 1),
            ("size", "ROE_S64", 1),
            ("duration", "ROE_S32", 1),
            ("createTime", "ROE_U32", 1),
            ("nameLength", "ROE_U8", 1),
            ("name", "ROE_U8", -1),
        ],
    },
    "UiResponseExitPlaybackList": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseDeleteMediaFile": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponsePlayMediaFile": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponsePlayAdjacentMediaFile": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseStopMediaFilePlay": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralUsbParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralNetworkParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustWifiSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetWifiInfo": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("wifiData", "ROE_U8", -1),
        ],
    },
    "UiResponseAdjustBluetoothSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustStarFlashSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralCameraModuleParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralLowLightModuleParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralInfraredModuleParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("supportsManualNuc", "ROE_U8", 1),
            ("supportsAutoNuc", "ROE_U8", 1),
            ("supportsTwoPointNuc", "ROE_U8", 1),
            ("supportsManualBadPixelRemoval", "ROE_U8", 1),
            ("supportsAutoBadPixelRemoval", "ROE_U8", 1),
            ("supportsHotPixelRepair", "ROE_U8", 1),
        ],
    },
    "UiResponseInfraredManualRemoveBadPixel": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseInfraredSetBadPixelThreshold": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseInfraredBadPixelOperate": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("opType", "ROE_U8", 1),
        ],
    },
    "UiResponseInfraredHotPixelRepair": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("opType", "ROE_U8", 1),
        ],
    },
    "UiResponseInfraredSdNuc": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralRemoteVideoModuleParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralCompassParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
            ("supportsManualCalibration", "ROE_U8", 1),
            ("supportsCalibrationEvaluation", "ROE_U8", 1),
            ("supportsSampleCountDuringCalibration", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustCompassSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseSetCompassDeclination": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseSaveCompassConfig": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseStartCompassCalibration": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseStopCompassCalibration": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralGnssParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustGnssSwitch": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustGnssSystem": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustCoordinateSystem": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralRangeFinderParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseRangeFinderOperate": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_S8", 1),
        ],
    },
    "UiResponseAdjustRangeFrequency": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseAdjustRangeDuration": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponseGetPeripheralPanTiltParameters": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponsePanTiltMoveControl": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("direction", "ROE_U8", 1),
            ("ctrlType", "ROE_U8", 1),
            ("result", "ROE_U8", 1),
        ],
    },
    "UiResponsePanTiltSpeedControl": {
        "source": "wire_responses.h",
        "fields": [
            ("header", "UiIpcMessageHeader", 1),
            ("direction", "ROE_U8", 1),
            ("ctrlType", "ROE_U8", 1),
            ("result", "ROE_U8", 1),
        ],
    },
}

REQUESTS = [
    {"kind": "fixed", "snake": "register", "pascal": "Register", "msg": "MSG_4_REQ_RES_LOG_IN_OUT", "flags": 0, "payload": "UiRequestRegister"},
    {"kind": "EMPTY", "snake": "exit_menu", "pascal": "ExitMenu", "msg": "MSG_4_REQ_RES_EXIT_MENU_MODE", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "set_system_time", "pascal": "Time", "msg": "MSG_4_REQ_RES_SET_SYSTEM_TIME", "flags": 0, "payload": "UiRequestSetSystemTime"},
    {"kind": "fixed", "snake": "observe_mode", "pascal": "ObserveMode", "msg": "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING", "flags": 0, "payload": "UiRequestSwitchMainObserveMode"},
    {"kind": "fixed", "snake": "pip_observe_mode", "pascal": "PipObserveMode", "msg": "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING", "flags": 0, "payload": "UiRequestSwitchPipObserveMode"},
    {"kind": "fixed", "snake": "day_night", "pascal": "DayNight", "msg": "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING", "flags": 0, "payload": "UiRequestAdjustDayNight"},
    {"kind": "fixed", "snake": "recognition_switch", "pascal": "RecognitionSwitch", "msg": "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH", "flags": 0, "payload": "UiRequestAdjustRecognitionSwitch"},
    {"kind": "fixed", "snake": "camera_brightness", "pascal": "CameraBrightness", "msg": "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST", "flags": 0, "payload": "UiRequestAdjustCameraBrightness"},
    {"kind": "fixed", "snake": "infrared_brightness", "pascal": "InfraredBrightness", "msg": "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST", "flags": 0, "payload": "UiRequestAdjustInfraredBrightness"},
    {"kind": "fixed", "snake": "camera_contrast", "pascal": "CameraContrast", "msg": "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST", "flags": 0, "payload": "UiRequestAdjustCameraContrast"},
    {"kind": "fixed", "snake": "infrared_contrast", "pascal": "InfraredContrast", "msg": "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST", "flags": 0, "payload": "UiRequestAdjustInfraredContrast"},
    {"kind": "fixed", "snake": "fog_switch", "pascal": "FogSwitch", "msg": "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH", "flags": 0, "payload": "UiRequestAdjustFogSwitch"},
    {"kind": "fixed", "snake": "fog_intensity", "pascal": "FogIntensity", "msg": "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST", "flags": 0, "payload": "UiRequestAdjustFogIntensity"},
    {"kind": "fixed", "snake": "compass_switch", "pascal": "CompassSwitch", "msg": "MSG_4_REQ_RES_COMPASS_SWITCH", "flags": 0, "payload": "UiRequestAdjustCompassSwitch"},
    {"kind": "fixed", "snake": "start_compass_calibration", "pascal": "StartCompassCalibration", "msg": "MSG_4_REQ_RES_COMPASS_START_CALIBRATION", "flags": 0, "payload": "UiRequestStartCompassCalibration"},
    {"kind": "fixed", "snake": "stop_compass_calibration", "pascal": "StopCompassCalibration", "msg": "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION", "flags": 0, "payload": "UiRequestStopCompassCalibration"},
    {"kind": "fixed", "snake": "set_compass_declination", "pascal": "SetCompassDeclination", "msg": "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION", "flags": 0, "payload": "UiRequestSetCompassDeclination"},
    {"kind": "EMPTY", "snake": "save_compass_config", "pascal": "SaveCompassConfig", "msg": "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "gnss_switch", "pascal": "GnssSwitch", "msg": "MSG_4_REQ_RES_GNSS_SWITCH", "flags": 0, "payload": "UiRequestAdjustGnssSwitch"},
    {"kind": "fixed", "snake": "gnss_system", "pascal": "GnssSystem", "msg": "MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING", "flags": 0, "payload": "UiRequestAdjustGnssSystem"},
    {"kind": "fixed", "snake": "coordinate_system", "pascal": "CoordinateSystem", "msg": "MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING", "flags": 0, "payload": "UiRequestAdjustCoordinateSystem"},
    {"kind": "EMPTY", "snake": "restore_factory", "pascal": "RestoreFactory", "msg": "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "format_disk", "pascal": "FormatDisk", "msg": "MSG_4_REQ_RES_FORMAT_DISK_PARTITION", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "wifi_switch", "pascal": "WifiSwitch", "msg": "MSG_4_REQ_RES_WIFI_SWITCH", "flags": 0, "payload": "UiRequestAdjustWifiSwitch"},
    {"kind": "EMPTY", "snake": "get_wifi_info", "pascal": "GetWifiInfo", "msg": "MSG_4_REQ_RES_GET_WIFI_INFO", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "bluetooth_switch", "pascal": "BluetoothSwitch", "msg": "MSG_4_REQ_RES_BLUETOOTH_SWITCH", "flags": 0, "payload": "UiRequestAdjustBluetoothSwitch"},
    {"kind": "fixed", "snake": "star_flash_switch", "pascal": "StarFlashSwitch", "msg": "MSG_4_REQ_RES_STAR_FLASH_SWITCH", "flags": 0, "payload": "UiRequestAdjustStarFlashSwitch"},
    {"kind": "EMPTY", "snake": "get_app_version", "pascal": "GetAppVersion", "msg": "MSG_4_REQ_RES_GET_VERSION_INFO", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "infrared_pseudo_color", "pascal": "InfraredPseudoColor", "msg": "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING", "flags": 0, "payload": "UiRequestAdjustInfraredPseudoColor"},
    {"kind": "fixed", "snake": "range_finder_operate", "pascal": "RangeFinderOperate", "msg": "MSG_4_REQ_RES_RANGE_FINDER_OPERATE", "flags": 0, "payload": "UiRequestRangeFinderOperate"},
    {"kind": "fixed", "snake": "range_frequency", "pascal": "RangeFrequency", "msg": "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST", "flags": 0, "payload": "UiRequestAdjustRangeFrequency"},
    {"kind": "fixed", "snake": "adjust_range_duration", "pascal": "AdjustRangeDuration", "msg": "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST", "flags": 0, "payload": "UiRequestAdjustRangeDuration"},
    {"kind": "fixed", "snake": "pip_switch", "pascal": "PipSwitch", "msg": "MSG_4_REQ_RES_PIP_SWITCH", "flags": 0, "payload": "UiRequestAdjustPipSwitch"},
    {"kind": "fixed", "snake": "extend_display_switch", "pascal": "ExtendDisplaySwitch", "msg": "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH", "flags": 0, "payload": "UiRequestAdjustExtendDisplaySwitch"},
    {"kind": "fixed", "snake": "main_display_brightness", "pascal": "MainDisplayBrightness", "msg": "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST", "flags": 0, "payload": "UiRequestAdjustMainDisplayBrightness"},
    {"kind": "fixed", "snake": "main_display_contrast", "pascal": "MainDisplayContrast", "msg": "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST", "flags": 0, "payload": "UiRequestAdjustMainDisplayContrast"},
    {"kind": "fixed", "snake": "video_zoom", "pascal": "VideoZoom", "msg": "MSG_4_REQ_RES_VIDEO_ZOOM", "flags": 0, "payload": "UiRequestAdjustVideoZoom"},
    {"kind": "EMPTY", "snake": "shutdown", "pascal": "Shutdown", "msg": "MSG_4_REQ_RES_SHUTDOWN", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "exit_dialog_box", "pascal": "ExitDialogBox", "msg": "MSG_4_REQ_RES_EXIT_DIALOG_BOX", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "exit_playback_list", "pascal": "ExitPlaybackList", "msg": "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "pantilt_move_control", "pascal": "PanTiltMoveControl", "msg": "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL", "flags": 0, "payload": "UiRequestPanTiltMoveControl"},
    {"kind": "fixed", "snake": "pantilt_speed_control", "pascal": "PanTiltSpeedControl", "msg": "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST", "flags": 0, "payload": "UiRequestPanTiltSpeedControl"},
    {"kind": "fixed", "snake": "infrared_set_bad_pixel_threshold", "pascal": "InfraredSetBadPixelThreshold", "msg": "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD", "flags": 0, "payload": "UiRequestInfraredSetBadPixelThreshold"},
    {"kind": "fixed", "snake": "infrared_bad_pixel_operate", "pascal": "InfraredBadPixelOperate", "msg": "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE", "flags": 0, "payload": "UiRequestInfraredBadPixelOperate"},
    {"kind": "fixed", "snake": "save_language_config", "pascal": "SaveLanguageConfig", "msg": "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG", "flags": 0, "payload": "UiRequestSaveLanguageConfig"},
    {"kind": "fixed", "snake": "infrared_hot_pixel_repair", "pascal": "InfraredHotPixelRepair", "msg": "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE", "flags": 0, "payload": "UiRequestInfraredHotPixelRepair"},
    {"kind": "fixed", "snake": "infrared_hotspot_tracking_switch", "pascal": "InfraredHotspotTrackingSwitch", "msg": "MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH", "flags": 0, "payload": "UiRequestInfraredHotspotTrackingSwitch"},
    {"kind": "fixed", "snake": "infrared_scenario_mode", "pascal": "InfraredScenarioMode", "msg": "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING", "flags": 0, "payload": "UiRequestInfraredScenarioMode"},
    {"kind": "fixed", "snake": "infrared_enhance_image", "pascal": "InfraredEnhanceImage", "msg": "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST", "flags": 0, "payload": "UiRequestInfraredEnhanceImage"},
    {"kind": "fixed", "snake": "camera_saturation", "pascal": "CameraSaturation", "msg": "MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST", "flags": 0, "payload": "UiRequestAdjustCameraSaturation"},
    {"kind": "fixed", "snake": "camera_hue", "pascal": "CameraHue", "msg": "MSG_4_REQ_RES_CAMERA_HUE_ADJUST", "flags": 0, "payload": "UiRequestAdjustCameraHue"},
    {"kind": "fixed", "snake": "freeze_video_input", "pascal": "FreezeVideoInput", "msg": "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE", "flags": 0, "payload": "UiRequestFreezeVideoInput"},
    {"kind": "EMPTY", "snake": "get_video_output_parameters", "pascal": "GetVideoOutputParameters", "msg": "MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_video_input_parameters", "pascal": "GetVideoInputParameters", "msg": "MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_video_input_camera_parameters", "pascal": "GetVideoInputCameraParameters", "msg": "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_video_input_low_light_parameters", "pascal": "GetVideoInputLowLightParameters", "msg": "MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_video_input_infrared_parameters", "pascal": "GetVideoInputInfraredParameters", "msg": "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_video_input_remote_parameters", "pascal": "GetVideoInputRemoteParameters", "msg": "MSG_4_REQ_RES_GET_VIDEO_INPUT_REMOTE_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_audio_parameters", "pascal": "GetAudioParameters", "msg": "MSG_4_REQ_RES_GET_AUDIO_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "capture_media_file", "pascal": "CaptureMediaFile", "msg": "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_usb_parameters", "pascal": "GetPeripheralUsbParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_USB_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_network_parameters", "pascal": "GetPeripheralNetworkParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_NETWORK_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_camera_module_parameters", "pascal": "GetPeripheralCameraModuleParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_CAMERA_MODULE_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_low_light_module_parameters", "pascal": "GetPeripheralLowLightModuleParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_LOW_LIGHT_MODULE_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_infrared_module_parameters", "pascal": "GetPeripheralInfraredModuleParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_remote_video_module_parameters", "pascal": "GetPeripheralRemoteVideoModuleParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_REMOTE_VIDEO_MODULE_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_compass_parameters", "pascal": "GetPeripheralCompassParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_gnss_parameters", "pascal": "GetPeripheralGnssParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_GNSS_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_range_finder_parameters", "pascal": "GetPeripheralRangeFinderParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_RANGE_FINDER_PARA", "flags": 0, "payload": ""},
    {"kind": "EMPTY", "snake": "get_peripheral_pantilt_parameters", "pascal": "GetPeripheralPanTiltParameters", "msg": "MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "camera_exposure", "pascal": "CameraExposure", "msg": "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST", "flags": 'UI_IPC_REQF_VALIDATE', "payload": "UiRequestAdjustCameraExposure"},
    {"kind": "fixed", "snake": "record_media_file", "pascal": "RecordMediaFile", "msg": "MSG_4_REQ_RES_RECORD_MEDIA_FILE", "flags": 'UI_IPC_REQF_VALIDATE', "payload": "UiRequestRecordMediaFile"},
    {"kind": "fixed", "snake": "infrared_manual_remove_bad_pixel", "pascal": "InfraredManualRemoveBadPixel", "msg": "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL", "flags": 'UI_IPC_REQF_VALIDATE', "payload": "UiRequestInfraredManualRemoveBadPixel"},
    {"kind": "fixed", "snake": "infrared_sd_nuc", "pascal": "InfraredSdNuc", "msg": "MSG_4_REQ_RES_INFRARED_SD_NUC", "flags": 'UI_IPC_REQF_VALIDATE', "payload": "UiRequestInfraredSdNuc"},
    {"kind": "EMPTY", "snake": "get_user_common_config", "pascal": "GetUserCommonConfig", "msg": "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "set_user_common_config", "pascal": "SetUserCommonConfig", "msg": "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG", "flags": 0, "payload": "UiRequestSetUserCommonConfig"},
    {"kind": "EMPTY", "snake": "get_user_media_config", "pascal": "GetUserMediaConfig", "msg": "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "set_user_media_config", "pascal": "SetUserMediaConfig", "msg": "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG", "flags": 0, "payload": "UiRequestSetUserMediaConfig"},
    {"kind": "EMPTY", "snake": "stop_media_file_play", "pascal": "StopMediaFilePlay", "msg": "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "get_media_file_list", "pascal": "GetMediaFileList", "msg": "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST", "flags": 'UI_IPC_REQF_VALIDATE', "payload": "UiRequestGetMediaFileList"},
    {"kind": "fixed", "snake": "play_adjacent_media_file", "pascal": "PlayAdjacentMediaFile", "msg": "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE", "flags": 0, "payload": "UiRequestPlayAdjacentMediaFile"},
    {"kind": "VAR", "snake": "delete_media_file", "pascal": "DeleteMediaFile", "msg": "MSG_4_REQ_RES_DEL_MEDIA_FILE", "flags": 0, "payload": ""},
    {"kind": "VAR", "snake": "play_media_file", "pascal": "PlayMediaFile", "msg": "MSG_4_REQ_RES_PLAY_MEDIA_FILE", "flags": 0, "payload": ""},
    {"kind": "fixed", "snake": "set_reticle_common_config", "pascal": "SetReticleCommonConfig", "msg": "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG", "flags": 0, "payload": "UiRequestSetReticleCommonConfig"},
    {"kind": "fixed", "snake": "weapon_mark_config_operate", "pascal": "WeaponMarkConfigOperate", "msg": "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG", "flags": 0, "payload": "UiRequestWeaponMarkConfigOperate"},
    {"kind": "fixed", "snake": "weapon_set_reticle_style", "pascal": "WeaponSetReticleStyle", "msg": "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE", "flags": 0, "payload": "UiRequestWeaponSetReticleStyle"},
    {"kind": "fixed", "snake": "weapon_set_reticle_color", "pascal": "WeaponSetReticleColor", "msg": "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR", "flags": 0, "payload": "UiRequestWeaponSetReticleColor"},
    {"kind": "fixed", "snake": "weapon_set_reticle_brightness", "pascal": "WeaponSetReticleBrightness", "msg": "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA", "flags": 0, "payload": "UiRequestWeaponSetReticleBrightness"},
    {"kind": "fixed", "snake": "weapon_set_default_shoot_distance", "pascal": "WeaponSetDefaultShootDistance", "msg": "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE", "flags": 0, "payload": "UiRequestWeaponSetDefaultShootDistance"},
    {"kind": "fixed", "snake": "weapon_operate_shoot_distance", "pascal": "WeaponOperateShootDistance", "msg": "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE", "flags": 0, "payload": "UiRequestWeaponOperateShootDistance"},
    {"kind": "fixed", "snake": "weapon_set_shoot_position", "pascal": "WeaponSetShootPosition", "msg": "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION", "flags": 0, "payload": "UiRequestWeaponSetShootPosition"},
    {"kind": "fixed", "snake": "weapon_set_shoot_zero", "pascal": "WeaponSetShootZero", "msg": "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO", "flags": 0, "payload": "UiRequestWeaponSetShootZero"},
    {"kind": "EMPTY", "snake": "weapon_save_config", "pascal": "WeaponSaveConfig", "msg": "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG", "flags": 0, "payload": ""},
]

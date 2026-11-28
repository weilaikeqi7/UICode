"""9341 主控替身业务状态机与全协议收发处理器。

同时服务：
  1) UnifiedBSHost 的 RG26C 产品 Worker：人工控件、协议日志与帧预览；
  2) 自动化全功能回归用例 (cases/*)：逐项验证 RG26C 的全部通知、请求与响应闭环。
"""

import datetime
import json
import time

import link

# rg_ipc_bridge.c 订阅的全部 26 条入站通知（主控 -> UI）
RG26C_SUBSCRIBED_NOTIFICATIONS = [
    ("MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO", "UiNotificationDeviceInitConfig", "设备初始配置(语言/卫星制式/识别)"),
    ("MSG_4_NOTIFY_RESOURCE_PATH_INFO", "UiNotificationResourcePathInfo", "资源路径(相册/缩略图/分划/翻译)"),
    ("MSG_4_NOTIFY_KEY_EVENT_INFO", "UiNotificationKeyEventInfo", "物理按键事件(inMenu/keyCode)"),
    ("MSG_4_NOTIFY_MAIN_MENU_OPERATE", "UiNotificationMainMenuOperate", "主菜单遥控开关"),
    ("MSG_4_NOTIFY_DIALOG_BOX_DISP", "UiNotificationDialogBoxDisplay", "全局对话框(关机确认/测距提示/撤销)"),
    ("MSG_4_NOTIFY_MAIN_DISPLAY_STATUS", "UiNotificationMainDisplayStatus", "主显示 OLED 状态"),
    ("MSG_4_NOTIFY_VIDEO_ZOOM_INFO", "UiNotificationVideoZoomInfo", "视频变倍倍率"),
    ("MSG_4_NOTIFY_OBSERVE_MODE", "UiNotificationObserveMode", "观察模式(白光/红外/融合)"),
    ("MSG_4_NOTIFY_CAPTURE_STATUS", "UiNotificationCaptureStatus", "拍照状态图标"),
    ("MSG_4_NOTIFY_RECORD_STATUS", "UiNotificationRecordStatus", "录像状态与计时"),
    ("MSG_4_NOTIFY_DEVICE_ABILITY", "UiNotificationDeviceAbility", "设备外设能力裁剪"),
    ("MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO", "UiNotificationPeripheralSelfTestInfo", "外设 7 项自检状态"),
    ("MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO", "UiNotificationPeripheralRealTimeInfo", "SD卡/外电/主电量实时信息"),
    ("MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO", "UiNotificationPeripheralBatteryInfo", "外接电池 1/2 电量"),
    ("MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD", "UiNotificationInfraredBadPixelThreshold", "红外坏点阈值范围与初值"),
    ("MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM", "UiNotificationInfraredBadPixelCount", "红外坏点当前数量"),
    ("MSG_4_NOTIFY_COMPASS_DATA", "UiNotificationCompassData", "电子罗盘姿态(航向/俯仰/横滚)"),
    ("MSG_4_NOTIFY_MAGNETIC_DECLINATION", "UiNotificationInitialMagneticDeclination", "初始磁偏角"),
    ("MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE", "UiNotificationCompassCalibrationScore", "罗盘校准进度与评分"),
    ("MSG_4_NOTIFY_GNSS_DATA", "UiNotificationGnssData", "卫星定位数据(经纬高/高斯)"),
    ("MSG_4_NOTIFY_RANGE_FINDER_STATUS", "UiNotificationRangeFinderStatus", "测距机电源状态"),
    ("MSG_4_NOTIFY_RANGE_DATA", "UiNotificationRangeData", "测距结果(首末双目标)"),
    ("MSG_4_NOTIFY_RANGE_COUNT_DOWN", "UiNotificationRangeCountdown", "连续测距倒计时"),
    ("MSG_4_NOTIFY_PANTILT_HORIZONTAL_RUNNING_STATUS", "UiNotificationPanTiltHorizontalRunningStatus", "云台水平运行状态"),
    ("MSG_4_NOTIFY_PANTILT_VERTICAL_RUNNING_STATUS", "UiNotificationPanTiltVerticalRunningStatus", "云台垂直运行状态"),
    ("MSG_4_NOTIFY_PANTILT_OPERATE_INFO", "UiNotificationPanTiltOperateInfo", "云台按键操作图标状态"),
]

# menu_ctrl.c + playback_ctrl.c 实际发起的全部 45 条出站请求（UI -> 主控）
RG26C_OUTBOUND_REQUESTS = [
    "MSG_4_REQ_RES_EXIT_MENU_MODE",
    "MSG_4_REQ_RES_EXIT_DIALOG_BOX",
    "MSG_4_REQ_RES_SHUTDOWN",
    "MSG_4_REQ_RES_GET_VERSION_INFO",
    "MSG_4_REQ_RES_SET_SYSTEM_TIME",
    "MSG_4_REQ_RES_FORMAT_DISK_PARTITION",
    "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING",
    "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG",
    "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST",
    "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST",
    "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH",
    "MSG_4_REQ_RES_PIP_SWITCH",
    "MSG_4_REQ_RES_VIDEO_ZOOM",
    "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH",
    "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING",
    "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING",
    "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST",
    "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST",
    "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH",
    "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST",
    "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING",
    "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST",
    "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST",
    "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD",
    "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE",
    "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST",
    "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST",
    "MSG_4_REQ_RES_DEL_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE",
    "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY",
    "MSG_4_REQ_RES_WIFI_SWITCH",
    "MSG_4_REQ_RES_GET_WIFI_INFO",
    "MSG_4_REQ_RES_COMPASS_SWITCH",
    "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION",
    "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG",
    "MSG_4_REQ_RES_COMPASS_START_CALIBRATION",
    "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION",
    "MSG_4_REQ_RES_GNSS_SWITCH",
    "MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING",
    "MSG_4_REQ_RES_RANGE_FINDER_OPERATE",
    "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST",
    "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST",
    "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL",
    "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST",
]

# rg_ipc_bridge.c 订阅的全部 9 条响应回调（主控 -> UI）
RG26C_SUBSCRIBED_RESPONSES = [
    "MSG_4_REQ_RES_GET_VERSION_INFO",
    "MSG_4_REQ_RES_GET_WIFI_INFO",
    "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING",
    "MSG_4_REQ_RES_FORMAT_DISK_PARTITION",
    "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING",
    "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST",
    "MSG_4_REQ_RES_DEL_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_MEDIA_FILE",
    "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY",
]

# 请求消息名 -> 定长响应结构体名（变长 GET_VERSION_INFO / GET_WIFI_INFO / GET_MEDIA_FILE_LIST 单独编码）
REQ_TO_RESPONSE_STRUCT = {
    "MSG_4_REQ_RES_LOG_IN_OUT": "UiResponseRegister",
    "MSG_4_REQ_RES_SHUTDOWN": "UiResponseShutdown",
    "MSG_4_REQ_RES_SET_SYSTEM_TIME": "UiResponseSetSystemTime",
    "MSG_4_REQ_RES_FORMAT_DISK_PARTITION": "UiResponseFormatDisk",
    "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING": "UiResponseRestoreFactory",
    "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG": "UiResponseSaveLanguageConfig",
    "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG": "UiResponseGetUserCommonConfig",
    "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG": "UiResponseSetUserCommonConfig",
    "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG": "UiResponseGetUserMediaConfig",
    "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG": "UiResponseSetUserMediaConfig",
    "MSG_4_REQ_RES_EXIT_MENU_MODE": "UiResponseExitMenu",
    "MSG_4_REQ_RES_EXIT_DIALOG_BOX": "UiResponseExitDialogBox",
    "MSG_4_REQ_RES_GET_VIDEO_OUTPUT_PARA": "UiResponseGetVideoOutputParameters",
    "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST": "UiResponseAdjustMainDisplayBrightness",
    "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST": "UiResponseAdjustMainDisplayContrast",
    "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH": "UiResponseAdjustExtendDisplaySwitch",
    "MSG_4_REQ_RES_PIP_SWITCH": "UiResponseAdjustPipSwitch",
    "MSG_4_REQ_RES_VIDEO_ZOOM": "UiResponseAdjustVideoZoom",
    "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE": "UiResponseFreezeVideoInput",
    "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH": "UiResponseAdjustRecognitionSwitch",
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_PARA": "UiResponseGetVideoInputParameters",
    "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING": "UiResponseSwitchMainObserveMode",
    "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING": "UiResponseSwitchPipObserveMode",
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA": "UiResponseGetVideoInputCameraParameters",
    "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING": "UiResponseAdjustDayNight",
    "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST": "UiResponseAdjustCameraBrightness",
    "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST": "UiResponseAdjustCameraContrast",
    "MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST": "UiResponseAdjustCameraSaturation",
    "MSG_4_REQ_RES_CAMERA_HUE_ADJUST": "UiResponseAdjustCameraHue",
    "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH": "UiResponseAdjustFogSwitch",
    "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST": "UiResponseAdjustFogIntensity",
    "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST": "UiResponseAdjustCameraExposure",
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_LOW_LIGHT_PARA": "UiResponseGetVideoInputLowLightParameters",
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA": "UiResponseGetVideoInputInfraredParameters",
    "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING": "UiResponseAdjustInfraredPseudoColor",
    "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST": "UiResponseAdjustInfraredBrightness",
    "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST": "UiResponseAdjustInfraredContrast",
    "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST": "UiResponseInfraredEnhanceImage",
    "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING": "UiResponseInfraredScenarioMode",
    "MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH": "UiResponseInfraredHotspotTrackingSwitch",
    "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE": "UiResponseCaptureMediaFile",
    "MSG_4_REQ_RES_RECORD_MEDIA_FILE": "UiResponseRecordMediaFile",
    "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST": "UiResponseExitPlaybackList",
    "MSG_4_REQ_RES_DEL_MEDIA_FILE": "UiResponseDeleteMediaFile",
    "MSG_4_REQ_RES_PLAY_MEDIA_FILE": "UiResponsePlayMediaFile",
    "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE": "UiResponsePlayAdjacentMediaFile",
    "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY": "UiResponseStopMediaFilePlay",
    "MSG_4_REQ_RES_WIFI_SWITCH": "UiResponseAdjustWifiSwitch",
    "MSG_4_REQ_RES_BLUETOOTH_SWITCH": "UiResponseAdjustBluetoothSwitch",
    "MSG_4_REQ_RES_STAR_FLASH_SWITCH": "UiResponseAdjustStarFlashSwitch",
    "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL": "UiResponseInfraredManualRemoveBadPixel",
    "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD": "UiResponseInfraredSetBadPixelThreshold",
    "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE": "UiResponseInfraredBadPixelOperate",
    "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE": "UiResponseInfraredHotPixelRepair",
    "MSG_4_REQ_RES_INFRARED_SD_NUC": "UiResponseInfraredSdNuc",
    "MSG_4_REQ_RES_COMPASS_SWITCH": "UiResponseAdjustCompassSwitch",
    "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION": "UiResponseSetCompassDeclination",
    "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG": "UiResponseSaveCompassConfig",
    "MSG_4_REQ_RES_COMPASS_START_CALIBRATION": "UiResponseStartCompassCalibration",
    "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION": "UiResponseStopCompassCalibration",
    "MSG_4_REQ_RES_GNSS_SWITCH": "UiResponseAdjustGnssSwitch",
    "MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING": "UiResponseAdjustGnssSystem",
    "MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING": "UiResponseAdjustCoordinateSystem",
    "MSG_4_REQ_RES_RANGE_FINDER_OPERATE": "UiResponseRangeFinderOperate",
    "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST": "UiResponseAdjustRangeFrequency",
    "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST": "UiResponseAdjustRangeDuration",
    "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL": "UiResponsePanTiltMoveControl",
    "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST": "UiResponsePanTiltSpeedControl",
}

# 结构体名 -> 通知消息号映射（覆盖 rg26c 全部 26 条通知）
NOTIFY_STRUCT_TO_MSG = {
    "UiNotificationDeviceInitConfig": "MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO",
    "UiNotificationResourcePathInfo": "MSG_4_NOTIFY_RESOURCE_PATH_INFO",
    "UiNotificationKeyEventInfo": "MSG_4_NOTIFY_KEY_EVENT_INFO",
    "UiNotificationMainMenuOperate": "MSG_4_NOTIFY_MAIN_MENU_OPERATE",
    "UiNotificationDialogBoxDisplay": "MSG_4_NOTIFY_DIALOG_BOX_DISP",
    "UiNotificationMainDisplayStatus": "MSG_4_NOTIFY_MAIN_DISPLAY_STATUS",
    "UiNotificationVideoZoomInfo": "MSG_4_NOTIFY_VIDEO_ZOOM_INFO",
    "UiNotificationObserveMode": "MSG_4_NOTIFY_OBSERVE_MODE",
    "UiNotificationCaptureStatus": "MSG_4_NOTIFY_CAPTURE_STATUS",
    "UiNotificationRecordStatus": "MSG_4_NOTIFY_RECORD_STATUS",
    "UiNotificationDeviceAbility": "MSG_4_NOTIFY_DEVICE_ABILITY",
    "UiNotificationPeripheralSelfTestInfo": "MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO",
    "UiNotificationPeripheralRealTimeInfo": "MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO",
    "UiNotificationPeripheralBatteryInfo": "MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO",
    "UiNotificationInfraredBadPixelThreshold": "MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD",
    "UiNotificationInfraredBadPixelCount": "MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM",
    "UiNotificationCompassData": "MSG_4_NOTIFY_COMPASS_DATA",
    "UiNotificationInitialMagneticDeclination": "MSG_4_NOTIFY_MAGNETIC_DECLINATION",
    "UiNotificationCompassCalibrationScore": "MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE",
    "UiNotificationGnssData": "MSG_4_NOTIFY_GNSS_DATA",
    "UiNotificationRangeFinderStatus": "MSG_4_NOTIFY_RANGE_FINDER_STATUS",
    "UiNotificationRangeData": "MSG_4_NOTIFY_RANGE_DATA",
    "UiNotificationRangeCountdown": "MSG_4_NOTIFY_RANGE_COUNT_DOWN",
    "UiNotificationPanTiltHorizontalRunningStatus": "MSG_4_NOTIFY_PANTILT_HORIZONTAL_RUNNING_STATUS",
    "UiNotificationPanTiltVerticalRunningStatus": "MSG_4_NOTIFY_PANTILT_VERTICAL_RUNNING_STATUS",
    "UiNotificationPanTiltOperateInfo": "MSG_4_NOTIFY_PANTILT_OPERATE_INFO",
}


def make_default_media_library():
    """生成 28 条模拟媒体文件（覆盖 3 页、多种日期与视频/照片类型）。

    前 12 条使用 mock_01.mp4 .. mock_12.mp4，配合 ui/products/rg26c/mock_thumbs
    能真正在缩略图视图解码出 JPG 缩略图。
    """
    items = []
    base_ts = int(datetime.datetime(2026, 11, 24, 10, 0, 0).timestamp())
    for i in range(1, 29):
        if i <= 12:
            name = "mock_%02d.mp4" % i
            mtype = 1
            dur = 68 + (i - 1) * 45
            ts = base_ts + (i - 1) * 3600
        elif i <= 22:
            name = "vid_20261124_%02d.mp4" % i
            mtype = 1
            dur = 120 + i * 10
            ts = base_ts + (i - 1) * 1800
        else:
            name = "pic_20261123_%02d.jpg" % (i - 22)
            mtype = 0
            dur = 0
            ts = int(datetime.datetime(2026, 11, 23, 15, i - 10, 0).timestamp())
        items.append({
            "type": mtype,
            "size": i * 1024 * 1024 + 512 * 1024,
            "duration": dur,
            "createTime": ts,
            "name": name,
        })
    return items


class HostControllerModel(object):
    """9341 主控替身模型：负责组包下发、解析 UI 请求、维护设备态并自动/手动回包。"""

    def __init__(self, sim=None, log_cb=None, stdout_log=True):
        self.sim = sim
        self.log_cb = log_cb
        self.stdout_log = stdout_log

        self.auto_reply = True
        self.closed_loop = True
        self.result_code = 0

        self.version_str = "RG26C_V01.01_HOST"
        self.wifi_ssid = "RG26C_AP_HOST"
        self.wifi_password = "12345678"
        self.wifi_url = "rtsp://192.168.1.1/live"
        self.media_library = make_default_media_library()
        self.playing_file = ""

        self.state = {
            "zoom_value": 1.0,
            "zoom_precision": 1,
            "observe_mode": 0,
            "day_night": 0,
            "recognition": 0,
            "vis_brightness": 50,
            "vis_contrast": 50,
            "vis_fog_sw": 0,
            "vis_fog_strength": 50,
            "ir_brightness": 50,
            "ir_contrast": 50,
            "pseudo_color": 0,
            "bp_threshold": 100,
            "gnss_sw": 1,
            "gnss_sys": 0,
            "compass_sw": 1,
            "declination": 0.0,
            "lang": 0,
            "wifi_sw": 0,
            "range_sw": 0,
            "range_freq": 0,
            "range_dur": 0,
            "pip_sw": 0,
            "ext_disp_sw": 0,
            "disp_brightness": 50,
            "disp_contrast": 50,
            "ptz_h_speed": 103,
            "ptz_v_speed": 103,
            "system_time": "",
            "last_pb_query": {},
        }

        self.records = []
        self.tx_history = []
        self.covered_notify = set()
        self.covered_requests = set()
        self.covered_responses = set()

    def attach(self, sim):
        self.sim = sim

    def reset_media_library(self):
        self.media_library = make_default_media_library()
        self._emit("HANDLE", "重置模拟媒体库 (%d 条)" % len(self.media_library), {})

    def clear_media_library(self):
        self.media_library = []
        self._emit("HANDLE", "清空模拟媒体库 (0 条)", {})

    def _emit(self, direction, summary, detail=None):
        entry = {
            "time": datetime.datetime.now().strftime("%H:%M:%S.%f")[:-3],
            "direction": direction,
            "summary": summary,
            "detail": detail or {},
        }
        self.records.append(entry)
        if len(self.records) > 2000:
            self.records = self.records[-1500:]
        if self.stdout_log:
            extra = ""
            if detail and detail.get("fields"):
                extra = " fields=%s" % detail["fields"]
            elif detail and detail.get("note"):
                extra = " (%s)" % detail["note"]
            print("[%s][%s] %s%s" % (entry["time"], direction, summary, extra), flush=True)
        if self.log_cb is not None:
            try:
                self.log_cb(entry)
            except Exception:
                pass

    # ---------------- 主控 -> UI 下发 ----------------
    def send_notify(self, struct_name, values=None, msg_name=None):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        msg_name = msg_name or NOTIFY_STRUCT_TO_MSG.get(struct_name)
        if not msg_name:
            raise KeyError("no message name for notify struct %s" % struct_name)
        msg_id = link.find_msg(msg_name, exact=True)
        vals = dict(values or {})
        accepted, detail = self.sim.push_struct(struct_name, vals, msg_type=msg_id, strict=True)
        if accepted:
            self.covered_notify.add(msg_name)
        raw_bytes = link.ipc_message_from_body(msg_id, link.pack_struct(struct_name, vals, header=True))
        self._emit(
            "TX->UI" if accepted else "REJECT",
            "%s (0x%08x) ack=%s" % (msg_name, msg_id, "OK" if accepted else detail),
            {
                "msg_name": msg_name,
                "msg_type": "0x%08x" % msg_id,
                "struct": struct_name,
                "fields": vals,
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.format_hex(raw_bytes[4:]),
            },
        )
        return accepted, detail

    def send_resource_paths(self, album="ui/products/rg26c", thumb="mock_thumbs",
                            reticle="reticle", translate="ui/products/rg26c/lang"):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        msg_id, mtext = link.encode_notify_resource_paths(album, thumb, reticle, translate)
        msg_name = "MSG_4_NOTIFY_RESOURCE_PATH_INFO"
        accepted, detail = self.sim.push_raw_frame(msg_id, mtext)
        if accepted:
            self.covered_notify.add(msg_name)
        self._emit(
            "TX->UI" if accepted else "REJECT",
            "%s (0x%08x) ack=%s" % (msg_name, msg_id, "OK" if accepted else detail),
            {
                "msg_name": msg_name,
                "msg_type": "0x%08x" % msg_id,
                "fields": {"album": album, "thumbnail": thumb, "reticle": reticle, "translate": translate},
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.format_hex(mtext),
            },
        )
        return accepted, detail

    def send_response_struct(self, msg_name, struct_name, values=None):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        msg_id = link.find_msg(msg_name, exact=True)
        vals = dict(values or {})
        accepted, detail = self.sim.push_struct(struct_name, vals, msg_type=msg_id, strict=True)
        if accepted:
            self.covered_responses.add(msg_name)
        raw_bytes = link.ipc_message_from_body(msg_id, link.pack_struct(struct_name, vals, header=True))
        self._emit(
            "TX->UI" if accepted else "REJECT",
            "RSP %s (0x%08x) ack=%s" % (msg_name, msg_id, "OK" if accepted else detail),
            {
                "msg_name": msg_name,
                "msg_type": "0x%08x" % msg_id,
                "struct": struct_name,
                "fields": vals,
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.format_hex(raw_bytes[4:]),
            },
        )
        return accepted, detail

    def send_raw_response(self, msg_name, msg_id, mtext, summary_fields):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        accepted, detail = self.sim.push_raw_frame(msg_id, mtext)
        if accepted:
            self.covered_responses.add(msg_name)
        self._emit(
            "TX->UI" if accepted else "REJECT",
            "RSP %s (0x%08x) ack=%s" % (msg_name, msg_id, "OK" if accepted else detail),
            {
                "msg_name": msg_name,
                "msg_type": "0x%08x" % msg_id,
                "fields": summary_fields,
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.format_hex(mtext),
            },
        )
        return accepted, detail

    def send_key(self, key_code, in_menu=1, key_event=1):
        return self.send_notify("UiNotificationKeyEventInfo", {
            "inMenu": in_menu, "keyCode": key_code, "keyEvent": key_event,
        })

    # ---------------- UI -> 主控 收包与处理 ----------------
    def poll_and_handle(self):
        if self.sim is None:
            return []
        frames = self.sim.poll_tx_nonblocking()
        out = []
        for msg_type, mtext in frames:
            out.append(self.handle_tx_frame(msg_type, mtext))
        return out

    def drain_and_handle(self, settle=0.25, timeout=5.0):
        if self.sim is None:
            return []
        out = []
        cur_settle = settle
        for _ in range(5):
            frames = self.sim.drain_tx(settle=cur_settle, timeout=timeout)
            if not frames:
                break
            for mt, raw in frames:
                out.append(self.handle_tx_frame(mt, raw))
            cur_settle = 0.15
        return out

    def _filter_media(self, f):
        """按 UiRequestGetMediaFileList 前缀哨兵语义筛选模拟媒体库。

        与 ui/kit/media_browser/media_paging.c 一致：
          * requestedFileType: -1 表示不限
          * year: <= 2024 (UI_MEDIA_YEAR_ALL) 表示不限，且级联忽略月/日/时/分
          * month: <= 0 表示不限，级联忽略日/时/分
          * day: <= 0 表示不限，级联忽略时/分
          * hour / minute: < 0 表示不限
        """
        req_type = int(f.get("requestedFileType", -1))
        year = int(f.get("year", 2024))
        month = int(f.get("month", 0))
        day = int(f.get("day", 0))
        hour = int(f.get("hour", -1))
        minute = int(f.get("minute", -1))
        matched = []
        for it in self.media_library:
            if req_type >= 0 and it["type"] != req_type:
                continue
            if year > 2024:
                dt = datetime.datetime.fromtimestamp(it["createTime"])
                if dt.year != year:
                    continue
                if month > 0:
                    if dt.month != month:
                        continue
                    if day > 0:
                        if dt.day != day:
                            continue
                        if hour >= 0:
                            if dt.hour != hour:
                                continue
                            if minute >= 0 and dt.minute != minute:
                                continue
            matched.append(it)
        return matched

    def handle_tx_frame(self, msg_type, mtext):
        info = link.decode_tx_request(msg_type, mtext)
        msg_name = info["msg_name"]
        fields = info.get("fields", {})
        self.tx_history.append(info)
        self.covered_requests.add(msg_name)

        raw_payload = info.get("raw_payload") or b""
        log_detail = dict(info)
        log_detail.pop("raw_payload", None)
        log_detail["msg_type"] = "0x%08x" % msg_type
        log_detail["payload_len"] = len(raw_payload)
        log_detail["payload_hex"] = link.format_hex(raw_payload) if raw_payload else "(empty)"

        summary = "%s (0x%08x) len=%d valid=%s" % (msg_name, msg_type, info["data_len"], info["valid_len"])
        if fields:
            summary += " fields=%s" % json.dumps(fields, ensure_ascii=False)
        self._emit("RX<-UI", summary, log_detail)

        note = self._apply_business_logic(msg_name, fields)
        if note:
            self._emit("HANDLE", "%s -> %s" % (msg_name, note), {"note": note, "fields": fields})

        if self.auto_reply:
            self._send_auto_reply(msg_name, fields)

        return info

    def _apply_business_logic(self, msg_name, f):
        if msg_name == "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG":
            self.state["lang"] = f.get("langType", 0)
            return "保存语言配置 langType=%s" % self.state["lang"]
        if msg_name == "MSG_4_REQ_RES_SET_SYSTEM_TIME":
            t = "%04d-%02d-%02d %02d:%02d:%02d" % (
                f.get("year", 0), f.get("month", 0), f.get("day", 0),
                f.get("hour", 0), f.get("minute", 0), f.get("second", 0))
            self.state["system_time"] = t
            return "同步系统时间 %s" % t
        if msg_name == "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING":
            self.state["day_night"] = f.get("mode", 0)
            return "切换日夜模式 mode=%s" % self.state["day_night"]
        if msg_name == "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING":
            self.state["observe_mode"] = f.get("mainObserveMode", 0)
            return "请求切换主观察模式=%s" % self.state["observe_mode"]
        if msg_name == "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH":
            self.state["recognition"] = f.get("sw", 0)
            return "目标识别开关=%s" % self.state["recognition"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST":
            self.state["vis_brightness"] = f.get("brightness", 0)
            return "可见光亮度=%s" % self.state["vis_brightness"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST":
            self.state["vis_contrast"] = f.get("contrast", 0)
            return "可见光对比度=%s" % self.state["vis_contrast"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH":
            self.state["vis_fog_sw"] = f.get("sw", 0)
            return "可见光透雾开关=%s" % self.state["vis_fog_sw"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST":
            self.state["vis_fog_strength"] = f.get("intensity", 0)
            return "可见光透雾强度=%s" % self.state["vis_fog_strength"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST":
            self.state["ir_brightness"] = f.get("brightness", 0)
            return "红外亮度=%s" % self.state["ir_brightness"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST":
            self.state["ir_contrast"] = f.get("contrast", 0)
            return "红外对比度=%s" % self.state["ir_contrast"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING":
            if self.result_code == 0:
                self.state["pseudo_color"] = f.get("mode", 0)
            return "红外伪彩 mode=%s (result=%d)" % (f.get("mode", 0), self.result_code)
        if msg_name == "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD":
            self.state["bp_threshold"] = f.get("threshold", 0)
            return "红外坏点阈值=%s" % self.state["bp_threshold"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE":
            return "红外坏点操作 opType=%s" % f.get("opType", 0)
        if msg_name == "MSG_4_REQ_RES_GNSS_SWITCH":
            self.state["gnss_sw"] = f.get("sw", 0)
            return "GNSS 开关=%s" % self.state["gnss_sw"]
        if msg_name == "MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING":
            self.state["gnss_sys"] = f.get("system", 0)
            return "GNSS 定位系统=%s" % self.state["gnss_sys"]
        if msg_name == "MSG_4_REQ_RES_COMPASS_SWITCH":
            self.state["compass_sw"] = f.get("sw", 0)
            return "罗盘开关=%s" % self.state["compass_sw"]
        if msg_name == "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION":
            self.state["declination"] = f.get("declination", 0.0)
            return "设置磁偏角=%.2f°" % self.state["declination"]
        if msg_name == "MSG_4_REQ_RES_COMPASS_START_CALIBRATION":
            return "开始罗盘校准 method=%s number=%s" % (f.get("method"), f.get("number"))
        if msg_name == "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION":
            return "停止罗盘校准 saveFlag=%s" % f.get("saveFlag")
        if msg_name == "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG":
            return "保存罗盘配置"
        if msg_name == "MSG_4_REQ_RES_WIFI_SWITCH":
            self.state["wifi_sw"] = f.get("sw", 0)
            return "WiFi 开关=%s" % self.state["wifi_sw"]
        if msg_name == "MSG_4_REQ_RES_GET_WIFI_INFO":
            return "查询 WiFi 信息 -> %s" % self.wifi_ssid
        if msg_name == "MSG_4_REQ_RES_GET_VERSION_INFO":
            return "查询软件版本 -> %s" % self.version_str
        if msg_name == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE":
            if f.get("sw", -1) != -1:
                self.state["range_sw"] = f.get("sw")
            return "测距机操作 sw=%s rangeSwitch=%s" % (f.get("sw"), f.get("rangeSwitch"))
        if msg_name == "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST":
            self.state["range_freq"] = f.get("freq", 0)
            return "测距频率=%s" % self.state["range_freq"]
        if msg_name == "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST":
            self.state["range_dur"] = f.get("duration", 0)
            return "测距时长=%s" % self.state["range_dur"]
        if msg_name == "MSG_4_REQ_RES_PIP_SWITCH":
            self.state["pip_sw"] = f.get("sw", 0)
            return "画中画开关=%s" % self.state["pip_sw"]
        if msg_name == "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH":
            self.state["ext_disp_sw"] = f.get("sw", 0)
            return "扩展显示开关=%s" % self.state["ext_disp_sw"]
        if msg_name == "MSG_4_REQ_RES_VIDEO_ZOOM":
            d = f.get("direction", 1)
            cur = self.state["zoom_value"]
            nxt = min(16.0, round(cur + 0.5, 1)) if d == 1 else max(1.0, round(cur - 0.5, 1))
            self.state["zoom_value"] = nxt
            return "变倍请求 direction=%d -> x%.1f" % (d, nxt)
        if msg_name == "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST":
            self.state["disp_brightness"] = f.get("brightness", 0)
            return "主显示亮度=%s" % self.state["disp_brightness"]
        if msg_name == "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST":
            self.state["disp_contrast"] = f.get("contrast", 0)
            return "主显示对比度=%s" % self.state["disp_contrast"]
        if msg_name == "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL":
            return "云台运动 direction=%s ctrlType=%s" % (f.get("direction"), f.get("ctrlType"))
        if msg_name == "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST":
            if f.get("direction") == 0:
                self.state["ptz_h_speed"] = f.get("ctrlType", 0)
            else:
                self.state["ptz_v_speed"] = f.get("ctrlType", 0)
            return "云台速率 direction=%s speed=%s" % (f.get("direction"), f.get("ctrlType"))
        if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
            self.state["last_pb_query"] = dict(f)
            return "查询媒体列表 start=%s count=%s type=%s" % (
                f.get("startIndex", 0), f.get("requestCount", 12), f.get("requestedFileType", -1))
        if msg_name == "MSG_4_REQ_RES_PLAY_MEDIA_FILE":
            self.playing_file = f.get("fileName", "")
            return "播放媒体文件 %s" % self.playing_file
        if msg_name == "MSG_4_REQ_RES_DEL_MEDIA_FILE":
            fn = f.get("fileName", "")
            if self.result_code == 0:
                self.media_library = [m for m in self.media_library if m["name"] != fn]
            return "删除媒体文件 %s (剩余 %d 条)" % (fn, len(self.media_library))
        if msg_name == "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE":
            return "切换相邻媒体 direction=%s" % f.get("direction")
        if msg_name == "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY":
            self.playing_file = ""
            return "停止媒体播放"
        if msg_name in ("MSG_4_REQ_RES_EXIT_MENU_MODE", "MSG_4_REQ_RES_EXIT_DIALOG_BOX",
                        "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST", "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING",
                        "MSG_4_REQ_RES_FORMAT_DISK_PARTITION", "MSG_4_REQ_RES_SHUTDOWN"):
            return "执行 %s" % msg_name
        return ""

    def _send_auto_reply(self, msg_name, f):
        res = int(self.result_code)
        res_u8 = res & 0xFF

        if msg_name == "MSG_4_REQ_RES_GET_VERSION_INFO":
            msg_id, mtext = link.encode_rsp_version(res_u8, self.version_str)
            self.send_raw_response(msg_name, msg_id, mtext, {"result": res_u8, "version": self.version_str})
            return

        if msg_name == "MSG_4_REQ_RES_GET_WIFI_INFO":
            msg_id, mtext = link.encode_rsp_wifi(res_u8, self.wifi_ssid, self.wifi_password, self.wifi_url)
            self.send_raw_response(msg_name, msg_id, mtext, {
                "result": res_u8, "ssid": self.wifi_ssid, "password": self.wifi_password, "url": self.wifi_url,
            })
            return

        if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
            matched = self._filter_media(f)
            start = max(0, int(f.get("startIndex", 0)))
            count = max(0, min(12, int(f.get("requestCount", 12))))
            page_items = matched[start:start + count] if res == 0 else []
            msg_id, mtext = link.encode_rsp_media_list(res_u8, len(matched), page_items)
            self.send_raw_response(msg_name, msg_id, mtext, {
                "result": res_u8, "totalCount": len(matched), "fileCount": len(page_items),
                "names": [it["name"] for it in page_items],
            })
            return

        rsp_struct = REQ_TO_RESPONSE_STRUCT.get(msg_name)
        if rsp_struct:
            vals = {}
            if rsp_struct == "UiResponseRangeFinderOperate":
                vals["result"] = max(-128, min(127, res))
            elif rsp_struct in ("UiResponsePanTiltMoveControl", "UiResponsePanTiltSpeedControl"):
                vals["direction"] = f.get("direction", 0)
                vals["ctrlType"] = f.get("ctrlType", 0)
                vals["result"] = res_u8
            elif rsp_struct == "UiResponseInfraredBadPixelOperate":
                vals["result"] = res_u8
                vals["opType"] = f.get("opType", 0)
            elif rsp_struct == "UiResponseRecordMediaFile":
                vals["recordSwitch"] = f.get("recordSwitch", 0)
                vals["result"] = res_u8
            else:
                vals["result"] = res_u8
            self.send_response_struct(msg_name, rsp_struct, vals)

        if not self.closed_loop:
            return

        # 异步状态闭环联动通知
        if msg_name == "MSG_4_REQ_RES_VIDEO_ZOOM":
            self.send_notify("UiNotificationVideoZoomInfo", {
                "zoomValue": self.state["zoom_value"],
                "precision": self.state["zoom_precision"],
            })
        elif msg_name == "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING":
            self.send_notify("UiNotificationObserveMode", {
                "mainScreenMode": f.get("mainObserveMode", 0),
                "pipMode": self.state["pip_sw"],
            })
        elif msg_name == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE" and f.get("sw", -1) != -1:
            self.send_notify("UiNotificationRangeFinderStatus", {"state": 1 if f.get("sw") else 0})
        elif msg_name == "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL":
            direction = f.get("direction", 0)
            ctrl_type = f.get("ctrlType", 0)
            if direction == 0:
                self.send_notify("UiNotificationPanTiltHorizontalRunningStatus", {"state": ctrl_type})
            else:
                self.send_notify("UiNotificationPanTiltVerticalRunningStatus", {"state": ctrl_type})
        elif msg_name == "MSG_4_REQ_RES_COMPASS_START_CALIBRATION":
            self.send_notify("UiNotificationCompassCalibrationScore", {
                "score": 255, "totalPoints": 100, "calibratedPoints": 40,
            })

    def coverage_summary(self):
        return {
            "notify_done": len(self.covered_notify),
            "notify_total": len(RG26C_SUBSCRIBED_NOTIFICATIONS),
            "notify_missing": [n for n, _, _ in RG26C_SUBSCRIBED_NOTIFICATIONS if n not in self.covered_notify],
            "req_done": len([r for r in RG26C_OUTBOUND_REQUESTS if r in self.covered_requests]),
            "req_total": len(RG26C_OUTBOUND_REQUESTS),
            "req_missing": [r for r in RG26C_OUTBOUND_REQUESTS if r not in self.covered_requests],
            "rsp_done": len([r for r in RG26C_SUBSCRIBED_RESPONSES if r in self.covered_responses]),
            "rsp_total": len(RG26C_SUBSCRIBED_RESPONSES),
            "rsp_missing": [r for r in RG26C_SUBSCRIBED_RESPONSES if r not in self.covered_responses],
        }

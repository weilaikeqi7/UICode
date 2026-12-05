"""BS7535 9341 主控替身业务状态机与全协议收发处理器。"""

import datetime
import importlib.util
import json
import math
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
_RG26C_HOST = os.path.abspath(os.path.join(HERE, "..", "rg26c_host"))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
if _RG26C_HOST not in sys.path:
    sys.path.append(_RG26C_HOST)

_rg_spec = importlib.util.spec_from_file_location(
    "_rg26c_host_model", os.path.join(_RG26C_HOST, "host_model.py")
)
_rg_model = importlib.util.module_from_spec(_rg_spec)
_rg_spec.loader.exec_module(_rg_model)
import link                     # noqa: E402

# bs_ipc_bridge.c 订阅的全部 28 条入站通知（主控 -> UI）
BS7535_SUBSCRIBED_NOTIFICATIONS = [
    ("MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO", "UiNotificationDeviceInitConfig", "设备初始配置(语言/热追踪/识别)"),
    ("MSG_4_NOTIFY_RESOURCE_PATH_INFO", "UiNotificationResourcePathInfo", "资源路径(相册/缩略图/分划/翻译)"),
    ("MSG_4_NOTIFY_KEY_EVENT_INFO", "UiNotificationKeyEventInfo", "物理按键事件(inMenu/keyCode)"),
    ("MSG_4_NOTIFY_MAIN_MENU_OPERATE", "UiNotificationMainMenuOperate", "主菜单遥控开关/ESC/全关"),
    ("MSG_4_NOTIFY_DIALOG_BOX_DISP", "UiNotificationDialogBoxDisplay", "全局对话框(关机确认/撤销)"),
    ("MSG_4_NOTIFY_RETICLE_OVERALL_INFO", "UiNotificationReticleOverallInfo", "分划板总体配置"),
    ("MSG_4_NOTIFY_RETICLE_INFO_UPDATING", "UiNotificationReticleInfoUpdate", "分划板叠加裁剪更新(变长)"),
    ("MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH", "UiNotificationOsdShowSwitch", "OSD 信息叠加与日期时间显隐(-1不变)"),
    ("MSG_4_NOTIFY_VIDEO_ZOOM_INFO", "UiNotificationVideoZoomInfo", "视频变倍倍率"),
    ("MSG_4_NOTIFY_VIDEO_OUTPUT_FREEZING", "UiNotificationVideoOutputFreezing", "图像冻结开关"),
    ("MSG_4_NOTIFY_OBSERVE_MODE", "UiNotificationObserveMode", "主画面/画中画观察模式"),
    ("MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE", "UiNotificationInfraredPseudoColorMode", "红外伪彩模式(0..14)"),
    ("MSG_4_NOTIFY_CAPTURE_STATUS", "UiNotificationCaptureStatus", "拍照状态提示"),
    ("MSG_4_NOTIFY_RECORD_STATUS", "UiNotificationRecordStatus", "录像状态计时"),
    ("MSG_4_NOTIFY_MEDIA_FILE_PLAY_OPERATE", "UiNotificationMediaFilePlayOperate", "主控强制停止全屏回放"),
    ("MSG_4_NOTIFY_DEVICE_ABILITY", "UiNotificationDeviceAbility", "设备外设硬件能力裁剪"),
    ("MSG_4_NOTIFY_DEVICE_STATUS", "UiNotificationDeviceStatus", "无线状态(WiFi/蓝牙/星闪 -1不变)"),
    ("MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO", "UiNotificationPeripheralSelfTestInfo", "外设 6 项开机自检状态"),
    ("MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO", "UiNotificationPeripheralRealTimeInfo", "SD卡剩余容量与电池电量"),
    ("MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD", "UiNotificationInfraredBadPixelThreshold", "红外坏点阈值范围与初值"),
    ("MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM", "UiNotificationInfraredBadPixelCount", "红外坏点数量"),
    ("MSG_4_NOTIFY_INFRARED_HOT_PIXEL_REPAIRED_CORRECTED_VALUE", "UiNotificationInfraredHotPixelRepairCorrection", "热像素修复值"),
    ("MSG_4_NOTIFY_COMPASS_DATA", "UiNotificationCompassData", "电子罗盘姿态(航向/俯仰/横滚)"),
    ("MSG_4_NOTIFY_MAGNETIC_DECLINATION", "UiNotificationInitialMagneticDeclination", "初始磁偏角"),
    ("MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE", "UiNotificationCompassCalibrationScore", "罗盘 24 点校准进度与得分"),
    ("MSG_4_NOTIFY_RANGE_FINDER_STATUS", "UiNotificationRangeFinderStatus", "测距机电源开关状态"),
    ("MSG_4_NOTIFY_RANGE_DATA", "UiNotificationRangeData", "测距距离读数(单/双目标)"),
    ("MSG_4_NOTIFY_RANGE_COUNT_DOWN", "UiNotificationRangeCountdown", "测距冷却倒计时"),
]

# BS7535 UI -> 主控 出站请求清单（与 ui/products/bs7535 源码 ui_ipc_send_* 一一对应）
BS7535_OUTBOUND_REQUESTS = [
    "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG",
    "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG",
    "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG",
    "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG",
    "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE",
    "MSG_4_REQ_RES_RECORD_MEDIA_FILE",
    "MSG_4_REQ_RES_EXIT_MENU_MODE",
    "MSG_4_REQ_RES_EXIT_DIALOG_BOX",
    "MSG_4_REQ_RES_SHUTDOWN",
    "MSG_4_REQ_RES_GET_VERSION_INFO",
    "MSG_4_REQ_RES_GET_WIFI_INFO",
    "MSG_4_REQ_RES_SET_SYSTEM_TIME",
    "MSG_4_REQ_RES_FORMAT_DISK_PARTITION",
    "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING",
    "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG",
    "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST",
    "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST",
    "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH",
    "MSG_4_REQ_RES_PIP_SWITCH",
    "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING",
    "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING",
    "MSG_4_REQ_RES_VIDEO_ZOOM",
    "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE",
    "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH",
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA",
    "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING",
    "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST",
    "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST",
    "MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST",
    "MSG_4_REQ_RES_CAMERA_HUE_ADJUST",
    "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH",
    "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST",
    "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST",
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA",
    "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING",
    "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST",
    "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST",
    "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST",
    "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING",
    "MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH",
    "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA",
    "MSG_4_REQ_RES_INFRARED_SD_NUC",
    "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL",
    "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD",
    "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE",
    "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE",
    "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA",
    "MSG_4_REQ_RES_COMPASS_SWITCH",
    "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION",
    "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG",
    "MSG_4_REQ_RES_COMPASS_START_CALIBRATION",
    "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION",
    "MSG_4_REQ_RES_RANGE_FINDER_OPERATE",
    "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST",
    "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST",
    "MSG_4_REQ_RES_WIFI_SWITCH",
    "MSG_4_REQ_RES_BLUETOOTH_SWITCH",
    "MSG_4_REQ_RES_STAR_FLASH_SWITCH",
    "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG",
    "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA",
    "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG",
    "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE",
    "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE",
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION",
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO",
    "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST",
    "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST",
    "MSG_4_REQ_RES_DEL_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE",
    "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY",
]

# bs_ipc_bridge.c 订阅的全部 23 条响应回调
BS7535_SUBSCRIBED_RESPONSES = [
    "MSG_4_REQ_RES_GET_VERSION_INFO",
    "MSG_4_REQ_RES_GET_WIFI_INFO",
    "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG",
    "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG",
    "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE",
    "MSG_4_REQ_RES_RECORD_MEDIA_FILE",
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA",
    "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA",
    "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA",
    "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA",
    "MSG_4_REQ_RES_INFRARED_SD_NUC",
    "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA",
    "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG",
    "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG",
    "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE",
    "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE",
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION",
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO",
    "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST",
    "MSG_4_REQ_RES_DEL_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_MEDIA_FILE",
    "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY",
]

NOTIFY_STRUCT_TO_MSG = dict(_rg_model.NOTIFY_STRUCT_TO_MSG)
NOTIFY_STRUCT_TO_MSG.update({
    "UiNotificationReticleOverallInfo": "MSG_4_NOTIFY_RETICLE_OVERALL_INFO",
    "UiNotificationOsdShowSwitch": "MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH",
    "UiNotificationVideoOutputFreezing": "MSG_4_NOTIFY_VIDEO_OUTPUT_FREEZING",
    "UiNotificationInfraredPseudoColorMode": "MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE",
    "UiNotificationDeviceStatus": "MSG_4_NOTIFY_DEVICE_STATUS",
    "UiNotificationInfraredHotPixelRepairCorrection": "MSG_4_NOTIFY_INFRARED_HOT_PIXEL_REPAIRED_CORRECTED_VALUE",
    "UiNotificationMediaFilePlayOperate": "MSG_4_NOTIFY_MEDIA_FILE_PLAY_OPERATE",
})

REQ_TO_RESPONSE_STRUCT = dict(_rg_model.REQ_TO_RESPONSE_STRUCT)
REQ_TO_RESPONSE_STRUCT.update({
    "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA": "UiResponseGetPeripheralInfraredModuleParameters",
    "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA": "UiResponseGetPeripheralCompassParameters",
    "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG": "UiResponseSetReticleCommonConfig",
    "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG": "UiResponseWeaponMarkConfigOperate",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE": "UiResponseWeaponSetReticleStyle",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR": "UiResponseWeaponSetReticleColor",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA": "UiResponseWeaponSetReticleBrightness",
    "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG": "UiResponseWeaponSaveConfig",
    "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE": "UiResponseWeaponSetDefaultShootDistance",
    "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE": "UiResponseWeaponOperateShootDistance",
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION": "UiResponseWeaponSetShootPosition",
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO": "UiResponseWeaponSetShootZero",
})


def make_default_reticle_profiles():
    """生成 BS7535 模拟分划板配置（G1..G4 基础方案，可按需扩展到 20 把武器 × 20 档距离）。"""
    presets = [
        (1, 1, 1, [100, 200, 300, 500]),
        (2, 2, 1, [150, 300, 600]),
        (3, 3, 2, [100, 250, 400]),
        (4, 4, 1, [200, 500, 800]),
    ]
    weapons = []
    for style, color, def_idx, dists in presets:
        weapons.append({
            "style": style,
            "color": color,
            "default_dist_idx": def_idx,
            "items": [
                {"dist": d, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0}
                for d in dists
            ],
        })
    return {
        "gun_count": 4,
        "style_count": 6,
        "color_count": 5,
        "visible": 1,
        "rotate": 0,
        "luma_auto": 1,
        "manual_luma": 60,
        "ballistic": 1,
        "default_weapon": 1,
        "cur_weapon": 1,
        "max_dist_count": 20,
        "weapons": weapons,
    }


def make_bs7535_media_library():
    """生成 BS7535 模拟媒体库（28 条，含视频/照片/音频，当日日期预填充以支持今天时间筛选）。

    * 1..8  : mock_01.mp4 .. mock_08.mp4 (视频, 前4条在今天, 对应 mock_01..08.jpg 5:4 缩略图)
    * 9..12 : mock_09.jpg .. mock_12.jpg (照片, 当天/昨天, 对应 mock_09..12.jpg 缩略图)
    * 13..20: vid_recent_01..08.mp4 (近期视频)
    * 21..24: pic_recent_01..04.jpg (近期照片)
    * 25..28: aud_01..04.wav (音频条目, 验证 Type=Audio 筛选与 AUD 标签)
    """
    now = datetime.datetime.now().replace(second=0, microsecond=0)
    today_base = now
    yday_base = now - datetime.timedelta(days=1)
    items = []
    for i in range(1, 29):
        if i <= 8:
            name = "mock_%02d.mp4" % i
            mtype = 1
            dur = 68 + (i - 1) * 45
            dt = (today_base - datetime.timedelta(hours=i - 1)) if i <= 4 else (yday_base - datetime.timedelta(hours=i - 5))
        elif i <= 12:
            name = "mock_%02d.jpg" % i
            mtype = 0
            dur = 0
            dt = (today_base - datetime.timedelta(hours=i - 7)) if i <= 10 else (yday_base - datetime.timedelta(hours=i - 9))
        elif i <= 20:
            idx = i - 12
            name = "vid_recent_%02d.mp4" % idx
            mtype = 1
            dur = 120 + idx * 15
            dt = now - datetime.timedelta(days=2 + idx // 3, hours=idx % 5)
        elif i <= 24:
            idx = i - 20
            name = "pic_recent_%02d.jpg" % idx
            mtype = 0
            dur = 0
            dt = now - datetime.timedelta(days=3 + idx // 2, hours=idx)
        else:
            idx = i - 24
            name = "aud_%02d.wav" % idx
            mtype = 2
            dur = 45 * idx
            dt = (today_base - datetime.timedelta(hours=idx)) if idx <= 2 else (yday_base - datetime.timedelta(hours=idx))
        items.append({
            "type": mtype,
            "size": i * 1024 * 1024 + 512 * 1024,
            "duration": dur,
            "createTime": int(dt.timestamp()),
            "name": name,
        })
    return items


class BsHostControllerModel(object):
    """BS7535 9341 主控替身模型：组包下发、解析请求并自动/手动回包。"""

    def __init__(self, sim=None, log_cb=None, stdout_log=True):
        self.sim = sim
        self.log_cb = log_cb
        self.stdout_log = stdout_log

        self.auto_reply = True
        self.closed_loop = True
        self.result_code = 0
        self.live_sensor_sim = False

        self.version_str = "BS7535_V01.01_HOST"
        self.wifi_ssid = "BS7535_AP_HOST"
        self.wifi_password = "12345678"
        self.wifi_url = "rtsp://192.168.1.1/live"
        self.media_library = make_bs7535_media_library()
        self.reticle = make_default_reticle_profiles()
        self.playing_file = ""

        self.state = {
            "lang": 0,
            "zoom_value": 1.0,
            "zoom_precision": 1,
            "standby_timeout": 300,
            "shutdown_timeout": 0,
            "distance_unit": 0,
            "show_datetime": 1,
            "battery_percent": 86,
            "battery_display_mode": 1,
            "burst_count": 1,
            "max_record_sec": 300,
            "rav_sw": 0,
            "rav_dur": 10,
            "mic_sw": 0,
            "main_mode": 2,
            "pip_mode": 1,
            "pip_sw": 0,
            "extend_sw": 0,
            "freeze_sw": 0,
            "recog_sw": 0,
            "main_bri": 75,
            "main_con": 50,
            "cam_mode": 0,
            "cam_bri": 50,
            "cam_con": 50,
            "cam_sat": 50,
            "cam_hue": 50,
            "fog_sw": 0,
            "fog_str": 40,
            "ae_auto": 1,
            "exposure_us": 10000,
            "min_exposure_us": 100,
            "max_exposure_us": 33000,
            "pseudo_color": 0,
            "pseudo_color_count": 15,
            "ir_brightness": 50,
            "ir_contrast": 50,
            "ir_enhance": 5,
            "ir_scenario": 0,
            "ir_hotspot": 0,
            "nuc_op": 0,
            "ir_cap": {
                "supportsManualNuc": 1,
                "supportsAutoNuc": 1,
                "supportsTwoPointNuc": 1,
                "supportsManualBadPixelRemoval": 1,
                "supportsAutoBadPixelRemoval": 1,
                "supportsHotPixelRepair": 1,
            },
            "compass_cap": {
                "supportsManualCalibration": 1,
                "supportsCalibrationEvaluation": 1,
                "supportsSampleCountDuringCalibration": 1,
            },
            "wifi_sw": 1,
            "bt_sw": 1,
            "sle_sw": 0,
            "sd_percent": 62,
            "sd_avail_gb": 30.1,
            "ext_power": 0,
            "range_sw": 0,
            "range_freq": 0,
            "range_dur": 60,
            "bad_pixel_count": 5,
            "bad_pixel_thresh": 120,
            "hot_pixel_val": 12,
            "compass_sw": 1,
            "yaw": 358.0,
            "pitch": 1.5,
            "roll": -2.0,
            "declination": 2.5,
            "system_time": "",
            "last_pb_query": {},
        }

        self.calib_sim = {"active": False, "points": 0, "total": 24, "score": 0, "last_ts": 0.0}
        self.lrf_sim = {"active": False, "countdown": 0, "continuous": False, "step": 0, "last_ts": 0.0}
        self.selftest_sim = {"active": False, "idx": 0, "items": [0, 0, 0, 0, 0, 0, 0], "last_ts": 0.0}
        # 拍照模拟：收到拍照请求后 0.8s 内推送「开始」，随后推送「结束」（协议 0x02060000 action 1/0）。
        self.capture_sim = {"active": False, "end_ts": 0.0, "elapsed": 0.0}
        # 录像模拟：录制期间每秒推送录制秒数（协议 0x02060001 countUpTime>=0），停止推送 -1。
        self.record_sim = {"active": False, "start_ts": 0.0, "last_sec": -1, "last_ts": 0.0}
        self._sensor_phase = 0
        self._sensor_last_ts = 0.0

        self.records = []
        self.tx_history = []
        self.covered_notify = set()
        self.covered_requests = set()
        self.covered_responses = set()

    def attach(self, sim):
        self.sim = sim
        if sim is None:
            self.capture_sim["active"] = False
            self.record_sim["active"] = False
            self.record_sim["last_sec"] = -1

    def reset_media_library(self):
        self.media_library = make_bs7535_media_library()
        self._emit("HANDLE", "重置模拟媒体库 (%d 条, 含视频/照片/音频及当日记录)" % len(self.media_library), {})

    def clear_media_library(self):
        self.media_library = []
        self._emit("HANDLE", "清空模拟媒体库 (0 条)", {})

    def reset_reticle_profiles(self):
        self.reticle = make_default_reticle_profiles()
        self._emit("HANDLE", "重置分划板模拟数据 (4 枪 / 6 样式 / 5 颜色)", {})

    def start_selftest_sim(self):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        self.selftest_sim = {
            "active": True,
            "idx": 0,
            "items": [0, 0, 0, 0, 0, 0, 0],
            "last_ts": time.monotonic(),
        }
        return self.send_notify("UiNotificationPeripheralSelfTestInfo", {
            "selfCheckState": 0, "selfItem": list(self.selftest_sim["items"]), "reserved": 0,
        })

    def send_initial_mock_snapshot(self, album="ui/products/bs7535", thumb="mock_thumbs",
                                   reticle="reticle", translate="ui/products/bs7535/lang",
                                   start_selftest=False):
        """建立连接后一次性推送全量模拟硬件基线，确保每个页面都有可测模拟数据。"""
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        self.send_resource_paths(album=album, thumb=thumb, reticle=reticle, translate=translate)
        self.send_notify("UiNotificationDeviceAbility", {
            "cameraVideoInputCount": 1,
            "lowLightVideoInputCount": 0,
            "infraredVideoInputCount": 1,
            "remoteVideoInputCount": 0,
            "mcfVideoInputCount": 1,
            "mainDisplayCount": 1,
            "extendedDisplayCount": 1,
            "remoteDisplayCount": 0,
            "audioInputCount": 1,
            "audioOutputCount": 1,
            "usbCount": 1,
            "wifiCount": 1,
            "bleCount": 1,
            "sleCount": 1,
            "compassCount": 1,
            "gnssCount": 0,
            "rangeFinderCount": 1,
            "panTiltCount": 0,
        })
        self.send_notify("UiNotificationDeviceStatus", {
            "wifi": int(self.state["wifi_sw"]),
            "bluetooth": int(self.state["bt_sw"]),
            "sle": int(self.state["sle_sw"]),
        })
        self.send_notify("UiNotificationPeripheralRealTimeInfo", {
            "sdPercent": int(self.state["sd_percent"]),
            "externalPower": int(self.state["ext_power"]),
            "batteryPercent": int(self.state["battery_percent"]),
            "sdAvailableGB": float(self.state["sd_avail_gb"]),
        })
        self.send_notify("UiNotificationObserveMode", {
            "mainScreenMode": int(self.state["main_mode"]),
            "pipMode": int(self.state["pip_mode"]),
        })
        self.send_notify("UiNotificationInfraredPseudoColorMode", {
            "mode": int(self.state["pseudo_color"]),
        })
        self.send_notify("UiNotificationVideoZoomInfo", {
            "zoomValue": float(self.state["zoom_value"]),
            "precision": int(self.state["zoom_precision"]),
        })
        self.send_notify("UiNotificationCompassData", {
            "yaw": float(self.state["yaw"]),
            "pitch": float(self.state["pitch"]),
            "roll": float(self.state["roll"]),
        })
        self.send_notify("UiNotificationInitialMagneticDeclination", {
            "magneticDeclination": float(self.state["declination"]),
        })
        self.send_notify("UiNotificationInfraredBadPixelThreshold", {
            "minValue": 0,
            "maxValue": 1000,
            "defaultValue": int(self.state["bad_pixel_thresh"]),
        })
        self.send_notify("UiNotificationInfraredBadPixelCount", {
            "badPixelCount": int(self.state["bad_pixel_count"]),
        })
        self.send_notify("UiNotificationInfraredHotPixelRepairCorrection", {
            "value": int(self.state["hot_pixel_val"]),
        })
        self.send_reticle_overall()
        self.send_notify("UiNotificationOsdShowSwitch", {
            "all": 1,
            "datetime": int(self.state["show_datetime"]),
        })
        if start_selftest:
            self.start_selftest_sim()

    def tick_simulations(self, now_ts=None):
        """周期驱动罗盘 24 点校准、测距连测倒计时、逐步自检与可选实时姿态。"""
        if self.sim is None or not self.closed_loop:
            return False
        now = time.monotonic() if now_ts is None else float(now_ts)
        changed = False

        if self.calib_sim["active"] and (now - self.calib_sim["last_ts"]) >= 0.45:
            self.calib_sim["last_ts"] = now
            tot = max(1, int(self.calib_sim["total"]))
            pts = min(tot, int(self.calib_sim["points"]) + 2)
            self.calib_sim["points"] = pts
            done = pts >= tot
            score = 92 if done else 255
            self.calib_sim["score"] = score
            self.send_notify("UiNotificationCompassCalibrationScore", {
                "score": score,
                "totalPoints": tot,
                "calibratedPoints": pts,
            })
            ang = (pts * 15) % 360
            self.state["yaw"] = float(ang)
            self.state["pitch"] = round(6.0 * math.sin(pts * 0.4), 1)
            self.state["roll"] = round(10.0 * math.cos(pts * 0.4), 1)
            self.send_notify("UiNotificationCompassData", {
                "yaw": self.state["yaw"],
                "pitch": self.state["pitch"],
                "roll": self.state["roll"],
            })
            if done:
                self.calib_sim["active"] = False
            changed = True

        if self.lrf_sim["active"] and (now - self.lrf_sim["last_ts"]) >= 1.0:
            self.lrf_sim["last_ts"] = now
            if self.state["range_sw"]:
                st_idx = int(self.lrf_sim["step"])
                self.lrf_sim["step"] = st_idx + 1
                jitter = (st_idx % 5) * 1.2 - 2.4
                self.send_notify("UiNotificationRangeData", {
                    "targetCount": 2,
                    "hasLocation": 0,
                    "firstDistance": round(1000.0 + jitter, 1),
                    "lastDistance": round(1240.0 + jitter * 1.5, 1),
                })
                if not self.lrf_sim["continuous"] and int(self.lrf_sim["countdown"]) > 0:
                    self.lrf_sim["countdown"] = max(0, int(self.lrf_sim["countdown"]) - 1)
                    self.send_notify("UiNotificationRangeCountdown", {
                        "countDown": int(self.lrf_sim["countdown"]),
                    })
                    if self.lrf_sim["countdown"] == 0:
                        self.lrf_sim["active"] = False
                elif int(self.state["range_freq"]) == 0 and int(self.state["range_dur"]) == 0:
                    self.lrf_sim["active"] = False
                changed = True
            else:
                self.lrf_sim["active"] = False

        if self.selftest_sim["active"] and (now - self.selftest_sim["last_ts"]) >= 0.6:
            self.selftest_sim["last_ts"] = now
            idx = int(self.selftest_sim["idx"])
            if idx < 6:
                self.selftest_sim["items"][idx] = 1
                self.selftest_sim["idx"] = idx + 1
                done = self.selftest_sim["idx"] >= 6
                self.send_notify("UiNotificationPeripheralSelfTestInfo", {
                    "selfCheckState": 1 if done else 0,
                    "selfItem": list(self.selftest_sim["items"]),
                    "reserved": 0,
                })
                if done:
                    self.selftest_sim["active"] = False
                changed = True
            else:
                self.selftest_sim["active"] = False

        if self.live_sensor_sim and not self.calib_sim["active"] and (now - self._sensor_last_ts) >= 0.8:
            self._sensor_last_ts = now
            self._sensor_phase = (self._sensor_phase + 1) % 360
            ph = self._sensor_phase * 0.12
            self.state["yaw"] = round((self.state["yaw"] + 1.5) % 360.0, 1)
            self.state["pitch"] = round(4.5 * math.sin(ph), 1)
            self.state["roll"] = round(8.0 * math.cos(ph), 1)
            self.send_notify("UiNotificationCompassData", {
                "yaw": self.state["yaw"],
                "pitch": self.state["pitch"],
                "roll": self.state["roll"],
            })
            changed = True

        # 拍照模拟：开始后 0.8s 推送结束（action=0），图标随通知显示/隐藏。
        if self.capture_sim["active"] and (now - self.capture_sim["end_ts"]) >= 0.8:
            self.capture_sim["active"] = False
            self.send_notify("UiNotificationCaptureStatus", {"action": 0})
            changed = True

        # 录像模拟：录制期间每秒推送已录制秒数，countUpTime>=0 表示录制中。
        # 按 start_ts + (last_sec + 1) 计算下一秒阈值，避免 300ms 轮询抖动导致漏秒或漂移。
        if self.record_sim["active"]:
            elapsed = max(0, int(now - self.record_sim["start_ts"]))
            if elapsed > self.record_sim["last_sec"]:
                self.record_sim["last_sec"] = elapsed
                self.record_sim["last_ts"] = now
                self.send_notify("UiNotificationRecordStatus", {"countUpTime": elapsed})
                changed = True

        return changed

    def _stop_record_sim(self):
        """结束录像模拟并按协议推送停止通知（0x02060001 countUpTime<0）。"""
        self.record_sim["active"] = False
        self.record_sim["last_sec"] = -1
        self.send_notify("UiNotificationRecordStatus", {"countUpTime": -1})

    def _start_capture_sim(self):
        """拍照模拟：立即推送开始，0.8s 后由 tick_simulations 推送结束。"""
        now = time.monotonic()
        self.capture_sim["active"] = True
        self.capture_sim["end_ts"] = now
        self.send_notify("UiNotificationCaptureStatus", {"action": 1})

    def _start_record_sim(self):
        """录像模拟：立即推送 0 秒，之后每秒推送已录制秒数。"""
        now = time.monotonic()
        self.record_sim["active"] = True
        self.record_sim["start_ts"] = now
        self.record_sim["last_sec"] = 0
        self.record_sim["last_ts"] = now
        self.send_notify("UiNotificationRecordStatus", {"countUpTime": 0})

    def _cur_weapon(self, w_idx1=None):
        weapons = self.reticle["weapons"]
        idx1 = max(1, min(20, int(w_idx1 or self.reticle["cur_weapon"])))
        while len(weapons) < idx1:
            weapons.append({
                "style": 1,
                "color": 1,
                "default_dist_idx": 1,
                "items": [{"dist": d, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0} for d in (100, 200, 300)],
            })
        return idx1, weapons[idx1 - 1]

    def send_reticle_overall(self, **overrides):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        for k, v in overrides.items():
            if k in self.reticle:
                self.reticle[k] = int(v)
        idx1, gun = self._cur_weapon()
        def_idx = max(1, min(len(gun["items"]), int(gun["default_dist_idx"])))
        def_dist = gun["items"][def_idx - 1]["dist"] if gun["items"] else 100
        return self.send_notify("UiNotificationReticleOverallInfo", {
            "weaponTypeCount": int(self.reticle["gun_count"]),
            "reticleTypeCount": int(self.reticle["style_count"]),
            "colorCount": int(self.reticle["color_count"]),
            "displaySwitch": int(self.reticle["visible"]),
            "rotateSwitch": int(self.reticle["rotate"]),
            "lumaAdaptiveAdjustSwitch": int(self.reticle["luma_auto"]),
            "ballisticSwitch": int(self.reticle["ballistic"]),
            "currentWeaponIndex": idx1,
            "maxDistanceCount": int(self.reticle["max_dist_count"]),
            "defaultDistanceIndex": def_idx,
            "defaultDistance": int(def_dist),
        })

    def send_reticle_update(self, entries=()):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        msg_id, mtext = link.encode_notify_reticle_update(entries)
        msg_name = "MSG_4_NOTIFY_RETICLE_INFO_UPDATING"
        accepted, detail = self.sim.push_raw_frame(msg_id, mtext)
        if accepted:
            self.covered_notify.add(msg_name)
        self._emit(
            "TX->UI" if accepted else "REJECT",
            "%s (0x%08x) count=%d ack=%s" % (msg_name, msg_id, len(entries), "OK" if accepted else detail),
            {
                "msg_name": msg_name,
                "msg_type": "0x%08x" % msg_id,
                "fields": {"entries": list(entries)},
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.format_hex(mtext),
            },
        )
        return accepted, detail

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

    def send_resource_paths(self, album="ui/products/bs7535", thumb="mock_thumbs",
                            reticle="reticle", translate="ui/products/bs7535/lang"):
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

    def send_key(self, code, in_menu=1, event=1):
        return self.send_notify("UiNotificationKeyEventInfo", {
            "inMenu": int(in_menu), "keyCode": int(code), "keyEvent": int(event),
        })

    def poll_and_handle(self):
        if self.sim is None:
            return []
        frames = self.sim.poll_tx_nonblocking()
        return [self.handle_tx_frame(mt, raw) for mt, raw in frames]

    def drain_and_handle(self, settle=0.25, timeout=2.5):
        if self.sim is None:
            return []
        out = []
        cur_settle = settle
        for _ in range(5):
            batch = self.sim.drain_tx(settle=cur_settle, timeout=timeout)
            if not batch:
                break
            for mt, raw in batch:
                out.append(self.handle_tx_frame(mt, raw))
            cur_settle = 0.12
        return out

    def _filter_media(self, f):
        """按 UiRequestGetMediaFileList 前缀哨兵语义筛选模拟媒体库。

        与 ui/kit/media_browser/media_paging.c 一致：
          * requestedFileType: -1 表示不限
          * year: <= 2024 (BS_PB_YEAR_ALL) 表示不限，且级联忽略月/日/时/分
          * month / day: <= 0 表示不限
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
        log_detail["hex"] = link.format_hex(mtext)
        log_detail["payload_hex"] = link.format_hex(raw_payload)
        summary = "%s (0x%08x)" % (msg_name, msg_type)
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
        if int(self.result_code) != 0:
            if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
                return "模拟失败(result=%d) 查询媒体列表" % int(self.result_code)
            return "模拟失败(result=%d) 拒绝修改 %s" % (int(self.result_code), msg_name)

        if msg_name == "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG":
            self.state["lang"] = f.get("langType", 0)
            return "保存语言配置 langType=%s" % self.state["lang"]

        if msg_name == "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG":
            if int(f.get("distanceUnit", -1)) >= 0:
                self.state["distance_unit"] = int(f["distanceUnit"])
            if int(f.get("standbyTimeout", -1)) >= 0:
                self.state["standby_timeout"] = int(f["standbyTimeout"])
            if int(f.get("shutdownTimeout", -1)) >= 0:
                self.state["shutdown_timeout"] = int(f["shutdownTimeout"])
            if int(f.get("showDateTime", -1)) >= 0:
                self.state["show_datetime"] = int(f["showDateTime"])
            if int(f.get("batteryLevel", -1)) >= 0:
                self.state["battery_display_mode"] = int(f["batteryLevel"])
            return "更新通用配置 %s" % f

        if msg_name == "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG":
            if int(f.get("burstCount", -1)) >= 0:
                self.state["burst_count"] = int(f["burstCount"])
            if int(f.get("maxRecordDuration", -1)) >= 0:
                self.state["max_record_sec"] = int(f["maxRecordDuration"])
            if int(f.get("recoilPreRecordSwitch", -1)) >= 0:
                self.state["rav_sw"] = int(f["recoilPreRecordSwitch"])
            if int(f.get("recoilPreRecordDuration", -1)) >= 0:
                self.state["rav_dur"] = int(f["recoilPreRecordDuration"])
            if int(f.get("micSwitch", -1)) >= 0:
                self.state["mic_sw"] = int(f["micSwitch"])
            return "更新媒体配置 %s" % f

        if msg_name == "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE":
            # 9.1 拍照（0x03060000，无载荷）：主控开始拍照并按协议推送状态通知。
            self._start_capture_sim()
            return "拍照开始（0.8s 后结束）"

        if msg_name == "MSG_4_REQ_RES_RECORD_MEDIA_FILE":
            # 9.2 录像（0x03060001，recordSwitch 0关 1开）：按协议推送录制状态计时。
            if int(f.get("recordSwitch", 1)) == 1:
                self._start_record_sim()
                return "录像开始"
            self._stop_record_sim()
            return "录像停止"

        if msg_name == "MSG_4_REQ_RES_SET_SYSTEM_TIME":
            self.state["system_time"] = "%04d-%02d-%02d %02d:%02d:%02d" % (
                int(f.get("year", 2026)), int(f.get("month", 11)), int(f.get("day", 27)),
                int(f.get("hour", 0)), int(f.get("minute", 0)), int(f.get("second", 0)),
            )
            return "设置系统时间 %s" % self.state["system_time"]

        if msg_name == "MSG_4_REQ_RES_FORMAT_DISK_PARTITION":
            self.media_library = []
            self.state["sd_percent"] = 0
            self.state["sd_avail_gb"] = 64.0
            return "模拟格式化 SD 卡 (剩余 64.0GB)"

        if msg_name == "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING":
            self.reticle = make_default_reticle_profiles()
            self.media_library = make_bs7535_media_library()
            self.state["pseudo_color"] = 0
            self.state["zoom_value"] = 1.0
            self.state["freeze_sw"] = 0
            self.state["declination"] = 0.0
            return "模拟恢复出厂默认配置"

        if msg_name == "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING":
            self.state["main_mode"] = int(f.get("mainObserveMode", 2))
            return "主画面模式=%s" % self.state["main_mode"]
        if msg_name == "MSG_4_REQ_RES_PIP_SWITCH":
            self.state["pip_sw"] = int(f.get("sw", 0))
            return "PIP=%s" % self.state["pip_sw"]
        if msg_name == "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING":
            self.state["pip_mode"] = int(f.get("pipObserveMode", 0))
            return "PIP源=%s" % self.state["pip_mode"]
        if msg_name == "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH":
            self.state["extend_sw"] = int(f.get("sw", 0))
            return "扩展CVBS=%s" % self.state["extend_sw"]
        if msg_name == "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST":
            self.state["main_bri"] = int(f.get("brightness", 75))
            return "主显亮度=%s" % self.state["main_bri"]
        if msg_name == "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST":
            self.state["main_con"] = int(f.get("contrast", 50))
            return "主显对比度=%s" % self.state["main_con"]
        if msg_name == "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH":
            self.state["recog_sw"] = int(f.get("sw", 0))
            return "目标识别=%s" % self.state["recog_sw"]

        if msg_name == "MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING":
            self.state["cam_mode"] = int(f.get("mode", 0))
            return "昼夜模式=%s" % self.state["cam_mode"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST":
            self.state["cam_bri"] = int(f.get("brightness", 50))
            return "可见光亮度=%s" % self.state["cam_bri"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST":
            self.state["cam_con"] = int(f.get("contrast", 50))
            return "可见光对比度=%s" % self.state["cam_con"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST":
            self.state["cam_sat"] = int(f.get("saturation", 50))
            return "可见光饱和度=%s" % self.state["cam_sat"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_HUE_ADJUST":
            self.state["cam_hue"] = int(f.get("hue", 50))
            return "可见光色调=%s" % self.state["cam_hue"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH":
            self.state["fog_sw"] = int(f.get("sw", 0))
            return "透雾开关=%s" % self.state["fog_sw"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST":
            self.state["fog_str"] = int(f.get("intensity", 50))
            return "透雾强度=%s" % self.state["fog_str"]
        if msg_name == "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST":
            self.state["ae_auto"] = int(f.get("exposureType", f.get("autoExposure", 1)))
            self.state["exposure_us"] = int(f.get("exposureTimeUs", self.state["exposure_us"]))
            return "可见光曝光 type=%d exp=%dus" % (self.state["ae_auto"], self.state["exposure_us"])

        if msg_name == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING":
            self.state["pseudo_color"] = int(f.get("mode", 0))
            return "伪彩模式=%s" % self.state["pseudo_color"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST":
            self.state["ir_brightness"] = int(f.get("brightness", 50))
            return "红外亮度=%s" % self.state["ir_brightness"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST":
            self.state["ir_contrast"] = int(f.get("contrast", 50))
            return "红外对比度=%s" % self.state["ir_contrast"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST":
            self.state["ir_enhance"] = int(f.get("strength", 2))
            return "红外细节增强=%s" % self.state["ir_enhance"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING":
            self.state["ir_scenario"] = int(f.get("mode", 0))
            return "红外场景模式=%s" % self.state["ir_scenario"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_HOTSPOT_TRACKING_SWITCH":
            self.state["ir_hotspot"] = int(f.get("sw", 0))
            return "热点追踪=%s" % self.state["ir_hotspot"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_SD_NUC":
            self.state["nuc_op"] = int(f.get("operationType", 0))
            return "红外非均匀校正(NUC) op=%d" % self.state["nuc_op"]

        if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
            self.state["last_pb_query"] = dict(f)
            return "查询媒体列表 start=%s count=%s year=%s" % (
                f.get("startIndex", 0), f.get("requestCount", 8), f.get("year", 2024))
        if msg_name == "MSG_4_REQ_RES_PLAY_MEDIA_FILE":
            self.playing_file = f.get("fileName", "")
            return "播放媒体文件 %s" % self.playing_file
        if msg_name == "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE":
            direction = int(f.get("direction", 1))
            names = [m["name"] for m in self.media_library]
            if names:
                idx = names.index(self.playing_file) if self.playing_file in names else 0
                idx = (idx + 1) % len(names) if direction else (idx - 1) % len(names)
                self.playing_file = names[idx]
            return "切换相邻媒体(%s) -> %s" % ("下一条" if direction else "上一条", self.playing_file or "--")
        if msg_name == "MSG_4_REQ_RES_DEL_MEDIA_FILE":
            fn = f.get("fileName", "")
            self.media_library = [m for m in self.media_library if m["name"] != fn]
            return "删除模拟媒体 %s (剩余 %d 条)" % (fn, len(self.media_library))
        if msg_name == "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY":
            self.playing_file = ""
            return "停止媒体播放"

        if msg_name == "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG":
            if int(f.get("showReticle", -1)) >= 0:
                self.reticle["visible"] = int(f["showReticle"])
            if int(f.get("rotateReticle", -1)) >= 0:
                self.reticle["rotate"] = int(f["rotateReticle"])
            if int(f.get("brightnessBall", -1)) >= 0:
                self.reticle["luma_auto"] = int(f["brightnessBall"])
            if int(f.get("ballisticSolve", -1)) >= 0:
                self.reticle["ballistic"] = int(f["ballisticSolve"])
            return "更新分划全局配置 vis=%d rot=%d auto=%d bal=%d" % (
                self.reticle["visible"], self.reticle["rotate"],
                self.reticle["luma_auto"], self.reticle["ballistic"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG":
            op = int(f.get("opType", 0))
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            if op == 1:
                self.reticle["cur_weapon"] = w_idx
            elif op == 2:
                gun["style"] = 1
                gun["color"] = 1
                gun["default_dist_idx"] = 1
                gun["items"] = [{"dist": d, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0}
                                for d in (100, 200, 300)]
            return "武器配置操作 op=%d G%d (样式S%d 颜色C%d %d档)" % (
                op, w_idx, gun["style"], gun["color"], len(gun["items"]))

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            gun["style"] = int(f.get("reticleTypeIndex", 1))
            return "设置 G%d 分划样式 S%d" % (w_idx, gun["style"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            gun["color"] = int(f.get("reticleColorIndex", 1))
            return "设置 G%d 分划颜色 C%d" % (w_idx, gun["color"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA":
            self.reticle["manual_luma"] = int(f.get("brightness", self.reticle["manual_luma"]))
            return "设置分划手动亮度=%d%%" % self.reticle["manual_luma"]

        if msg_name == "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG":
            self.reticle["default_weapon"] = self.reticle["cur_weapon"]
            return "保存分划板配置 (默认枪 G%d)" % self.reticle["default_weapon"]

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(f.get("defaultDistanceIndex", 1))))
            gun["default_dist_idx"] = d_idx
            return "设置 G%d 优先距离 #%d (%dm)" % (w_idx, d_idx, gun["items"][d_idx - 1]["dist"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE":
            op = int(f.get("opType", 0))
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            d_idx = int(f.get("distanceIndex", 1))
            d_val = int(f.get("distanceValue", 100))
            items = gun["items"]
            if op == 1 and len(items) < 20:
                items.append({"dist": d_val, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0})
            elif op == 2 and len(items) > 1 and 1 <= d_idx <= len(items):
                items.pop(d_idx - 1)
                gun["default_dist_idx"] = max(1, min(len(items), gun["default_dist_idx"]))
            elif op == 3 and 1 <= d_idx <= len(items):
                items[d_idx - 1]["dist"] = d_val
            return "距离操作 op=%d G%d idx=%d val=%d (共%d档)" % (op, w_idx, d_idx, d_val, len(items))

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(f.get("distanceIndex", 1))))
            it = gun["items"][d_idx - 1]
            mv = int(f.get("moveDir", 0))
            if mv == 1:
                it["rel_y"] += 2; it["abs_y"] += 2
            elif mv == 2:
                it["rel_y"] -= 2; it["abs_y"] -= 2
            elif mv == 3:
                it["rel_x"] -= 2; it["abs_x"] -= 2
            elif mv == 4:
                it["rel_x"] += 2; it["abs_x"] += 2
            return "校枪移动 G%d #%d moveDir=%d -> rel=(%d,%d)" % (w_idx, d_idx, mv, it["rel_x"], it["rel_y"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(f.get("distanceIndex", 1))))
            it = gun["items"][d_idx - 1]
            ztype = int(f.get("zeroType", 0))
            it["rel_x"] = 0; it["rel_y"] = 0
            if ztype == 1:
                it["abs_x"] = 0; it["abs_y"] = 0
            return "校枪归零 G%d #%d zeroType=%d" % (w_idx, d_idx, ztype)

        if msg_name == "MSG_4_REQ_RES_VIDEO_ZOOM":
            d = int(f.get("direction", 1))
            cur = float(self.state["zoom_value"])
            self.state["zoom_value"] = min(8.0, cur + 1.0) if d == 1 else max(1.0, cur - 1.0)
            return "数字变倍 -> %.1fX" % self.state["zoom_value"]

        if msg_name == "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE":
            self.state["freeze_sw"] = int(f.get("freeze", 0))
            return "画面冻结=%s" % self.state["freeze_sw"]

        if msg_name == "MSG_4_REQ_RES_WIFI_SWITCH":
            self.state["wifi_sw"] = int(f.get("sw", 0))
            return "WiFi=%s" % self.state["wifi_sw"]
        if msg_name == "MSG_4_REQ_RES_BLUETOOTH_SWITCH":
            self.state["bt_sw"] = int(f.get("sw", 0))
            return "蓝牙=%s" % self.state["bt_sw"]
        if msg_name == "MSG_4_REQ_RES_STAR_FLASH_SWITCH":
            self.state["sle_sw"] = int(f.get("sw", 0))
            return "星闪SLE=%s" % self.state["sle_sw"]

        if msg_name == "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST":
            self.state["range_freq"] = int(f.get("freq", 0))
            return "测距频率=%s" % ("连测" if self.state["range_freq"] else "单次")
        if msg_name == "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST":
            self.state["range_dur"] = int(f.get("duration", 60))
            return "测距时长=%ss" % self.state["range_dur"]
        if msg_name == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE":
            if int(f.get("sw", -1)) >= 0:
                self.state["range_sw"] = int(f["sw"])
                if self.state["range_sw"] == 0:
                    self.lrf_sim["active"] = False
            if int(f.get("rangeSwitch", -1)) == 1:
                self.state["range_sw"] = 1
                dur = int(self.state["range_dur"])
                self.lrf_sim.update({
                    "active": True,
                    "countdown": max(0, dur),
                    "continuous": (dur < 0),
                    "step": 0,
                    "last_ts": time.monotonic(),
                })
            elif int(f.get("rangeSwitch", -1)) == 0:
                self.lrf_sim["active"] = False
            return "测距机操作 sw=%s rangeSwitch=%s" % (f.get("sw"), f.get("rangeSwitch"))

        if msg_name == "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD":
            thresh = int(f.get("threshold", self.state["bad_pixel_thresh"]))
            self.state["bad_pixel_thresh"] = thresh
            self.state["bad_pixel_count"] = max(0, (300 - min(300, thresh)) // 30)
            return "坏点阈值=%d -> 坏点数=%d" % (thresh, self.state["bad_pixel_count"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL":
            op_type = int(f.get("operationType", 0))
            bp_op = int(f.get("badPixelOperation", 0))
            if op_type == 3 and bp_op == 1:
                self.state["bad_pixel_count"] = int(self.state["bad_pixel_count"]) + 1
            return "手动去坏点 op=%d cursor=%s mark=%d count=%d" % (
                op_type, f.get("cursorOperation", 0), bp_op, self.state["bad_pixel_count"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE":
            op = int(f.get("opType", 0))
            if op == 0:
                self.state["bad_pixel_count"] = 0
            elif op == 1:
                self.state["bad_pixel_count"] = max(0, int(self.state["bad_pixel_count"]) - 1)
            return "坏点操作 op=%d count=%d" % (op, self.state["bad_pixel_count"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE":
            op = int(f.get("opType", 0))
            if op == 0:
                self.state["hot_pixel_val"] = 0
            elif op == 1:
                self.state["hot_pixel_val"] = 8
            elif op == 2:
                self.state["hot_pixel_val"] = max(12, int(self.state["hot_pixel_val"]))
            return "热像素操作 op=%d val=%d" % (op, self.state["hot_pixel_val"])

        if msg_name == "MSG_4_REQ_RES_COMPASS_SWITCH":
            self.state["compass_sw"] = int(f.get("sw", 1))
            return "罗盘开关=%d" % self.state["compass_sw"]
        if msg_name == "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION":
            self.state["declination"] = float(f.get("declination", 0.0))
            return "设置磁偏角=%.2f°" % self.state["declination"]
        if msg_name == "MSG_4_REQ_RES_COMPASS_START_CALIBRATION":
            total = max(1, int(f.get("number", 24) or 24))
            self.calib_sim = {
                "active": True,
                "points": 2,
                "total": total,
                "score": 255,
                "last_ts": time.monotonic(),
            }
            return "启动罗盘 24 点自动校准模拟 (2/%d)" % total
        if msg_name == "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION":
            self.calib_sim["active"] = False
            return "结束罗盘校准 saveFlag=%s (完成 %d/%d)" % (
                f.get("saveFlag", 0), self.calib_sim["points"], self.calib_sim["total"])

        return "处理 %s" % msg_name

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
            count = max(0, min(12, int(f.get("requestCount", 8))))
            page_items = matched[start:start + count] if res == 0 else []
            msg_id, mtext = link.encode_rsp_media_list(res_u8, len(matched), page_items)
            self.send_raw_response(msg_name, msg_id, mtext, {
                "result": res_u8, "totalCount": len(matched), "fileCount": len(page_items),
                "names": [it["name"] for it in page_items],
            })
            return

        if msg_name == "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG":
            self.send_response_struct(msg_name, "UiResponseGetUserCommonConfig", {
                "result": res_u8,
                "showDateTime": self.state["show_datetime"],
                "standbyTimeout": self.state["standby_timeout"],
                "shutdownTimeout": self.state["shutdown_timeout"],
                "distanceUnit": self.state["distance_unit"],
                "batteryLevel": self.state["battery_display_mode"],
            })
            return

        if msg_name == "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG":
            self.send_response_struct(msg_name, "UiResponseSetUserCommonConfig", {
                "result": res_u8,
                "showDateTime": self.state["show_datetime"],
                "standbyTimeout": self.state["standby_timeout"],
                "shutdownTimeout": self.state["shutdown_timeout"],
                "distanceUnit": self.state["distance_unit"],
                "batteryLevel": self.state["battery_display_mode"],
            })
            if self.closed_loop and res == 0 and int(f.get("showDateTime", -1)) >= 0:
                self.send_notify("UiNotificationOsdShowSwitch", {
                    "all": -1, "datetime": int(self.state["show_datetime"]),
                })
            return

        if msg_name == "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG":
            self.send_response_struct(msg_name, "UiResponseGetUserMediaConfig", {
                "result": res_u8,
                "burstCount": self.state["burst_count"],
                "maxRecordDuration": self.state["max_record_sec"],
                "recoilPreRecordSwitch": self.state["rav_sw"],
                "recoilPreRecordDuration": self.state["rav_dur"],
                "micSwitch": self.state["mic_sw"],
            })
            return

        if msg_name == "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG":
            self.send_response_struct(msg_name, "UiResponseSetUserMediaConfig", {
                "result": res_u8,
                "burstCount": self.state["burst_count"],
                "maxRecordDuration": self.state["max_record_sec"],
                "recoilPreRecordSwitch": self.state["rav_sw"],
                "recoilPreRecordDuration": self.state["rav_dur"],
                "micSwitch": self.state["mic_sw"],
            })
            return

        if msg_name == "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE":
            self.send_response_struct(msg_name, "UiResponseCaptureMediaFile", {"result": res_u8})
            return

        if msg_name == "MSG_4_REQ_RES_RECORD_MEDIA_FILE":
            # 协议 UiResponseRecordMediaFile：recordSwitch 在 result 之前（线上布局）。
            self.send_response_struct(msg_name, "UiResponseRecordMediaFile", {
                "recordSwitch": int(f.get("recordSwitch", 0)),
                "result": res_u8,
            })
            return

        if msg_name == "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA":
            self.send_response_struct(msg_name, "UiResponseGetVideoInputCameraParameters", {
                "result": res_u8,
                "minExposureTimeUs": int(self.state["min_exposure_us"]),
                "maxExposureTimeUs": int(self.state["max_exposure_us"]),
            })
            return

        if msg_name == "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA":
            self.send_response_struct(msg_name, "UiResponseGetVideoInputInfraredParameters", {
                "result": res_u8,
                "pseudoColorCount": int(self.state["pseudo_color_count"]),
            })
            return

        if msg_name == "MSG_4_REQ_RES_GET_PERIPHERAL_INFRARED_MODULE_PARA":
            ic = self.state["ir_cap"]
            self.send_response_struct(msg_name, "UiResponseGetPeripheralInfraredModuleParameters", {
                "result": res_u8,
                "supportsManualNuc": int(ic["supportsManualNuc"]),
                "supportsAutoNuc": int(ic["supportsAutoNuc"]),
                "supportsTwoPointNuc": int(ic["supportsTwoPointNuc"]),
                "supportsManualBadPixelRemoval": int(ic["supportsManualBadPixelRemoval"]),
                "supportsAutoBadPixelRemoval": int(ic["supportsAutoBadPixelRemoval"]),
                "supportsHotPixelRepair": int(ic["supportsHotPixelRepair"]),
            })
            if self.closed_loop and res == 0:
                self.send_notify("UiNotificationInfraredBadPixelThreshold", {
                    "minValue": 0, "maxValue": 1000, "defaultValue": int(self.state["bad_pixel_thresh"]),
                })
                self.send_notify("UiNotificationInfraredBadPixelCount", {
                    "badPixelCount": int(self.state["bad_pixel_count"]),
                })
                self.send_notify("UiNotificationInfraredHotPixelRepairCorrection", {
                    "value": int(self.state["hot_pixel_val"]),
                })
            return

        if msg_name == "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA":
            cc = self.state["compass_cap"]
            self.send_response_struct(msg_name, "UiResponseGetPeripheralCompassParameters", {
                "result": res_u8,
                "supportsManualCalibration": int(cc["supportsManualCalibration"]),
                "supportsCalibrationEvaluation": int(cc["supportsCalibrationEvaluation"]),
                "supportsSampleCountDuringCalibration": int(cc["supportsSampleCountDuringCalibration"]),
            })
            return

        if msg_name == "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG":
            self.send_response_struct(msg_name, "UiResponseSetReticleCommonConfig", {
                "result": res_u8,
                "currentShowReticle": self.reticle["visible"],
                "currentRotateReticle": self.reticle["rotate"],
                "currentBrightnessBall": self.reticle["luma_auto"],
                "currentBallisticSolve": self.reticle["ballistic"],
            })
            return

        if msg_name == "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            dists = [it["dist"] for it in gun["items"][:20]]
            padded = dists + [0] * (20 - len(dists))
            self.send_response_struct(msg_name, "UiResponseWeaponMarkConfigOperate", {
                "result": res_u8,
                "videoChannel": 0,
                "defaultWeaponIndex": int(self.reticle["default_weapon"]),
                "weaponIndex": w_idx,
                "reticleTypeIndex": int(gun["style"]),
                "reticleColorIndex": int(gun["color"]),
                "shootDistanceCount": len(dists),
                "defaultDistanceIndex": int(gun["default_dist_idx"]),
                "shootDistances": padded,
            })
            return

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            self.send_response_struct(msg_name, "UiResponseWeaponSetReticleStyle", {
                "result": res_u8,
                "videoChannel": 0,
                "weaponIndex": w_idx,
                "reticleTypeIndex": int(gun["style"]),
            })
            return

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            self.send_response_struct(msg_name, "UiResponseWeaponSetReticleColor", {
                "result": res_u8,
                "videoChannel": 0,
                "weaponIndex": w_idx,
                "reticleColorIndex": int(gun["color"]),
            })
            return

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE":
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(f.get("defaultDistanceIndex", 1))))
            it = gun["items"][d_idx - 1]
            self.send_response_struct(msg_name, "UiResponseWeaponSetDefaultShootDistance", {
                "result": res_u8,
                "videoChannel": 0,
                "weaponIndex": w_idx,
                "defaultDistanceIndex": d_idx,
                "defaultDistance": int(it["dist"]),
                "defaultAbsX": int(it["abs_x"]),
                "defaultAbsY": int(it["abs_y"]),
                "defaultRelX": int(it["rel_x"]),
                "defaultRelY": int(it["rel_y"]),
            })
            return

        if msg_name == "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE":
            op = int(f.get("opType", 0))
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            items = gun["items"]
            dists = [it["dist"] for it in items[:20]]
            padded = dists + [0] * (20 - len(dists))
            if op == 1:
                ret_idx = len(items)
            else:
                ret_idx = max(1, min(len(items), int(f.get("distanceIndex", 1))))
            it = items[ret_idx - 1] if items else {"dist": 100, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0}
            self.send_response_struct(msg_name, "UiResponseWeaponOperateShootDistance", {
                "result": res_u8,
                "videoChannel": 0,
                "weaponIndex": w_idx,
                "distanceIndex": ret_idx,
                "distanceValue": int(it["dist"]),
                "absX": int(it["abs_x"]),
                "absY": int(it["abs_y"]),
                "relX": int(it["rel_x"]),
                "relY": int(it["rel_y"]),
                "shootDistanceCount": len(dists),
                "defaultDistanceIndex": int(gun["default_dist_idx"]),
                "shootDistances": padded,
            })
            return

        if msg_name in ("MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION", "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO"):
            w_idx, gun = self._cur_weapon(f.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(f.get("distanceIndex", 1))))
            it = gun["items"][d_idx - 1]
            rsp_cls = ("UiResponseWeaponSetShootPosition"
                       if msg_name == "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION"
                       else "UiResponseWeaponSetShootZero")
            self.send_response_struct(msg_name, rsp_cls, {
                "result": res_u8,
                "videoChannel": 0,
                "weaponIndex": w_idx,
                "distanceIndex": d_idx,
                "distanceValue": int(it["dist"]),
                "absX": int(it["abs_x"]),
                "absY": int(it["abs_y"]),
                "relX": int(it["rel_x"]),
                "relY": int(it["rel_y"]),
            })
            return

        rsp_struct = REQ_TO_RESPONSE_STRUCT.get(msg_name)
        if rsp_struct:
            self.send_response_struct(msg_name, rsp_struct, {"result": res_u8})

        if not self.closed_loop or res != 0:
            return
        if msg_name == "MSG_4_REQ_RES_VIDEO_ZOOM":
            self.send_notify("UiNotificationVideoZoomInfo", {
                "zoomValue": float(self.state["zoom_value"]),
                "precision": int(self.state["zoom_precision"]),
            })
        elif msg_name == "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE":
            self.send_notify("UiNotificationVideoOutputFreezing", {"state": self.state["freeze_sw"]})
        elif msg_name in ("MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING", "MSG_4_REQ_RES_PIP_OBSERVE_MODE_SWITCHING"):
            self.send_notify("UiNotificationObserveMode", {
                "mainScreenMode": int(self.state["main_mode"]),
                "pipMode": int(self.state["pip_mode"]),
            })
        elif msg_name in ("MSG_4_REQ_RES_WIFI_SWITCH", "MSG_4_REQ_RES_BLUETOOTH_SWITCH", "MSG_4_REQ_RES_STAR_FLASH_SWITCH"):
            self.send_notify("UiNotificationDeviceStatus", {
                "wifi": int(self.state["wifi_sw"]),
                "bluetooth": int(self.state["bt_sw"]),
                "sle": int(self.state["sle_sw"]),
            })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING":
            self.send_notify("UiNotificationInfraredPseudoColorMode", {"mode": self.state["pseudo_color"]})
        elif msg_name == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE":
            sent_status = False
            if int(f.get("sw", -1)) >= 0:
                self.send_notify("UiNotificationRangeFinderStatus", {"state": 1 if self.state["range_sw"] else 0})
                sent_status = True
                if not self.state["range_sw"]:
                    self.send_notify("UiNotificationRangeCountdown", {"countDown": 0})
            if int(f.get("rangeSwitch", -1)) == 1 and self.state["range_sw"]:
                if not sent_status:
                    self.send_notify("UiNotificationRangeFinderStatus", {"state": 1})
                self.send_notify("UiNotificationRangeData", {
                    "targetCount": 2,
                    "hasLocation": 0,
                    "firstDistance": 1000.0,
                    "lastDistance": 1240.0,
                })
                if not self.lrf_sim["continuous"] and int(self.lrf_sim["countdown"]) > 0:
                    self.send_notify("UiNotificationRangeCountdown", {
                        "countDown": int(self.lrf_sim["countdown"]),
                    })
            elif int(f.get("rangeSwitch", -1)) == 0:
                self.send_notify("UiNotificationRangeCountdown", {"countDown": 0})
        elif msg_name == "MSG_4_REQ_RES_COMPASS_START_CALIBRATION":
            self.send_notify("UiNotificationCompassCalibrationScore", {
                "score": int(self.calib_sim["score"]),
                "totalPoints": int(self.calib_sim["total"]),
                "calibratedPoints": int(self.calib_sim["points"]),
            })
        elif msg_name == "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG":
            self.send_notify("UiNotificationInitialMagneticDeclination", {
                "magneticDeclination": float(self.state["declination"]),
            })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD":
            self.send_notify("UiNotificationInfraredBadPixelCount", {
                "badPixelCount": int(self.state["bad_pixel_count"]),
            })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL":
            if int(f.get("operationType", 0)) == 3 and int(f.get("badPixelOperation", 0)) == 1:
                self.send_notify("UiNotificationInfraredBadPixelCount", {
                    "badPixelCount": int(self.state["bad_pixel_count"]),
                })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE":
            self.send_notify("UiNotificationInfraredBadPixelCount", {
                "badPixelCount": int(self.state["bad_pixel_count"]),
            })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE":
            self.send_notify("UiNotificationInfraredHotPixelRepairCorrection", {
                "value": int(self.state["hot_pixel_val"]),
            })
        elif msg_name == "MSG_4_REQ_RES_FORMAT_DISK_PARTITION":
            self.send_notify("UiNotificationPeripheralRealTimeInfo", {
                "sdPercent": int(self.state["sd_percent"]),
                "externalPower": int(self.state["ext_power"]),
                "batteryPercent": int(self.state["battery_percent"]),
                "sdAvailableGB": float(self.state["sd_avail_gb"]),
            })
        elif msg_name == "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING":
            self.send_notify("UiNotificationObserveMode", {
                "mainScreenMode": int(self.state["main_mode"]),
                "pipMode": int(self.state["pip_mode"]),
            })
            self.send_notify("UiNotificationInfraredPseudoColorMode", {
                "mode": int(self.state["pseudo_color"]),
            })
            self.send_notify("UiNotificationVideoZoomInfo", {
                "zoomValue": float(self.state["zoom_value"]),
                "precision": int(self.state["zoom_precision"]),
            })
            self.send_reticle_overall()

    def coverage_summary(self):
        return {
            "notify_done": len(self.covered_notify),
            "notify_total": len(BS7535_SUBSCRIBED_NOTIFICATIONS),
            "notify_missing": [n for n, _, _ in BS7535_SUBSCRIBED_NOTIFICATIONS if n not in self.covered_notify],
            "req_done": len(self.covered_requests),
            "req_total": len(BS7535_OUTBOUND_REQUESTS),
            "req_missing": [n for n in BS7535_OUTBOUND_REQUESTS if n not in self.covered_requests],
            "rsp_done": len(self.covered_responses),
            "rsp_total": len(BS7535_SUBSCRIBED_RESPONSES),
            "rsp_missing": [n for n in BS7535_SUBSCRIBED_RESPONSES if n not in self.covered_responses],
        }


HostControllerModel = BsHostControllerModel

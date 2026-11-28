"""ZK1756 9341 主控替身业务状态机与全协议收发处理器。"""

import datetime
import importlib.util
import json
import os
import sys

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

# zk_ipc_bridge.c 订阅的全部 23 条入站通知（主控 -> UI）
ZK1756_SUBSCRIBED_NOTIFICATIONS = [
    ("MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO", "UiNotificationDeviceInitConfig", "设备初始配置(语言)"),
    ("MSG_4_NOTIFY_RESOURCE_PATH_INFO", "UiNotificationResourcePathInfo", "资源路径(相册/缩略图/分划/翻译)"),
    ("MSG_4_NOTIFY_KEY_EVENT_INFO", "UiNotificationKeyEventInfo", "物理按键事件(inMenu/keyCode)"),
    ("MSG_4_NOTIFY_MAIN_MENU_OPERATE", "UiNotificationMainMenuOperate", "主菜单遥控开关/ESC"),
    ("MSG_4_NOTIFY_DIALOG_BOX_DISP", "UiNotificationDialogBoxDisplay", "全局对话框(关机确认/撤销)"),
    ("MSG_4_NOTIFY_RETICLE_OVERALL_INFO", "UiNotificationReticleOverallInfo", "分划板总体配置"),
    ("MSG_4_NOTIFY_RETICLE_INFO_UPDATING", "UiNotificationReticleInfoUpdate", "分划板叠加裁剪更新(变长)"),
    ("MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH", "UiNotificationOsdShowSwitch", "OSD 信息叠加显隐"),
    ("MSG_4_NOTIFY_VIDEO_ZOOM_INFO", "UiNotificationVideoZoomInfo", "视频变倍倍率"),
    ("MSG_4_NOTIFY_VIDEO_OUTPUT_FREEZING", "UiNotificationVideoOutputFreezing", "图像冻结开关"),
    ("MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE", "UiNotificationInfraredPseudoColorMode", "红外伪彩极性"),
    ("MSG_4_NOTIFY_CAPTURE_STATUS", "UiNotificationCaptureStatus", "拍照状态提示"),
    ("MSG_4_NOTIFY_RECORD_STATUS", "UiNotificationRecordStatus", "录像状态提示"),
    ("MSG_4_NOTIFY_DEVICE_STATUS", "UiNotificationDeviceStatus", "设备状态(录制中)"),
    ("MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO", "UiNotificationPeripheralSelfTestInfo", "外设 7 项自检状态"),
    ("MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO", "UiNotificationPeripheralRealTimeInfo", "SD卡与电池电量"),
    ("MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD", "UiNotificationInfraredBadPixelThreshold", "红外坏点阈值范围与初值"),
    ("MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM", "UiNotificationInfraredBadPixelCount", "红外坏点数量"),
    ("MSG_4_NOTIFY_INFRARED_HOT_PIXEL_REPAIRED_CORRECTED_VALUE", "UiNotificationInfraredHotPixelRepairCorrection", "热像素修复值"),
    ("MSG_4_NOTIFY_COMPASS_DATA", "UiNotificationCompassData", "电子罗盘姿态(航向/俯仰/横滚)"),
    ("MSG_4_NOTIFY_MAGNETIC_DECLINATION", "UiNotificationInitialMagneticDeclination", "初始磁偏角"),
    ("MSG_4_NOTIFY_RANGE_FINDER_STATUS", "UiNotificationRangeFinderStatus", "测距机电源与连测状态"),
    ("MSG_4_NOTIFY_RANGE_DATA", "UiNotificationRangeData", "测距距离读数"),
]

# zk1756 UI -> 主控 主要出站请求清单（与 zk1756 源码 ui_ipc_send_* 对应）
ZK1756_OUTBOUND_REQUESTS = [
    "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG",
    "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG",
    "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG",
    "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG",
    "MSG_4_REQ_RES_EXIT_MENU_MODE",
    "MSG_4_REQ_RES_EXIT_DIALOG_BOX",
    "MSG_4_REQ_RES_SHUTDOWN",
    "MSG_4_REQ_RES_GET_VERSION_INFO",
    "MSG_4_REQ_RES_GET_WIFI_INFO",
    "MSG_4_REQ_RES_SET_SYSTEM_TIME",
    "MSG_4_REQ_RES_FORMAT_DISK_PARTITION",
    "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING",
    "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG",
    "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH",
    "MSG_4_REQ_RES_PIP_SWITCH",
    "MSG_4_REQ_RES_VIDEO_ZOOM",
    "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE",
    "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING",
    "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST",
    "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST",
    "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST",
    "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD",
    "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE",
    "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE",
    "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION",
    "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG",
    "MSG_4_REQ_RES_COMPASS_START_CALIBRATION",
    "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION",
    "MSG_4_REQ_RES_WIFI_SWITCH",
    "MSG_4_REQ_RES_BLUETOOTH_SWITCH",
    "MSG_4_REQ_RES_RANGE_FINDER_OPERATE",
    "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST",
    "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST",
    "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST",
    "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST",
    "MSG_4_REQ_RES_DEL_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE",
    "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY",
    "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG",
    "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR",
    "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG",
    "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE",
    "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE",
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION",
    "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO",
]

# zk_ipc_bridge.c 订阅的全部响应回调
ZK1756_SUBSCRIBED_RESPONSES = [
    "MSG_4_REQ_RES_GET_VERSION_INFO",
    "MSG_4_REQ_RES_GET_WIFI_INFO",
    "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG",
    "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG",
    "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG",
    "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST",
    "MSG_4_REQ_RES_DEL_MEDIA_FILE",
    "MSG_4_REQ_RES_PLAY_MEDIA_FILE",
    "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY",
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
]

NOTIFY_STRUCT_TO_MSG = dict(_rg_model.NOTIFY_STRUCT_TO_MSG)
NOTIFY_STRUCT_TO_MSG.update({
    "UiNotificationReticleOverallInfo": "MSG_4_NOTIFY_RETICLE_OVERALL_INFO",
    "UiNotificationOsdShowSwitch": "MSG_4_NOTIFY_OSD_INFO_SHOW_SWITCH",
    "UiNotificationVideoOutputFreezing": "MSG_4_NOTIFY_VIDEO_OUTPUT_FREEZING",
    "UiNotificationInfraredPseudoColorMode": "MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE",
    "UiNotificationDeviceStatus": "MSG_4_NOTIFY_DEVICE_STATUS",
    "UiNotificationInfraredHotPixelRepairCorrection": "MSG_4_NOTIFY_INFRARED_HOT_PIXEL_REPAIRED_CORRECTED_VALUE",
})

REQ_TO_RESPONSE_STRUCT = dict(_rg_model.REQ_TO_RESPONSE_STRUCT)
REQ_TO_RESPONSE_STRUCT.update({
    "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG": "UiResponseWeaponSaveConfig",
    "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA": "UiResponseWeaponSetReticleBrightness",
})


def make_default_reticle_profiles():
    """生成 ZK1756 模拟分划板配置（4 把武器 G1..G4，每把预设 3~4 档射击距离与零位偏移）。"""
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
        "luma_auto": 0,
        "ballistic": 1,
        "default_weapon": 1,
        "cur_weapon": 1,
        "max_dist_count": 20,
        "weapons": weapons,
    }


class ZkHostControllerModel(object):
    """ZK1756 9341 主控替身模型：组包下发、解析请求并自动/手动回包。"""

    def __init__(self, sim=None, log_cb=None, stdout_log=True):
        self.sim = sim
        self.log_cb = log_cb
        self.stdout_log = stdout_log

        self.auto_reply = True
        self.closed_loop = True
        self.result_code = 0

        self.version_str = "ZK1756_V01.01_HOST"
        self.wifi_ssid = "ZK1756_AP_HOST"
        self.wifi_password = "12345678"
        self.wifi_url = "rtsp://192.168.1.1/live"
        self.media_library = _rg_model.make_default_media_library()
        self.reticle = make_default_reticle_profiles()
        self.playing_file = ""

        self.state = {
            "zoom_value": 1.0,
            "zoom_precision": 1,
            "standby_timeout": 0,
            "distance_unit": 0,
            "show_datetime": 1,
            "mic_sw": 0,
            "rav_sw": 0,
            "lang": 1,
            "brightness": 5,
            "contrast": 5,
            "sharpness": 5,
            "pseudo_color": 0,
            "wifi_sw": 0,
            "bt_sw": 0,
            "pip_sw": 0,
            "extend_sw": 0,
            "freeze_sw": 0,
            "range_sw": 0,
            "bad_pixel_count": 3,
            "hot_pixel_val": 12,
            "declination": 0.0,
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
        self.media_library = _rg_model.make_default_media_library()
        self._emit("HANDLE", "重置模拟媒体库 (%d 条)" % len(self.media_library), {})

    def clear_media_library(self):
        self.media_library = []
        self._emit("HANDLE", "清空模拟媒体库 (0 条)", {})

    def reset_reticle_profiles(self):
        self.reticle = make_default_reticle_profiles()
        self._emit("HANDLE", "重置分划板模拟数据 (4 枪 / 6 样式 / 5 颜色)", {})

    def _cur_weapon(self, w_idx1=None):
        weapons = self.reticle["weapons"]
        idx1 = int(w_idx1 or self.reticle["cur_weapon"])
        idx0 = max(0, min(len(weapons) - 1, idx1 - 1))
        return idx0 + 1, weapons[idx0]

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

    def send_resource_paths(self, album="ui/products/rg26c", thumb="mock_thumbs",
                            reticle="reticle", translate="ui/products/zk1756/lang"):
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

    def poll_and_handle(self):
        if self.sim is None:
            return []
        frames = self.sim.poll_tx_nonblocking()
        return [self.handle_tx_frame(mt, mtext) for mt, mtext in frames]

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
        if int(self.result_code) != 0:
            if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
                return "模拟失败(result=%d) 查询媒体列表" % int(self.result_code)
            return "模拟失败(result=%d) 拒绝修改 %s" % (int(self.result_code), msg_name)
        if msg_name == "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG":
            self.state["lang"] = f.get("langType", 1)
            return "保存语言配置 langType=%s" % self.state["lang"]
        if msg_name == "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG":
            if f.get("distanceUnit", -1) >= 0:
                self.state["distance_unit"] = f["distanceUnit"]
            if f.get("standbyTimeout", -1) >= 0:
                self.state["standby_timeout"] = f["standbyTimeout"]
            if f.get("showDateTime", -1) >= 0:
                self.state["show_datetime"] = f["showDateTime"]
            return "更新通用配置 %s" % f
        if msg_name == "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG":
            if f.get("micSwitch", -1) >= 0:
                self.state["mic_sw"] = f["micSwitch"]
            if f.get("recoilPreRecordSwitch", -1) >= 0:
                self.state["rav_sw"] = f["recoilPreRecordSwitch"]
            return "更新媒体配置 %s" % f
        if msg_name == "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST":
            self.state["brightness"] = f.get("brightness", 5)
            return "亮度=%s" % self.state["brightness"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST":
            self.state["contrast"] = f.get("contrast", 5)
            return "对比度=%s" % self.state["contrast"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST":
            self.state["sharpness"] = f.get("sharpness", 5)
            return "锐度=%s" % self.state["sharpness"]
        if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
            self.state["last_pb_query"] = dict(f)
            return "查询媒体列表 start=%s count=%s" % (f.get("startIndex", 0), f.get("requestCount", 12))
        if msg_name == "MSG_4_REQ_RES_PLAY_MEDIA_FILE":
            self.playing_file = f.get("fileName", "")
            return "播放媒体文件 %s" % self.playing_file
        if msg_name == "MSG_4_REQ_RES_DEL_MEDIA_FILE":
            fn = f.get("fileName", "")
            if self.result_code == 0:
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
            return "更新分划全局配置 vis=%d rot=%d bal=%d" % (
                self.reticle["visible"], self.reticle["rotate"], self.reticle["ballistic"])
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
            return "数字变倍 -> %.0fX" % self.state["zoom_value"]
        if msg_name == "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE":
            self.state["freeze_sw"] = int(f.get("freeze", 0))
            return "画面冻结=%s" % self.state["freeze_sw"]
        if msg_name == "MSG_4_REQ_RES_WIFI_SWITCH":
            self.state["wifi_sw"] = int(f.get("sw", 0))
            return "WiFi=%s" % self.state["wifi_sw"]
        if msg_name == "MSG_4_REQ_RES_BLUETOOTH_SWITCH":
            self.state["bt_sw"] = int(f.get("sw", 0))
            return "蓝牙=%s" % self.state["bt_sw"]
        if msg_name == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING":
            self.state["pseudo_color"] = int(f.get("mode", 0))
            return "伪彩模式=%s" % self.state["pseudo_color"]
        if msg_name == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE":
            if int(f.get("sw", -1)) >= 0:
                self.state["range_sw"] = int(f["sw"])
            return "测距机操作 sw=%s rangeSwitch=%s" % (f.get("sw"), f.get("rangeSwitch"))
        if msg_name == "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE":
            op = int(f.get("opType", 0))
            if op == 0:
                self.state["bad_pixel_count"] = 0
            elif op == 1:
                self.state["bad_pixel_count"] = 3
            return "坏点操作 op=%d count=%d" % (op, self.state["bad_pixel_count"])
        if msg_name == "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE":
            op = int(f.get("opType", 0))
            if op == 0:
                self.state["hot_pixel_val"] = 0
            elif op == 1:
                self.state["hot_pixel_val"] = 12
            return "热像素操作 op=%d val=%d" % (op, self.state["hot_pixel_val"])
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
            count = max(0, min(12, int(f.get("requestCount", 12))))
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
                "shutdownTimeout": 0,
                "distanceUnit": self.state["distance_unit"],
                "batteryLevel": 0,
            })
            return

        if msg_name == "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG":
            self.send_response_struct(msg_name, "UiResponseSetUserCommonConfig", {
                "result": res_u8,
                "showDateTime": self.state["show_datetime"],
                "standbyTimeout": self.state["standby_timeout"],
                "shutdownTimeout": 0,
                "distanceUnit": self.state["distance_unit"],
                "batteryLevel": 0,
            })
            return

        if msg_name == "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG":
            self.send_response_struct(msg_name, "UiResponseGetUserMediaConfig", {
                "result": res_u8,
                "burstCount": 1,
                "maxRecordDuration": 300,
                "recoilPreRecordSwitch": self.state["rav_sw"],
                "recoilPreRecordDuration": 10,
                "micSwitch": self.state["mic_sw"],
            })
            return

        if msg_name == "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG":
            self.send_response_struct(msg_name, "UiResponseSetUserMediaConfig", {
                "result": res_u8,
                "burstCount": 1,
                "maxRecordDuration": 300,
                "recoilPreRecordSwitch": self.state["rav_sw"],
                "recoilPreRecordDuration": 10,
                "micSwitch": self.state["mic_sw"],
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
            elif op == 2:
                ret_idx = max(1, min(len(items), int(f.get("distanceIndex", 1))))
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
                "precision": 0,
            })
        elif msg_name == "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE":
            self.send_notify("UiNotificationVideoOutputFreezing", {"state": self.state["freeze_sw"]})
        elif msg_name in ("MSG_4_REQ_RES_WIFI_SWITCH", "MSG_4_REQ_RES_BLUETOOTH_SWITCH"):
            self.send_notify("UiNotificationDeviceStatus", {
                "wifi": self.state["wifi_sw"], "bluetooth": self.state["bt_sw"],
            })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING":
            self.send_notify("UiNotificationInfraredPseudoColorMode", {"mode": self.state["pseudo_color"]})
        elif msg_name == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE":
            if int(f.get("sw", -1)) >= 0:
                self.send_notify("UiNotificationRangeFinderStatus", {"state": 1 if self.state["range_sw"] else 0})
            if int(f.get("rangeSwitch", -1)) == 1 and self.state["range_sw"]:
                self.send_notify("UiNotificationRangeData", {
                    "targetCount": 1,
                    "hasLocation": 0,
                    "firstDistance": 256.4,
                    "lastDistance": 256.4,
                })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE":
            self.send_notify("UiNotificationInfraredBadPixelCount", {
                "badPixelCount": int(self.state["bad_pixel_count"]),
            })
        elif msg_name == "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE":
            self.send_notify("UiNotificationInfraredHotPixelRepairCorrection", {
                "value": int(self.state["hot_pixel_val"]),
            })

    def coverage_summary(self):
        return {
            "notify_done": len(self.covered_notify),
            "notify_total": len(ZK1756_SUBSCRIBED_NOTIFICATIONS),
            "notify_missing": [n for n, _, _ in ZK1756_SUBSCRIBED_NOTIFICATIONS if n not in self.covered_notify],
            "req_done": len(self.covered_requests),
            "req_total": len(ZK1756_OUTBOUND_REQUESTS),
            "req_missing": [n for n in ZK1756_OUTBOUND_REQUESTS if n not in self.covered_requests],
            "rsp_done": len(self.covered_responses),
            "rsp_total": len(ZK1756_SUBSCRIBED_RESPONSES),
            "rsp_missing": [n for n in ZK1756_SUBSCRIBED_RESPONSES if n not in self.covered_responses],
        }

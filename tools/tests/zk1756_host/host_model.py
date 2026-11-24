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
]

# zk_ipc_bridge.c 订阅的主要响应回调
ZK1756_SUBSCRIBED_RESPONSES = [
    "MSG_4_REQ_RES_GET_VERSION_INFO",
    "MSG_4_REQ_RES_GET_WIFI_INFO",
    "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG",
    "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG",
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
})

REQ_TO_RESPONSE_STRUCT = dict(_rg_model.REQ_TO_RESPONSE_STRUCT)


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
        self.playing_file = ""

        self.state = {
            "zoom_value": 1.0,
            "zoom_precision": 1,
            "standby_timeout": 300,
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

        rsp_struct = REQ_TO_RESPONSE_STRUCT.get(msg_name)
        if rsp_struct:
            self.send_response_struct(msg_name, rsp_struct, {"result": res_u8})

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

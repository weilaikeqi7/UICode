"""Core system, DeviceAbility, UserConfig, Version & Resource paths capability."""

from __future__ import annotations

from typing import Any

from .base import CapabilityPlugin, ctrl


class SystemUiCapability(CapabilityPlugin):
    cap_id = "system_ui"
    title = "系统配置与硬件能力"
    tab_id = "tab_power_osd"
    tab_label = "电源/显示"
    keywords = "系统 版本 能力 ability time date format factory shutdown 用户配置"
    handled_requests = (
        "MSG_4_REQ_RES_GET_VERSION_INFO",
        "MSG_4_REQ_RES_SET_SYSTEM_TIME",
        "MSG_4_REQ_RES_FORMAT_DISK_PARTITION",
        "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING",
        "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG",
        "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG",
        "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG",
        "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG",
        "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG",
        "MSG_4_REQ_RES_EXIT_MENU_MODE",
        "MSG_4_REQ_RES_EXIT_DIALOG_BOX",
        "MSG_4_REQ_RES_SHUTDOWN",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        state.setdefault("lang", 0)
        state.setdefault("standby_timeout", 300)
        state.setdefault("shutdown_timeout", 0)
        state.setdefault("distance_unit", 0)
        state.setdefault("show_datetime", 1)
        state.setdefault("battery_display_mode", 1)
        state.setdefault("burst_count", 1)
        state.setdefault("max_record_sec", 300)
        state.setdefault("rav_sw", 0)
        state.setdefault("rav_dur", 10)
        state.setdefault("mic_sw", 0)
        state.setdefault("system_time", "")

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG":
            st["lang"] = fields.get("langType", 0)
            return "保存语言配置 langType=%s" % st["lang"]
        if msg_name == "MSG_4_REQ_RES_SET_SYSTEM_TIME":
            t = "%04d-%02d-%02d %02d:%02d:%02d" % (
                int(fields.get("year", 2026)), int(fields.get("month", 1)),
                int(fields.get("day", 1)), int(fields.get("hour", 0)),
                int(fields.get("minute", 0)), int(fields.get("second", 0)),
            )
            st["system_time"] = t
            return "设置系统时间 %s" % t
        if msg_name == "MSG_4_REQ_RES_GET_VERSION_INFO":
            return "查询软件版本 -> %s" % self.twin.version_str
        if msg_name == "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG":
            if int(fields.get("distanceUnit", -1)) >= 0:
                st["distance_unit"] = int(fields["distanceUnit"])
            if int(fields.get("standbyTimeout", -1)) >= 0:
                st["standby_timeout"] = int(fields["standbyTimeout"])
            if int(fields.get("shutdownTimeout", -1)) >= 0:
                st["shutdown_timeout"] = int(fields["shutdownTimeout"])
            if int(fields.get("showDateTime", -1)) >= 0:
                st["show_datetime"] = int(fields["showDateTime"])
            if int(fields.get("batteryLevel", -1)) >= 0:
                st["battery_display_mode"] = int(fields["batteryLevel"])
            return "更新通用配置 %s" % fields
        if msg_name == "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG":
            if int(fields.get("burstCount", -1)) >= 0:
                st["burst_count"] = int(fields["burstCount"])
            if int(fields.get("maxRecordDuration", -1)) >= 0:
                st["max_record_sec"] = int(fields["maxRecordDuration"])
            if int(fields.get("recoilPreRecordSwitch", -1)) >= 0:
                st["rav_sw"] = int(fields["recoilPreRecordSwitch"])
            if int(fields.get("recoilPreRecordDuration", -1)) >= 0:
                st["rav_dur"] = int(fields["recoilPreRecordDuration"])
            if int(fields.get("micSwitch", -1)) >= 0:
                st["mic_sw"] = int(fields["micSwitch"])
            return "更新媒体配置 %s" % fields
        if msg_name == "MSG_4_REQ_RES_FORMAT_DISK_PARTITION":
            self.twin.media_library = []
            st["sd_percent"] = 0
            st["sd_avail_gb"] = 64.0
            return "模拟格式化 SD 卡 (剩余 64.0GB)"
        if msg_name == "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING":
            self.twin.reset_reticle_profiles()
            self.twin.reset_media_library()
            st["pseudo_color"] = 0
            st["zoom_value"] = 1.0
            st["freeze_sw"] = 0
            st["declination"] = 0.0
            return "模拟恢复出厂默认配置"
        if msg_name in ("MSG_4_REQ_RES_EXIT_MENU_MODE", "MSG_4_REQ_RES_EXIT_DIALOG_BOX",
                        "MSG_4_REQ_RES_SHUTDOWN", "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG",
                        "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG"):
            return "执行 %s" % msg_name
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_GET_VERSION_INFO":
            mid, mtext = self.twin.link.encode_rsp_version(res_u8, self.twin.version_str)
            self.twin.send_raw_response(msg_name, mid, mtext, {"result": res_u8, "version": self.twin.version_str})
            return True
        if msg_name == "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG":
            self.twin.send_response_struct(msg_name, "UiResponseGetUserCommonConfig", {
                "result": res_u8,
                "showDateTime": int(st["show_datetime"]),
                "standbyTimeout": int(st["standby_timeout"]),
                "shutdownTimeout": int(st["shutdown_timeout"]),
                "distanceUnit": int(st["distance_unit"]),
                "batteryLevel": int(st["battery_display_mode"]),
            })
            return True
        if msg_name == "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG":
            self.twin.send_response_struct(msg_name, "UiResponseSetUserCommonConfig", {
                "result": res_u8,
                "showDateTime": int(st["show_datetime"]),
                "standbyTimeout": int(st["standby_timeout"]),
                "shutdownTimeout": int(st["shutdown_timeout"]),
                "distanceUnit": int(st["distance_unit"]),
                "batteryLevel": int(st["battery_display_mode"]),
            })
            if self.twin.closed_loop and res == 0 and int(fields.get("showDateTime", -1)) >= 0:
                self.twin.send_notify("UiNotificationOsdShowSwitch", {
                    "all": -1, "datetime": int(st["show_datetime"]),
                })
            return True
        if msg_name == "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG":
            self.twin.send_response_struct(msg_name, "UiResponseGetUserMediaConfig", {
                "result": res_u8,
                "burstCount": int(st["burst_count"]),
                "maxRecordDuration": int(st["max_record_sec"]),
                "recoilPreRecordSwitch": int(st["rav_sw"]),
                "recoilPreRecordDuration": int(st["rav_dur"]),
                "micSwitch": int(st["mic_sw"]),
            })
            return True
        if msg_name == "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG":
            self.twin.send_response_struct(msg_name, "UiResponseSetUserMediaConfig", {
                "result": res_u8,
                "burstCount": int(st["burst_count"]),
                "maxRecordDuration": int(st["max_record_sec"]),
                "recoilPreRecordSwitch": int(st["rav_sw"]),
                "recoilPreRecordDuration": int(st["rav_dur"]),
                "micSwitch": int(st["mic_sw"]),
            })
            return True
        if msg_name == "MSG_4_REQ_RES_FORMAT_DISK_PARTITION":
            self.twin.send_response_struct(msg_name, "UiResponseFormatDisk", {"result": res_u8})
            if self.twin.closed_loop and res == 0:
                self.twin.send_notify("UiNotificationPeripheralRealTimeInfo", {
                    "sdPercent": int(st["sd_percent"]),
                    "externalPower": int(st["ext_power"]),
                    "batteryPercent": int(st["battery_percent"]),
                    "sdAvailableGB": float(st["sd_avail_gb"]),
                })
            return True
        if msg_name == "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING":
            self.twin.send_response_struct(msg_name, "UiResponseRestoreFactory", {"result": res_u8})
            if self.twin.closed_loop and res == 0:
                self.twin.send_notify("UiNotificationObserveMode", {
                    "mainScreenMode": int(st.get("main_mode", 0)),
                    "pipMode": int(st.get("pip_mode", 0)),
                })
                self.twin.send_notify("UiNotificationInfraredPseudoColorMode", {
                    "mode": int(st.get("pseudo_color", 0)),
                })
                self.twin.send_notify("UiNotificationVideoZoomInfo", {
                    "zoomValue": float(st.get("zoom_value", 1.0)),
                    "precision": int(st.get("zoom_precision", 1)),
                })
                if self.twin.manifest_id == "bs7535" or "reticle" in self.twin.capabilities:
                    self.twin.send_reticle_overall()
            return True
        return False

    def ui_groups(self) -> list[dict[str, Any]]:
        ab = self.manifest.get("defaults", {}).get("device_ability", {})
        kw = self.keywords
        return [{
            "id": "grp_system_ability",
            "label": "设备硬件能力裁剪 (DeviceAbility)",
            "description": "下发 MSG_4_NOTIFY_DEVICE_ABILITY：动态裁剪菜单入口（多光谱融合 / GNSS / 罗盘 / 测距 / 云台）",
            "tab_id": "tab_power_osd",
            "tab_label": "电源/显示",
            "keywords": kw,
            "controls": [
                ctrl("send_full_ability", "button", "解锁当前产品全部硬件能力",
                     role="primary", keywords=kw,
                     action=[{"op": "notify", "struct": "UiNotificationDeviceAbility",
                              "values": dict(ab)}]),
                ctrl("send_minimal_ability", "button", "裁剪为无 GNSS / 无云台",
                     keywords=kw,
                     action=[{"op": "notify", "struct": "UiNotificationDeviceAbility",
                              "values": {**ab, "gnssCount": 0, "panTiltCount": 0}}]),
            ],
        }]

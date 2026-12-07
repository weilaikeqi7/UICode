"""Wireless (WiFi / Bluetooth / SLE) capability with automatic password redaction."""

from __future__ import annotations

from typing import Any

from .base import CapabilityPlugin, ctrl


class WirelessCapability(CapabilityPlugin):
    cap_id = "wireless"
    title = "无线网络 (WiFi/BT/SLE)"
    tab_id = "tab_peripherals"
    tab_label = "外设/无线"
    keywords = "WiFi 密码 蓝牙 星闪 bluetooth ble sle network ssid"
    handled_requests = (
        "MSG_4_REQ_RES_WIFI_SWITCH",
        "MSG_4_REQ_RES_GET_WIFI_INFO",
        "MSG_4_REQ_RES_BLUETOOTH_SWITCH",
        "MSG_4_REQ_RES_STAR_FLASH_SWITCH",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        state.setdefault("wifi_sw", 1)
        state.setdefault("bt_sw", 1)
        state.setdefault("sle_sw", 0)

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_WIFI_SWITCH":
            st["wifi_sw"] = int(fields.get("sw", 0))
            return "WiFi=%s" % st["wifi_sw"]
        if msg_name == "MSG_4_REQ_RES_BLUETOOTH_SWITCH":
            st["bt_sw"] = int(fields.get("sw", 0))
            return "蓝牙=%s" % st["bt_sw"]
        if msg_name == "MSG_4_REQ_RES_STAR_FLASH_SWITCH":
            st["sle_sw"] = int(fields.get("sw", 0))
            return "星闪SLE=%s" % st["sle_sw"]
        if msg_name == "MSG_4_REQ_RES_GET_WIFI_INFO":
            return "查询 WiFi 信息 -> %s (密码已脱敏)" % self.twin.wifi_ssid
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        if msg_name == "MSG_4_REQ_RES_GET_WIFI_INFO":
            mid, mtext = self.twin.link.encode_rsp_wifi(
                res_u8, self.twin.wifi_ssid, self.twin.wifi_password, self.twin.wifi_url
            )
            self.twin.send_raw_response(msg_name, mid, mtext, {
                "result": res_u8,
                "ssid": self.twin.wifi_ssid,
                "password": self.twin.wifi_password,
                "url": self.twin.wifi_url,
            })
            return True
        return False

    def closed_loop_notify(self, msg_name: str, fields: dict[str, Any]) -> None:
        st = self.twin.state
        if msg_name in ("MSG_4_REQ_RES_WIFI_SWITCH", "MSG_4_REQ_RES_BLUETOOTH_SWITCH", "MSG_4_REQ_RES_STAR_FLASH_SWITCH"):
            self.twin.send_notify("UiNotificationDeviceStatus", {
                "wifi": int(st["wifi_sw"]),
                "bluetooth": int(st["bt_sw"]),
                "sle": int(st["sle_sw"]),
            })

    def ui_groups(self) -> list[dict[str, Any]]:
        defaults = self.manifest.get("defaults", {})
        cov_notifs = set((self.manifest.get("coverage") or {}).get("notifications") or ())
        kw = self.keywords
        groups: list[dict[str, Any]] = []

        if not cov_notifs or "MSG_4_NOTIFY_DEVICE_STATUS" in cov_notifs or self.twin.manifest_id in ("bs7535", "zk1756"):
            groups.append({
                "id": "grp_wireless_status",
                "label": "无线模块状态 (DeviceStatus)",
                "description": "下发 MSG_4_NOTIFY_DEVICE_STATUS：更新状态栏 WiFi / 蓝牙 / 星闪在线图标",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw,
                "controls": [
                    ctrl("wifi_status", "check", "WiFi", default=True, keywords=kw),
                    ctrl("bt_status", "check", "蓝牙", default=True, keywords=kw),
                    ctrl("sle_status", "check", "星闪", default=False, keywords=kw),
                    ctrl("send_wireless_status", "button", "按上方勾选推送无线状态",
                         role="primary", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationDeviceStatus",
                                  "values": {"wifi": {"control": "wifi_status"},
                                             "bluetooth": {"control": "bt_status"},
                                             "sle": {"control": "sle_status"}}}]),
                ],
            })

        kw_wifi = kw + " 密码 热点 ssid"
        groups.append({
            "id": "grp_wifi_info",
            "label": "WiFi 热点信息回包 (GET_WIFI_INFO · 密码脱敏)",
            "description": "手动回包 MSG_4_REQ_RES_GET_WIFI_INFO：协议日志与 Trace 自动脱敏明文密码，UI 端接收真实热点参数",
            "tab_id": self.tab_id,
            "tab_label": self.tab_label,
            "keywords": kw_wifi,
            "controls": [
                ctrl("wifi_ssid", "entry", "WiFi SSID", default=defaults.get("wifi_ssid", "DEV_AP"), keywords=kw_wifi),
                ctrl("wifi_password", "entry", "WiFi 密码", default=defaults.get("wifi_password", "12345678"),
                     keywords=kw_wifi, note="日志窗口自动屏蔽明文，仅对模拟器/板端真实发包"),
                ctrl("send_wifi_info_rsp", "button", "按上方参数回包 GET_WIFI_INFO",
                     role="primary", keywords=kw_wifi,
                     action=[{"op": "response", "raw": "wifi", "msg": "MSG_4_REQ_RES_GET_WIFI_INFO",
                              "values": {"ssid": {"control": "wifi_ssid"},
                                         "password": {"control": "wifi_password"}}}]),
            ],
        })
        return groups

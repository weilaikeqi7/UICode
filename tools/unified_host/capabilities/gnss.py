"""GNSS positioning capability plugin."""

from __future__ import annotations

from typing import Any

from .base import CapabilityPlugin, ctrl


class GnssCapability(CapabilityPlugin):
    cap_id = "gnss"
    title = "卫星定位 (GNSS)"
    tab_id = "tab_peripherals"
    tab_label = "外设/无线"
    keywords = "GNSS 卫星 经纬度 高斯 定位 satellite"
    handled_requests = (
        "MSG_4_REQ_RES_GNSS_SWITCH",
        "MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING",
        "MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        state.setdefault("gnss_sw", 1)
        state.setdefault("gnss_sys", 0)
        state.setdefault("coord_sys", 0)

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_GNSS_SWITCH":
            st["gnss_sw"] = int(fields.get("sw", 0))
            return "GNSS 开关=%s" % st["gnss_sw"]
        if msg_name == "MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING":
            st["gnss_sys"] = int(fields.get("system", 0))
            return "GNSS 定位系统=%s" % st["gnss_sys"]
        if msg_name == "MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING":
            st["coord_sys"] = int(fields.get("system", 0))
            return "GNSS 坐标系=%s" % st["coord_sys"]
        return None

    def ui_groups(self) -> list[dict[str, Any]]:
        kw = self.keywords
        return [{
            "id": "grp_gnss",
            "label": "GNSS 卫星定位数据 (GnssData)",
            "description": "下发 MSG_4_NOTIFY_GNSS_DATA：更新底部经纬度/高斯坐标栏与可见星数（首次有效定位后显示坐标栏）",
            "tab_id": self.tab_id,
            "tab_label": self.tab_label,
            "keywords": kw,
            "controls": [
                ctrl("gnss_valid", "check", "定位有效", default=True, keywords=kw),
                ctrl("gnss_sats", "spin", "可见星数", default=12, min=0, max=64, step=1, keywords=kw),
                ctrl("gnss_lon", "entry", "经度(°)", default=116.3912, min=-180.0, max=180.0, keywords=kw),
                ctrl("gnss_lat", "entry", "纬度(°)", default=39.9073, min=-90.0, max=90.0, keywords=kw),
                ctrl("send_gnss", "button", "按上方参数推送 GNSS 定位", role="primary", keywords=kw,
                     action=[{"op": "notify", "struct": "UiNotificationGnssData",
                              "values": {"valid": {"control": "gnss_valid"},
                                         "satelliteCount": {"control": "gnss_sats"},
                                         "gaussZone": 20, "gaussX": 4421000.0, "gaussY": 448000.0,
                                         "longitude": {"control": "gnss_lon"},
                                         "latitude": {"control": "gnss_lat"}, "altitude": 52.0}}]),
                ctrl("gnss_lost", "button", "失锁无效定位 (valid=0, 0星)", role="preset", keywords=kw,
                     action=[{"op": "notify", "struct": "UiNotificationGnssData",
                              "values": {"valid": 0, "satelliteCount": 0,
                                         "gaussZone": 0, "gaussX": 0.0, "gaussY": 0.0,
                                         "longitude": 0.0, "latitude": 0.0, "altitude": 0.0}}]),
            ],
        }]

"""PTZ pan-tilt capability plugin (mounted dynamically only when product has PTZ)."""

from __future__ import annotations

from typing import Any

from .base import CapabilityPlugin, ctrl


class PtzCapability(CapabilityPlugin):
    cap_id = "ptz"
    title = "云台控制 (PTZ)"
    tab_id = "tab_peripherals"
    tab_label = "外设/无线"
    keywords = "云台 PTZ pan tilt 方位 俯仰 速率 panTiltCount"
    handled_requests = (
        "MSG_4_REQ_RES_GET_PERIPHERAL_PANTILT_PARA",
        "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL",
        "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        state.setdefault("ptz_h_speed", 4)
        state.setdefault("ptz_v_speed", 4)
        state.setdefault("pan", 12.0)
        state.setdefault("tilt", -4.0)

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL":
            return "云台运动 direction=%s ctrlType=%s" % (fields.get("direction"), fields.get("ctrlType"))
        if msg_name == "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST":
            if fields.get("direction") == 0:
                st["ptz_h_speed"] = fields.get("ctrlType", 0)
            else:
                st["ptz_v_speed"] = fields.get("ctrlType", 0)
            return "云台速率 direction=%s speed=%s" % (fields.get("direction"), fields.get("ctrlType"))
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        if msg_name in ("MSG_4_REQ_RES_PANTILT_MOVING_CONTROL", "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST"):
            sname = (
                "UiResponsePanTiltMoveControl"
                if msg_name == "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL"
                else "UiResponsePanTiltSpeedControl"
            )
            self.twin.send_response_struct(msg_name, sname, {
                "direction": fields.get("direction", 0),
                "ctrlType": fields.get("ctrlType", 0),
                "result": res_u8,
            })
            if self.twin.closed_loop and res == 0 and msg_name == "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL":
                direction = fields.get("direction", 0)
                ctrl_type = fields.get("ctrlType", 0)
                if direction == 0:
                    self.twin.send_notify("UiNotificationPanTiltHorizontalRunningStatus", {"state": ctrl_type})
                else:
                    self.twin.send_notify("UiNotificationPanTiltVerticalRunningStatus", {"state": ctrl_type})
            return True
        return False

    def ui_groups(self) -> list[dict[str, Any]]:
        st = self.manifest.get("defaults", {}).get("state", {})
        kw = self.keywords
        return [{
            "id": "grp_ptz",
            "label": "云台角度与运行状态 (PTZ · panTiltCount>0)",
            "description": "下发水平/垂直角度及运行状态通知：验证云台角度显示与运动方向指示",
            "tab_id": self.tab_id,
            "tab_label": self.tab_label,
            "keywords": kw,
            "controls": [
                ctrl("ptz_pan_angle", "entry", "水平角(°)", default=float(st.get("pan", 12.0)),
                     min=-360.0, max=360.0, keywords=kw),
                ctrl("ptz_tilt_angle", "entry", "俯仰角(°)", default=float(st.get("tilt", -4.0)),
                     min=-90.0, max=90.0, keywords=kw),
                ctrl("send_ptz_angles", "button", "按上方角度推送云台坐标", role="primary", keywords=kw,
                     action=[
                         {"op": "notify", "struct": "UiNotificationPanTiltHorizontalAngle",
                          "values": {"angle": {"control": "ptz_pan_angle"}}},
                         {"op": "notify", "struct": "UiNotificationPanTiltVerticalAngle",
                          "values": {"angle": {"control": "ptz_tilt_angle"}}},
                     ]),
                ctrl("send_ptz_stop", "button", "停止水平/垂直运动 (state=0)", role="preset", keywords=kw,
                     action=[
                         {"op": "notify", "struct": "UiNotificationPanTiltHorizontalRunningStatus", "values": {"state": 0}},
                         {"op": "notify", "struct": "UiNotificationPanTiltVerticalRunningStatus", "values": {"state": 0}},
                     ]),
                ctrl("send_ptz_right", "button", "水平右转运行 (state=1)", role="preset", keywords=kw,
                     action=[
                         {"op": "notify", "struct": "UiNotificationPanTiltHorizontalRunningStatus", "values": {"state": 1}},
                     ]),
                ctrl("send_ptz_up", "button", "垂直上仰运行 (state=1)", role="preset", keywords=kw,
                     action=[
                         {"op": "notify", "struct": "UiNotificationPanTiltVerticalRunningStatus", "values": {"state": 1}},
                     ]),
            ],
        }]

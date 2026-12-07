"""Electronic compass attitude, magnetic declination & 24-pt calibration plugin."""

from __future__ import annotations

import math
import time
from typing import Any

from .base import CapabilityPlugin, ctrl


class CompassCapability(CapabilityPlugin):
    cap_id = "compass"
    title = "电子罗盘与姿态"
    tab_id = "tab_peripherals"
    tab_label = "外设/无线"
    keywords = "罗盘 姿态 航向 俯仰 横滚 yaw pitch roll 磁偏角 declination 校准"
    handled_requests = (
        "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA",
        "MSG_4_REQ_RES_COMPASS_SWITCH",
        "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION",
        "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG",
        "MSG_4_REQ_RES_COMPASS_START_CALIBRATION",
        "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        state.setdefault("compass_sw", 1)
        state.setdefault("yaw", 358.0)
        state.setdefault("pitch", 1.5)
        state.setdefault("roll", -2.0)
        state.setdefault("declination", 2.5)
        state.setdefault("compass_cap", {
            "supportsManualCalibration": 1,
            "supportsCalibrationEvaluation": 1,
            "supportsSampleCountDuringCalibration": 1,
        })
        self.calib_sim = {"active": False, "points": 0, "total": 24, "score": 0, "last_ts": 0.0}
        self._sensor_phase = 0
        self._sensor_last_ts = 0.0

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_COMPASS_SWITCH":
            st["compass_sw"] = int(fields.get("sw", 1))
            return "罗盘开关=%d" % st["compass_sw"]
        if msg_name == "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION":
            st["declination"] = float(fields.get("declination", 0.0))
            return "设置磁偏角=%.2f°" % st["declination"]
        if msg_name == "MSG_4_REQ_RES_COMPASS_START_CALIBRATION":
            total = max(1, int(fields.get("number", 24) or 24))
            self.calib_sim = {
                "active": True, "points": 2, "total": total, "score": 255, "last_ts": time.monotonic(),
            }
            return "启动罗盘校准模拟 (2/%d)" % total
        if msg_name == "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION":
            self.calib_sim["active"] = False
            return "停止罗盘校准 saveFlag=%s" % fields.get("saveFlag", 0)
        if msg_name in ("MSG_4_REQ_RES_COMPASS_SAVE_CONFIG", "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA"):
            return "处理 %s" % msg_name
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        if msg_name == "MSG_4_REQ_RES_GET_PERIPHERAL_COMPASS_PARA":
            cc = self.twin.state["compass_cap"]
            self.twin.send_response_struct(msg_name, "UiResponseGetPeripheralCompassParameters", {
                "result": res_u8,
                "supportsManualCalibration": int(cc["supportsManualCalibration"]),
                "supportsCalibrationEvaluation": int(cc["supportsCalibrationEvaluation"]),
                "supportsSampleCountDuringCalibration": int(cc["supportsSampleCountDuringCalibration"]),
            })
            return True
        return False

    def closed_loop_notify(self, msg_name: str, fields: dict[str, Any]) -> None:
        if msg_name == "MSG_4_REQ_RES_COMPASS_START_CALIBRATION":
            self.twin.send_notify("UiNotificationCompassCalibrationScore", {
                "score": int(self.calib_sim["score"]),
                "totalPoints": int(self.calib_sim["total"]),
                "calibratedPoints": int(self.calib_sim["points"]),
            })
        elif msg_name == "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG":
            self.twin.send_notify("UiNotificationInitialMagneticDeclination", {
                "magneticDeclination": float(self.twin.state["declination"]),
            })

    def tick(self, now: float) -> bool:
        st = self.twin.state
        changed = False
        if self.calib_sim["active"] and (now - self.calib_sim["last_ts"]) >= 0.45:
            self.calib_sim["last_ts"] = now
            tot = max(1, int(self.calib_sim["total"]))
            pts = min(tot, int(self.calib_sim["points"]) + 2)
            self.calib_sim["points"] = pts
            done = pts >= tot
            score = 92 if done else 255
            self.calib_sim["score"] = score
            self.twin.send_notify("UiNotificationCompassCalibrationScore", {
                "score": score, "totalPoints": tot, "calibratedPoints": pts,
            })
            st["yaw"] = float((pts * 15) % 360)
            st["pitch"] = round(6.0 * math.sin(pts * 0.4), 1)
            st["roll"] = round(10.0 * math.cos(pts * 0.4), 1)
            self.twin.send_notify("UiNotificationCompassData", {
                "yaw": st["yaw"], "pitch": st["pitch"], "roll": st["roll"],
            })
            if done:
                self.calib_sim["active"] = False
            changed = True

        if self.twin.live_sensor_sim and not self.calib_sim["active"] and (now - self._sensor_last_ts) >= 0.8:
            self._sensor_last_ts = now
            self._sensor_phase = (self._sensor_phase + 1) % 360
            ph = self._sensor_phase * 0.12
            st["yaw"] = round((float(st["yaw"]) + 1.5) % 360.0, 1)
            st["pitch"] = round(4.5 * math.sin(ph), 1)
            st["roll"] = round(8.0 * math.cos(ph), 1)
            self.twin.send_notify("UiNotificationCompassData", {
                "yaw": st["yaw"], "pitch": st["pitch"], "roll": st["roll"],
            })
            changed = True
        return changed

    def ui_groups(self) -> list[dict[str, Any]]:
        st = self.manifest.get("defaults", {}).get("state", {})
        kw = self.keywords
        kw_dec = kw + " 磁偏角 declination rtl -12"
        return [
            {
                "id": "grp_compass",
                "label": "电子罗盘实时姿态 (CompassData)",
                "description": "下发 MSG_4_NOTIFY_COMPASS_DATA：刷新 HUD 方位刻度、俯仰尺与滚转圆弧；可勾选滑块即时推送或自动姿态模拟",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw,
                "controls": [
                    ctrl("compass_yaw", "slider", "航向 Yaw(°)", default=float(st.get("yaw", 358.0)),
                         min=0.0, max=360.0, step=0.5, keywords=kw),
                    ctrl("compass_pitch", "slider", "俯仰 Pitch(°)", default=float(st.get("pitch", 1.5)),
                         min=-90.0, max=90.0, step=0.5, keywords=kw),
                    ctrl("compass_roll", "slider", "横滚 Roll(°)", default=float(st.get("roll", -2.0)),
                         min=-180.0, max=180.0, step=0.5, keywords=kw),
                    ctrl("compass_live_send", "check", "拖动滑块即时推送", default=False, keywords=kw),
                    ctrl("dynamic_attitude", "check", "动态姿态模拟", default=False, policy="live_sensor_sim",
                         keywords=kw),
                    ctrl("send_compass", "button", "按上方姿态推送罗盘数据", role="primary", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationCompassData",
                                  "values": {"yaw": {"control": "compass_yaw"},
                                             "pitch": {"control": "compass_pitch"},
                                             "roll": {"control": "compass_roll"}}}]),
                    ctrl("compass_north", "button", "正北水平 (0° / 0° / 0°)", role="preset", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationCompassData",
                                  "values": {"yaw": 0.0, "pitch": 0.0, "roll": 0.0}}]),
                    ctrl("compass_tilt_sample", "button", "典型倾斜 (358° / 1.5° / -2.0°)", role="preset", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationCompassData",
                                  "values": {"yaw": 358.0, "pitch": 1.5, "roll": -2.0}}]),
                ],
            },
            {
                "id": "grp_compass_declination",
                "label": "初始磁偏角 (MagneticDeclination)",
                "description": "下发 MSG_4_NOTIFY_MAGNETIC_DECLINATION：同步罗盘子菜单磁偏角（可用 -12.05° 检验阿拉伯语 RTL 负号方向）",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_dec,
                "controls": [
                    ctrl("magnetic_declination", "entry", "磁偏角(°)", default=float(st.get("declination", -12.05)),
                         min=-180.0, max=180.0, keywords=kw_dec),
                    ctrl("send_declination", "button", "按上方参数推送磁偏角", role="primary", keywords=kw_dec,
                         action=[{"op": "notify", "struct": "UiNotificationInitialMagneticDeclination",
                                  "values": {"magneticDeclination": {"control": "magnetic_declination"}}}]),
                    ctrl("declination_rtl_neg", "button", "RTL 边界 · -12.05°", role="preset", keywords=kw_dec,
                         action=[{"op": "notify", "struct": "UiNotificationInitialMagneticDeclination",
                                  "values": {"magneticDeclination": -12.05}}]),
                    ctrl("declination_zero", "button", "归零 · 0.00°", role="preset", keywords=kw_dec,
                         action=[{"op": "notify", "struct": "UiNotificationInitialMagneticDeclination",
                                  "values": {"magneticDeclination": 0.0}}]),
                ],
            },
        ]

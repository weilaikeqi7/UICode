"""Laser range finder (LRF) & cooling countdown capability plugin."""

from __future__ import annotations

import time
from typing import Any

from .base import CapabilityPlugin, ctrl


class LrfCapability(CapabilityPlugin):
    cap_id = "lrf"
    title = "激光测距 (LRF)"
    tab_id = "tab_peripherals"
    tab_label = "外设/无线"
    keywords = "测距 LRF 激光 倒计时 目标距离 range"
    handled_requests = (
        "MSG_4_REQ_RES_RANGE_FINDER_OPERATE",
        "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST",
        "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        state.setdefault("range_sw", 0)
        state.setdefault("range_freq", 0)
        state.setdefault("range_dur", 60)
        self.lrf_sim = {"active": False, "countdown": 0, "continuous": False, "step": 0, "last_ts": 0.0}

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST":
            st["range_freq"] = int(fields.get("freq", 0))
            return "测距频率=%s" % st["range_freq"]
        if msg_name == "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST":
            st["range_dur"] = int(fields.get("duration", 60))
            return "测距时长=%ss" % st["range_dur"]
        if msg_name == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE":
            if int(fields.get("sw", -1)) >= 0:
                st["range_sw"] = int(fields["sw"])
                if st["range_sw"] == 0:
                    self.lrf_sim["active"] = False
            if int(fields.get("rangeSwitch", -1)) == 1:
                st["range_sw"] = 1
                dur = int(st.get("range_dur", 60))
                self.lrf_sim.update({
                    "active": True,
                    "countdown": max(0, dur),
                    "continuous": (dur < 0),
                    "step": 0,
                    "last_ts": time.monotonic(),
                })
            elif int(fields.get("rangeSwitch", -1)) == 0:
                self.lrf_sim["active"] = False
            return "测距机操作 sw=%s rangeSwitch=%s" % (fields.get("sw"), fields.get("rangeSwitch"))
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        if msg_name == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE":
            self.twin.send_response_struct(msg_name, "UiResponseRangeFinderOperate", {
                "result": max(-128, min(127, res)),
            })
            if self.twin.closed_loop and res == 0:
                self.closed_loop_notify(msg_name, fields)
            return True
        return False

    def closed_loop_notify(self, msg_name: str, fields: dict[str, Any]) -> None:
        if msg_name != "MSG_4_REQ_RES_RANGE_FINDER_OPERATE":
            return
        st = self.twin.state
        sent_status = False
        if int(fields.get("sw", -1)) >= 0:
            self.twin.send_notify("UiNotificationRangeFinderStatus", {"state": 1 if st["range_sw"] else 0})
            sent_status = True
            if not st["range_sw"]:
                self.twin.send_notify("UiNotificationRangeCountdown", {"countDown": 0})
        if int(fields.get("rangeSwitch", -1)) == 1 and st["range_sw"]:
            if not sent_status:
                self.twin.send_notify("UiNotificationRangeFinderStatus", {"state": 1})
            if self.twin.manifest_id == "bs7535":
                self.twin.send_notify("UiNotificationRangeData", {
                    "targetCount": 2, "hasLocation": 0,
                    "firstDistance": 1000.0, "lastDistance": 1240.0,
                })
                if not self.lrf_sim["continuous"] and int(self.lrf_sim["countdown"]) > 0:
                    self.twin.send_notify("UiNotificationRangeCountdown", {
                        "countDown": int(self.lrf_sim["countdown"]),
                    })
            elif self.twin.manifest_id == "zk1756":
                self.twin.send_notify("UiNotificationRangeData", {
                    "targetCount": 1, "hasLocation": 0,
                    "firstDistance": 256.4, "lastDistance": 256.4,
                })
        elif int(fields.get("rangeSwitch", -1)) == 0:
            self.twin.send_notify("UiNotificationRangeCountdown", {"countDown": 0})

    def tick(self, now: float) -> bool:
        st = self.twin.state
        if not (self.lrf_sim["active"] and (now - self.lrf_sim["last_ts"]) >= 1.0):
            return False
        self.lrf_sim["last_ts"] = now
        if st.get("range_sw"):
            st_idx = int(self.lrf_sim["step"])
            self.lrf_sim["step"] = st_idx + 1
            jitter = (st_idx % 5) * 1.2 - 2.4
            self.twin.send_notify("UiNotificationRangeData", {
                "targetCount": 2, "hasLocation": 0,
                "firstDistance": round(1000.0 + jitter, 1),
                "lastDistance": round(1240.0 + jitter * 1.5, 1),
            })
            if not self.lrf_sim["continuous"] and int(self.lrf_sim["countdown"]) > 0:
                self.lrf_sim["countdown"] = max(0, int(self.lrf_sim["countdown"]) - 1)
                self.twin.send_notify("UiNotificationRangeCountdown", {
                    "countDown": int(self.lrf_sim["countdown"]),
                })
                if self.lrf_sim["countdown"] == 0:
                    self.lrf_sim["active"] = False
            elif int(st.get("range_freq", 0)) == 0 and int(st.get("range_dur", 0)) == 0:
                self.lrf_sim["active"] = False
            return True
        self.lrf_sim["active"] = False
        return False

    def ui_groups(self) -> list[dict[str, Any]]:
        cov_notifs = set((self.manifest.get("coverage") or {}).get("notifications") or ())
        kw = self.keywords
        groups: list[dict[str, Any]] = [
            {
                "id": "grp_lrf",
                "label": "激光测距结果 (RangeData)",
                "description": "下发 MSG_4_NOTIFY_RANGE_FINDER_STATUS + RANGE_DATA：开启测距并刷新首/末目标距离读数",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw,
                "controls": [
                    ctrl("lrf_dist1", "entry", "首目标距离(m)", default=1000.0, min=0.0, max=50000.0, keywords=kw),
                    ctrl("lrf_dist2", "entry", "末目标距离(m)", default=1240.0, min=0.0, max=50000.0, keywords=kw),
                    ctrl("send_lrf_dual", "button", "按上方距离推送双目标测距", role="primary", keywords=kw,
                         action=[
                             {"op": "notify", "struct": "UiNotificationRangeFinderStatus", "values": {"state": 1}},
                             {"op": "notify", "struct": "UiNotificationRangeData",
                              "values": {"targetCount": 2, "hasLocation": 0,
                                         "firstDistance": {"control": "lrf_dist1"},
                                         "lastDistance": {"control": "lrf_dist2"}}},
                         ]),
                    ctrl("lrf_single_target", "button", "单目标 · 256.4m", role="preset", keywords=kw,
                         action=[
                             {"op": "notify", "struct": "UiNotificationRangeFinderStatus", "values": {"state": 1}},
                             {"op": "notify", "struct": "UiNotificationRangeData",
                              "values": {"targetCount": 1, "hasLocation": 0,
                                         "firstDistance": 256.4, "lastDistance": 256.4}},
                         ]),
                    ctrl("lrf_fail_ffff", "button", "测距失败占位 (targetCount=0)", role="preset", keywords=kw,
                         action=[
                             {"op": "notify", "struct": "UiNotificationRangeFinderStatus", "values": {"state": 1}},
                             {"op": "notify", "struct": "UiNotificationRangeData",
                              "values": {"targetCount": 0, "hasLocation": 0,
                                         "firstDistance": 0.0, "lastDistance": 0.0}},
                         ]),
                    ctrl("lrf_power_off", "button", "关闭测距机 (state=0)", role="preset", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationRangeFinderStatus", "values": {"state": 0}}]),
                ],
            },
        ]
        if not cov_notifs or "MSG_4_NOTIFY_RANGE_COUNT_DOWN" in cov_notifs or self.twin.manifest_id in ("bs7535", "rg26c"):
            kw_cd = kw + " 倒计时 冷却"
            groups.append({
                "id": "grp_lrf_countdown",
                "label": "连续测距倒计时 (RangeCountdown)",
                "description": "下发 MSG_4_NOTIFY_RANGE_COUNT_DOWN：控制 HUD 测距冷却/连测倒计时显示（0 表示隐藏）",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw_cd,
                "controls": [
                    ctrl("lrf_countdown", "spin", "连测倒计时(s)", default=58, min=0, max=999, step=1, keywords=kw_cd),
                    ctrl("send_lrf_cd", "button", "按上方秒数推送倒计时", role="primary", keywords=kw_cd,
                         action=[{"op": "notify", "struct": "UiNotificationRangeCountdown",
                                  "values": {"countDown": {"control": "lrf_countdown"}}}]),
                    ctrl("lrf_cd_clear", "button", "清除倒计时 (0s)", role="preset", keywords=kw_cd,
                         action=[{"op": "notify", "struct": "UiNotificationRangeCountdown",
                                  "values": {"countDown": 0}}]),
                ],
            })
        return groups

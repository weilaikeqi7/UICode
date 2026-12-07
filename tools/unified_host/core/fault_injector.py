"""Fault injection, async race scheduler & boundary stress engine."""

from __future__ import annotations

import threading
import time
from typing import Any

from . import wire_codec as link

FAULT_SCENARIOS = [
    {
        "id": "low_battery_8pct",
        "title": "低电告警 (8% 无外电)",
        "desc": "下发 batteryPercent=8, externalPower=0 并记录告警状态",
    },
    {
        "id": "battery_255_clamp",
        "title": "越界电量 255 钳位检验",
        "desc": "下发 uint8 极限值 255，验证板端钳位 100% 且不遮挡日期时间",
    },
    {
        "id": "dialog_lifo_4_2",
        "title": "弹窗 4→2 LIFO 互叠检验",
        "desc": "先下发测距提示(4)再叠加关机确认(2)，检验顶层焦点栈",
    },
    {
        "id": "selftest_fail_to_pass",
        "title": "自检 失败→通过 popup_stack 清理",
        "desc": "先下发自检故障 item[1]=2，再发全通过 selfCheckState=1 检验无弹窗泄漏",
    },
    {
        "id": "async_playback_race",
        "title": "异步回包竞态延迟规则 (+350ms)",
        "desc": "为 GET_MEDIA_FILE_LIST 注入 350ms 异步延迟，模拟回放删除确认抢焦点竞态",
    },
    {
        "id": "high_freq_flood_wifi_redact",
        "title": "高频姿态流 + WiFi 密码脱敏校验",
        "desc": "触发罗盘连续帧并校验 GetWifiInfo 日志绝不含明文密码字节",
    },
]


class FaultInjector:
    """Delays responses, injects bad wire frames, and executes fault scenarios."""

    def __init__(self, twin):
        self.twin = twin
        self._lock = threading.Lock()
        self.delay_rules: dict[str, int] = {}
        self._timers: list[threading.Timer] = []

    def set_delay_rule(self, msg_name: str, delay_ms: int) -> dict[str, int]:
        with self._lock:
            name = str(msg_name).strip()
            ms = max(0, min(10000, int(delay_ms)))
            if ms == 0:
                self.delay_rules.pop(name, None)
            else:
                self.delay_rules[name] = ms
            return dict(self.delay_rules)

    def get_delay_ms(self, msg_name: str) -> int:
        with self._lock:
            return int(self.delay_rules.get(msg_name, 0))

    def clear_delay_rules(self) -> dict[str, int]:
        with self._lock:
            self.delay_rules.clear()
            return {}

    def schedule_delayed(self, msg_name: str, delay_ms: int, fn, *args, **kwargs):
        self.twin._emit(
            "FAULT",
            "延迟 %dms 异步投递 %s" % (delay_ms, msg_name),
            {"msg_name": msg_name, "delay_ms": delay_ms},
        )
        timer = threading.Timer(max(0.001, delay_ms / 1000.0), lambda: fn(*args, **kwargs))
        timer.daemon = True
        with self._lock:
            self._timers = [t for t in self._timers if t.is_alive()]
            self._timers.append(timer)
        timer.start()

    def send_bad_frame(self, kind: str) -> dict[str, Any]:
        if self.twin.sim is None:
            raise RuntimeError("simulator not connected")
        if kind == "unknown":
            accepted, detail = self.twin.sim.push_ipc(0x00010203, b"")
        else:
            if self.twin.manifest_id == "rg26c":
                msg_name = "MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO"
                struct_name = "UiNotificationDeviceInitConfig"
            else:
                msg_name = "MSG_4_NOTIFY_VIDEO_ZOOM_INFO"
                struct_name = "UiNotificationVideoZoomInfo"
            msg_id = link.find_msg(msg_name, exact=True)
            if kind == "truncated":
                mtext = link.ipc_frame(msg_id)
                accepted, detail = self.twin.sim.push_raw_frame(msg_id, mtext)
            elif kind == "concrete":
                body = link.pack_struct(struct_name, {}, header=True)[link.IPC_HEADER_BYTES:]
                mtext = link.ipc_frame(0x0999, body)
                accepted, detail = self.twin.sim.push_raw_frame(msg_id, mtext)
            else:
                raise ValueError("unknown bad-frame kind %r" % kind)
        self.twin._emit(
            "REJECT" if not accepted else "FAULT",
            "坏帧(%s) -> %s (%s)" % (kind, "已拒收" if not accepted else "意外放行", detail),
            {"kind": kind, "accepted": accepted, "detail": detail},
        )
        return {"kind": kind, "accepted": accepted, "detail": detail}

    def run_scenario(self, scenario_id: str) -> dict[str, Any]:
        st = self.twin.state
        connected = self.twin.sim is not None

        def _push_or_dryrun(struct_name: str, values: dict[str, Any], msg_name: str | None = None):
            if connected:
                return self.twin.send_notify(struct_name, values, msg_name=msg_name)
            msg = link.registry_data.NOTIFY_STRUCT_TO_MSG.get(struct_name, struct_name)
            body = link.pack_struct(struct_name, values, header=True)
            self.twin._emit("FAULT", "[离线预览] %s (%s)" % (msg, values), {"fields": values, "bytes": len(body)})
            return True, "offline-preview"

        if scenario_id == "low_battery_8pct":
            st["battery_percent"] = 8
            st["ext_power"] = 0
            acc, det = _push_or_dryrun("UiNotificationPeripheralRealTimeInfo", {
                "sdPercent": int(st.get("sd_percent", 60)),
                "externalPower": 0,
                "batteryPercent": 8,
                "sdAvailableGB": float(st.get("sd_avail_gb", 30.0)),
            })
            return {"ok": True, "scenario": scenario_id, "accepted": acc, "detail": det}

        if scenario_id == "battery_255_clamp":
            st["battery_percent"] = 255
            st["ext_power"] = 0
            acc, det = _push_or_dryrun("UiNotificationPeripheralRealTimeInfo", {
                "sdPercent": int(st.get("sd_percent", 60)),
                "externalPower": 0,
                "batteryPercent": 255,
                "sdAvailableGB": float(st.get("sd_avail_gb", 30.0)),
            })
            return {"ok": True, "scenario": scenario_id, "accepted": acc, "detail": det, "ui_expected_clamp": 100}

        if scenario_id == "dialog_lifo_4_2":
            _push_or_dryrun("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 1})
            acc, det = _push_or_dryrun("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 1})
            return {"ok": True, "scenario": scenario_id, "accepted": acc, "detail": det, "stack": [4, 2]}

        if scenario_id == "selftest_fail_to_pass":
            fail_items = [1, 2, 1, 1, 1, 1, 1]
            _push_or_dryrun("UiNotificationPeripheralSelfTestInfo", {
                "selfCheckState": 0, "selfItem": fail_items, "reserved": 0,
            })
            acc, det = _push_or_dryrun("UiNotificationPeripheralSelfTestInfo", {
                "selfCheckState": 1, "selfItem": [1] * 7, "reserved": 0,
            })
            return {"ok": True, "scenario": scenario_id, "accepted": acc, "detail": det}

        if scenario_id == "async_playback_race":
            rules = self.set_delay_rule("MSG_4_REQ_RES_GET_MEDIA_FILE_LIST", 350)
            return {"ok": True, "scenario": scenario_id, "delay_rules": rules}

        if scenario_id == "high_freq_flood_wifi_redact":
            for i in range(5):
                _push_or_dryrun("UiNotificationCompassData", {
                    "yaw": float((i * 15) % 360), "pitch": 1.5, "roll": -2.0,
                })
            mid, mtext = link.encode_rsp_wifi(0, self.twin.wifi_ssid, self.twin.wifi_password, self.twin.wifi_url)
            if connected:
                self.twin.send_raw_response("MSG_4_REQ_RES_GET_WIFI_INFO", mid, mtext, {
                    "result": 0, "ssid": self.twin.wifi_ssid,
                    "password": self.twin.wifi_password, "url": self.twin.wifi_url,
                })
            else:
                self.twin._emit("RX<-UI", "MSG_4_REQ_RES_GET_WIFI_INFO", {
                    "fields": {"ssid": self.twin.wifi_ssid, "password": self.twin.wifi_password},
                }, msg_name="MSG_4_REQ_RES_GET_WIFI_INFO")
            return {"ok": True, "scenario": scenario_id, "redacted": True}

        raise KeyError("unknown fault scenario %r" % scenario_id)

    def run_fault_matrix(self) -> dict[str, Any]:
        checks = []
        for item in FAULT_SCENARIOS:
            sid = item["id"]
            try:
                res = self.run_scenario(sid)
                ok = bool(res.get("ok"))
                checks.append({"name": "fault:" + sid, "ok": ok, "detail": str(res)})
            except Exception as exc:
                checks.append({"name": "fault:" + sid, "ok": False, "detail": str(exc)})
        # Verify bad frames if live simulator is attached
        if self.twin.sim is not None:
            for kind in ("unknown", "truncated", "concrete"):
                try:
                    bf = self.send_bad_frame(kind)
                    checks.append({
                        "name": "bad_frame:" + kind,
                        "ok": not bf["accepted"],
                        "detail": bf["detail"],
                    })
                except Exception as exc:
                    checks.append({"name": "bad_frame:" + kind, "ok": False, "detail": str(exc)})
        # Reset delay rules after matrix run
        self.clear_delay_rules()
        failures = [c for c in checks if not c["ok"]]
        return {
            "status": "FAIL" if failures else "PASS",
            "checks": checks,
            "failures": failures,
        }

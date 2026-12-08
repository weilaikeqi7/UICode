"""Shared 9341 DeviceTwin kernel composing modular CapabilityPlugins."""

from __future__ import annotations

import datetime
import json
import time
from typing import Any

from ..capabilities import CAPABILITY_ORDER, CAPABILITY_REGISTRY
from ..capabilities.playback import make_default_media_library
from ..capabilities.reticle import make_default_reticle_profiles
from . import registry_data
from . import wire_codec as link
from .fault_injector import FaultInjector
from .transport import TraceRecorder

NOTIFY_STRUCT_TO_MSG = dict(registry_data.NOTIFY_STRUCT_TO_MSG)
REQ_TO_RESPONSE_STRUCT = dict(registry_data.REQ_TO_RESPONSE_STRUCT)


class DeviceTwin:
    """Product-agnostic 9341 virtual controller kernel assembled from a product manifest."""

    def __init__(self, product_or_manifest, sim=None, log_cb=None, stdout_log: bool = True):
        if hasattr(product_or_manifest, "manifest"):
            self.product = product_or_manifest
            self.manifest = product_or_manifest.manifest
        elif isinstance(product_or_manifest, dict):
            self.product = None
            self.manifest = product_or_manifest
        else:
            from ..products import get_product
            self.product = get_product(str(product_or_manifest))
            self.manifest = self.product.manifest

        prod_sec = self.manifest.get("product") or {}
        self.manifest_id = str(prod_sec.get("id") or "generic").lower()
        self.capabilities = tuple((self.manifest.get("capabilities") or {}).get("enabled") or ())

        self.sim = sim
        self.log_cb = log_cb
        self.stdout_log = stdout_log
        self.link = link

        self.auto_reply = True
        self.closed_loop = True
        self.result_code = 0
        self.live_sensor_sim = False

        defaults = self.manifest.get("defaults") or {}
        self.version_str = str(defaults.get("version_str") or (self.manifest_id.upper() + "_V1.0"))
        self.wifi_ssid = str(defaults.get("wifi_ssid") or (self.manifest_id.upper() + "_AP"))
        self.wifi_password = str(defaults.get("wifi_password") or "12345678")
        self.wifi_url = str(defaults.get("wifi_url") or "rtsp://192.168.1.1/live")

        self.media_library = make_default_media_library()
        self.reticle = make_default_reticle_profiles(gun_count=int(defaults.get("reticle_guns", 4) or 4))
        self.playing_file = ""

        self.state: dict[str, Any] = dict(defaults.get("state") or {})
        self.state.setdefault("last_pb_query", {})

        self.records: list[dict[str, Any]] = []
        self.tx_history: list[dict[str, Any]] = []
        self.covered_notify: set[str] = set()
        self.covered_requests: set[str] = set()
        self.covered_responses: set[str] = set()

        cov = self.manifest.get("coverage") or {}
        self._cov_notify = list(cov.get("notifications") or ())
        self._cov_requests = list(cov.get("requests") or ())
        self._cov_responses = list(cov.get("responses") or ())

        self.trace_recorder = TraceRecorder()
        self.fault_injector = FaultInjector(self)

        self.plugins: dict[str, Any] = {}
        self._request_handlers: dict[str, Any] = {}
        enabled_set = set(self.capabilities)
        for cap_id in CAPABILITY_ORDER:
            if enabled_set and cap_id not in enabled_set:
                continue
            cls = CAPABILITY_REGISTRY.get(cap_id)
            if cls is None:
                continue
            plugin = cls(self)
            plugin.init_state(self.state, defaults)
            self.plugins[cap_id] = plugin
            for req in getattr(plugin, "handled_requests", ()):
                self._request_handlers[req] = plugin

    # Convenience attributes expected by tests & legacy callers
    @property
    def selftest_sim(self):
        p = self.plugins.get("selftest_dialogs")
        return p.selftest_sim if p else {"active": False, "idx": 0, "items": [0] * 7, "last_ts": 0.0}

    @selftest_sim.setter
    def selftest_sim(self, val):
        p = self.plugins.get("selftest_dialogs")
        if p:
            p.selftest_sim = val

    @property
    def calib_sim(self):
        p = self.plugins.get("compass")
        return p.calib_sim if p else {"active": False, "points": 0, "total": 24, "score": 0, "last_ts": 0.0}

    @calib_sim.setter
    def calib_sim(self, val):
        p = self.plugins.get("compass")
        if p:
            p.calib_sim = val

    @property
    def lrf_sim(self):
        p = self.plugins.get("lrf")
        return p.lrf_sim if p else {"active": False, "countdown": 0, "continuous": False, "step": 0, "last_ts": 0.0}

    @lrf_sim.setter
    def lrf_sim(self, val):
        p = self.plugins.get("lrf")
        if p:
            p.lrf_sim = val

    @property
    def capture_sim(self):
        p = self.plugins.get("playback")
        return p.capture_sim if p else {"active": False, "end_ts": 0.0, "elapsed": 0.0}

    @capture_sim.setter
    def capture_sim(self, val):
        p = self.plugins.get("playback")
        if p:
            p.capture_sim = val

    @property
    def record_sim(self):
        p = self.plugins.get("playback")
        return p.record_sim if p else {"active": False, "start_ts": 0.0, "last_sec": -1, "last_ts": 0.0}

    @record_sim.setter
    def record_sim(self, val):
        p = self.plugins.get("playback")
        if p:
            p.record_sim = val

    # ---------------- Lifecycle ----------------
    def attach(self, sim):
        self.sim = sim
        if sim is None:
            pb = self.plugins.get("playback")
            if pb:
                pb.capture_sim["active"] = False
                pb.record_sim["active"] = False
                pb.record_sim["last_sec"] = -1

    def reset_media_library(self):
        self.media_library = make_default_media_library()
        self._emit("HANDLE", "重置模拟媒体库 (%d 条)" % len(self.media_library), {})

    def clear_media_library(self):
        self.media_library = []
        self._emit("HANDLE", "清空模拟媒体库 (0 条)", {})

    def reset_reticle_profiles(self):
        defaults = self.manifest.get("defaults") or {}
        self.reticle = make_default_reticle_profiles(gun_count=int(defaults.get("reticle_guns", 4) or 4))
        self._emit("HANDLE", "重置分划板模拟数据", {})

    def start_selftest_sim(self):
        p = self.plugins.get("selftest_dialogs")
        if p:
            return p.start_selftest_sim()
        return False, "selftest plugin disabled"

    def apply_camera_exposure(
        self,
        ae_auto: int = 1,
        exposure_us: int = 10000,
        min_exposure_us: int = 100,
        max_exposure_us: int = 33000,
        isp_dgain: int = 20,
        sensor_dgain: int = 20,
        sensor_again: int = 20,
        exposure_time_type: int | None = None,
        isp_dgain_type: int | None = None,
        sensor_dgain_type: int | None = None,
        sensor_again_type: int | None = None,
    ) -> dict[str, Any]:
        ae = 1 if int(ae_auto) != 0 else 0
        min_u = max(0, int(min_exposure_us))
        max_u = max(0, int(max_exposure_us))
        if min_u > 0 and max_u > 0 and max_u < min_u:
            min_u, max_u = max_u, min_u
        exp_u = max(0, int(exposure_us))
        isp_g = max(0, min(100, int(isp_dgain)))
        sdg = max(0, min(100, int(sensor_dgain)))
        sag = max(0, min(100, int(sensor_again)))

        def _sub_type(raw_val: int | None) -> int:
            if ae != 0:
                return 1
            return 0 if raw_val is None else (1 if int(raw_val) != 0 else 0)

        t_exp = _sub_type(exposure_time_type)
        t_isp = _sub_type(isp_dgain_type)
        t_sdg = _sub_type(sensor_dgain_type)
        t_sag = _sub_type(sensor_again_type)

        self.state["ae_auto"] = ae
        self.state["exposure_time_type"] = t_exp
        self.state["isp_dgain_type"] = t_isp
        self.state["sensor_dgain_type"] = t_sdg
        self.state["sensor_again_type"] = t_sag
        self.state["exposure_us"] = exp_u
        self.state["exp_info_min_us"] = min_u
        self.state["exp_info_max_us"] = max_u

        cur_min = int(self.state.get("min_exposure_us", 100))
        cur_max = int(self.state.get("max_exposure_us", 33000))
        new_min = min_u if min_u > 0 else cur_min
        new_max = max_u if max_u > 0 else cur_max
        if (min_u > 0 or max_u > 0) and new_max > 0 and new_max >= new_min:
            self.state["min_exposure_us"] = new_min
            self.state["max_exposure_us"] = new_max

        self.state["isp_dgain"] = isp_g
        self.state["sensor_dgain"] = sdg
        self.state["sensor_again"] = sag

        pushed = False
        if self.sim is not None and getattr(self.sim, "sock", True) is not None:
            res_u8 = int(self.result_code) & 0xFF
            self.send_response_struct(
                "MSG_4_REQ_RES_GET_CAMERA_EXPOSURE_INFO",
                "UiResponseGetCameraExposureInfo",
                {
                    "result": res_u8,
                    "exposureType": ae,
                    "exposureTimeType": t_exp,
                    "ispDigitalGainType": t_isp,
                    "sensorDigitalGainType": t_sdg,
                    "sensorAnalogGainType": t_sag,
                    "minExposureTimeUs": min_u,
                    "maxExposureTimeUs": max_u,
                    "exposureTimeUs": exp_u,
                    "ispDigitalGain": isp_g,
                    "sensorDigitalGain": sdg,
                    "sensorAnalogGain": sag,
                },
            )
            pushed = True
        else:
            self._emit(
                "INFO",
                "已更新孪生体曝光参数 type=%d sub=(%d,%d,%d,%d) exp=%dus 7.2.10=[%d..%d] gain=%d/%d/%d（未连接，进页自动应答时生效）"
                % (ae, t_exp, t_isp, t_sdg, t_sag, exp_u, min_u, max_u, isp_g, sdg, sag),
            )
        return {
            "pushed": pushed,
            "ae_auto": ae,
            "exposure_time_type": t_exp,
            "isp_dgain_type": t_isp,
            "sensor_dgain_type": t_sdg,
            "sensor_again_type": t_sag,
            "exposure_us": exp_u,
            "min_exposure_us": min_u,
            "max_exposure_us": max_u,
            "isp_dgain": isp_g,
            "sensor_dgain": sdg,
            "sensor_again": sag,
        }

    def _start_capture_sim(self):
        p = self.plugins.get("playback")
        if p:
            p.start_capture_sim()

    def _start_record_sim(self):
        p = self.plugins.get("playback")
        if p:
            p.start_record_sim()

    def _stop_record_sim(self):
        p = self.plugins.get("playback")
        if p:
            p.stop_record_sim()

    def _cur_weapon(self, w_idx1=None):
        p = self.plugins.get("reticle")
        if p:
            return p.cur_weapon(w_idx1)
        return 1, self.reticle["weapons"][0]

    def _filter_media(self, q):
        p = self.plugins.get("playback")
        return p.filter_media(q) if p else list(self.media_library)

    # ---------------- Snapshot & Tick ----------------
    def send_initial_mock_snapshot(
        self,
        album: str | None = None,
        thumb: str = "mock_thumbs",
        reticle: str = "reticle",
        translate: str | None = None,
        start_selftest: bool = False,
    ):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        album = album or ("ui/products/" + self.manifest_id)
        translate = translate or (album + "/lang")
        self.send_resource_paths(album=album, thumb=thumb, reticle=reticle, translate=translate)

        ab = dict((self.manifest.get("defaults") or {}).get("device_ability") or {})
        if ab:
            self.send_notify("UiNotificationDeviceAbility", ab)

        st = self.state
        self.send_notify("UiNotificationDeviceStatus", {
            "wifi": int(st.get("wifi_sw", 1)),
            "bluetooth": int(st.get("bt_sw", 1)),
            "sle": int(st.get("sle_sw", 0)),
        })
        self.send_notify("UiNotificationPeripheralRealTimeInfo", {
            "sdPercent": int(st.get("sd_percent", 62)),
            "externalPower": int(st.get("ext_power", 0)),
            "batteryPercent": int(st.get("battery_percent", 86)),
            "sdAvailableGB": float(st.get("sd_avail_gb", 30.1)),
        })
        self.send_notify("UiNotificationObserveMode", {
            "mainScreenMode": int(st.get("main_mode", 2)),
            "pipMode": int(st.get("pip_mode", 1)),
        })
        self.send_notify("UiNotificationInfraredPseudoColorMode", {
            "mode": int(st.get("pseudo_color", 0)),
        })
        self.send_notify("UiNotificationVideoZoomInfo", {
            "zoomValue": float(st.get("zoom_value", 1.0)),
            "precision": int(st.get("zoom_precision", 1)),
        })
        if "compass" in self.plugins:
            self.send_notify("UiNotificationCompassData", {
                "yaw": float(st.get("yaw", 358.0)),
                "pitch": float(st.get("pitch", 1.5)),
                "roll": float(st.get("roll", -2.0)),
            })
            self.send_notify("UiNotificationInitialMagneticDeclination", {
                "magneticDeclination": float(st.get("declination", 2.5)),
            })
        if "ir_badpixel" in self.plugins:
            self.send_notify("UiNotificationInfraredBadPixelThreshold", {
                "minValue": 0, "maxValue": 1000,
                "defaultValue": int(st.get("bad_pixel_thresh", 120)),
            })
            self.send_notify("UiNotificationInfraredBadPixelCount", {
                "badPixelCount": int(st.get("bad_pixel_count", 5)),
            })
            self.send_notify("UiNotificationInfraredHotPixelRepairCorrection", {
                "value": int(st.get("hot_pixel_val", 12)),
            })
        if "reticle" in self.plugins:
            self.send_reticle_overall()
        self.send_notify("UiNotificationOsdShowSwitch", {
            "all": 1,
            "datetime": int(st.get("show_datetime", 1)),
        })
        if start_selftest:
            self.start_selftest_sim()

    def tick_simulations(self, now_ts=None) -> bool:
        if self.sim is None or not self.closed_loop:
            return False
        now = time.monotonic() if now_ts is None else float(now_ts)
        changed = False
        for plugin in self.plugins.values():
            if plugin.tick(now):
                changed = True
        return changed

    # ---------------- Logging & Sending ----------------
    def _emit(self, direction: str, summary: str, detail=None, msg_name: str = ""):
        clean_detail = detail
        if isinstance(detail, dict):
            clean_detail = dict(detail)
            mname = str(msg_name or clean_detail.get("msg_name") or "")
            if mname in registry_data.SENSITIVE_FIELDS or "GET_WIFI_INFO" in summary:
                if "fields" in clean_detail:
                    clean_detail["fields"] = link.redact_fields(mname or "MSG_4_REQ_RES_GET_WIFI_INFO", clean_detail["fields"])
                if "hex" in clean_detail:
                    clean_detail["hex"] = "[HEX REDACTED · sensitive payload]"
                if "payload_hex" in clean_detail:
                    clean_detail["payload_hex"] = "[REDACTED]"
            if "password" in summary and "REDACTED" not in summary:
                summary = summary.replace(self.wifi_password, "[REDACTED]") if self.wifi_password else summary
        entry = {
            "time": datetime.datetime.now().strftime("%H:%M:%S.%f")[:-3],
            "direction": direction,
            "summary": summary,
            "detail": clean_detail,
        }
        self.records.append(entry)
        if len(self.records) > 2000:
            self.records = self.records[-1200:]
        if isinstance(clean_detail, dict) and clean_detail.get("msg_name"):
            self.trace_recorder.record(
                direction,
                str(clean_detail["msg_name"]),
                clean_detail.get("msg_type", ""),
                clean_detail.get("fields"),
                str(clean_detail.get("hex", "")),
            )
        if self.stdout_log:
            try:
                print("[%s] %-7s %s" % (entry["time"], direction, summary))
            except Exception:
                pass
        if self.log_cb:
            self.log_cb(entry)

    def send_notify(self, struct_name: str, values=None, msg_name: str | None = None, clamp_bounds: bool = False):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        msg_name = msg_name or NOTIFY_STRUCT_TO_MSG.get(struct_name)
        if not msg_name:
            raise KeyError("no msg mapping for notify %s" % struct_name)
        msg_id = link.find_msg(msg_name, exact=True)
        payload_vals = dict(values or {})
        if clamp_bounds:
            meta = link.registry_data.STRUCTS.get(struct_name, {})
            for fname, ctype, _cnt in meta.get("fields", []):
                if fname in payload_vals and ctype in link.PRIM_BOUNDS and isinstance(payload_vals[fname], int):
                    lo, hi = link.PRIM_BOUNDS[ctype]
                    payload_vals[fname] = max(lo, min(hi, payload_vals[fname]))
        body = link.pack_struct(struct_name, payload_vals, header=True, strict=True, clamp_bounds=clamp_bounds)
        if hasattr(self.sim, "push_struct"):
            accepted, detail = self.sim.push_struct(struct_name, payload_vals, msg_type=msg_id, strict=True)
        else:
            accepted, detail = self.sim.push_ipc(msg_id, body[link.IPC_HEADER_BYTES:])
        if accepted:
            self.covered_notify.add(msg_name)
        self._emit(
            "TX->UI" if accepted else "REJECT",
            "%s (0x%08x) ack=%s" % (msg_name, msg_id, "OK" if accepted else detail),
            {
                "msg_name": msg_name,
                "msg_type": "0x%08x" % msg_id,
                "struct": struct_name,
                "fields": payload_vals,
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.format_hex(link.ipc_frame(msg_id, body[link.IPC_HEADER_BYTES:])),
            },
            msg_name=msg_name,
        )
        return accepted, detail

    def send_resource_paths(self, album: str | None = None, thumb="mock_thumbs", reticle="reticle", translate=None):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        if not album:
            album = "ui/products/" + self.manifest_id
        translate = translate or (album + "/lang")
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
                "fields": {"album": album, "thumb": thumb, "reticle": reticle, "translate": translate},
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.format_hex(mtext),
            },
            msg_name=msg_name,
        )
        return accepted, detail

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
            msg_name=msg_name,
        )
        return accepted, detail

    def send_response_struct(self, msg_name: str, struct_name: str, values=None):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        msg_id = link.find_msg(msg_name, exact=True)
        payload_vals = dict(values or {})
        body = link.pack_struct(struct_name, payload_vals, header=True, strict=True)
        payload = body[link.IPC_HEADER_BYTES:]
        if hasattr(self.sim, "push_struct"):
            accepted, detail = self.sim.push_struct(struct_name, payload_vals, msg_type=msg_id, strict=True)
        else:
            accepted, detail = self.sim.push_ipc(msg_id, payload)
        if accepted:
            self.covered_responses.add(msg_name)
        self._emit(
            "TX->UI" if accepted else "REJECT",
            "RSP %s (0x%08x) ack=%s" % (msg_name, msg_id, "OK" if accepted else detail),
            {
                "msg_name": msg_name,
                "msg_type": "0x%08x" % msg_id,
                "struct": struct_name,
                "fields": link.redact_fields(msg_name, payload_vals),
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.safe_hex_for_log(msg_name, link.ipc_frame(msg_id, payload)),
            },
            msg_name=msg_name,
        )
        return accepted, detail

    def send_raw_response(self, msg_name: str, msg_id: int, mtext: bytes, decoded_summary=None):
        if self.sim is None:
            raise RuntimeError("simulator not connected")
        accepted, detail = self.sim.push_raw_frame(msg_id, mtext)
        if accepted:
            self.covered_responses.add(msg_name)
        clean_fields = link.redact_fields(msg_name, decoded_summary)
        self._emit(
            "TX->UI" if accepted else "REJECT",
            "RSP %s (0x%08x) ack=%s" % (msg_name, msg_id, "OK" if accepted else detail),
            {
                "msg_name": msg_name,
                "msg_type": "0x%08x" % msg_id,
                "fields": clean_fields,
                "accepted": accepted,
                "ack_detail": detail,
                "hex": link.safe_hex_for_log(msg_name, mtext),
            },
            msg_name=msg_name,
        )
        return accepted, detail

    def send_key(self, code: int, in_menu: int = 1, event: int = 1):
        return self.send_notify("UiNotificationKeyEventInfo", {
            "inMenu": int(bool(in_menu)), "keyCode": int(code), "keyEvent": int(event),
        })

    # ---------------- Receiving & Dispatch ----------------
    def poll_and_handle(self):
        if self.sim is None:
            return []
        handled = []
        for msg_type, mtext in self.sim.poll_tx_nonblocking():
            handled.append(self.handle_tx_frame(msg_type, mtext))
        return handled

    def drain_and_handle(self, settle: float = 0.4, timeout: float = 6.0):
        if self.sim is None:
            return []
        deadline = time.time() + timeout
        handled = []
        while True:
            left = max(0.05, deadline - time.time())
            items = self.sim.drain_tx(settle=settle, timeout=left)
            if not items:
                break
            for msg_type, mtext in items:
                handled.append(self.handle_tx_frame(msg_type, mtext))
            if time.time() >= deadline:
                break
        return handled

    def handle_tx_frame(self, msg_type: int, mtext: bytes):
        info = link.decode_tx_request(msg_type, mtext)
        msg_name = info["msg_name"]
        fields = info.get("fields", {})
        self.tx_history.append(info)
        self.covered_requests.add(msg_name)

        raw_payload = info.get("raw_payload") or b""
        log_detail = dict(info)
        log_detail["fields"] = link.redact_fields(msg_name, fields)
        log_detail["hex"] = link.safe_hex_for_log(msg_name, mtext)
        log_detail["payload_hex"] = link.safe_hex_for_log(msg_name, raw_payload)
        summary = "%s (0x%08x)" % (msg_name, msg_type)
        if log_detail["fields"]:
            summary += " fields=%s" % json.dumps(log_detail["fields"], ensure_ascii=False)
        self._emit("RX<-UI", summary, log_detail, msg_name=msg_name)

        note = self._apply_business_logic(msg_name, fields)
        if note:
            self._emit("HANDLE", "%s -> %s" % (msg_name, note), {"note": note, "fields": log_detail["fields"]})

        if self.auto_reply:
            delay_ms = self.fault_injector.get_delay_ms(msg_name)
            if delay_ms > 0:
                self.fault_injector.schedule_delayed(msg_name, delay_ms, self._send_auto_reply, msg_name, dict(fields))
            else:
                self._send_auto_reply(msg_name, fields)
        return info

    def _apply_business_logic(self, msg_name: str, fields: dict[str, Any]) -> str:
        if int(self.result_code) != 0 and msg_name != "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING":
            if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
                return "模拟失败(result=%d) 查询媒体列表" % int(self.result_code)
            if self.manifest_id != "rg26c":
                return "模拟失败(result=%d) 拒绝修改 %s" % (int(self.result_code), msg_name)

        handler = self._request_handlers.get(msg_name)
        if handler is not None:
            note = handler.handle_request(msg_name, fields)
            if note is not None:
                return note
        for plugin in self.plugins.values():
            note = plugin.handle_request(msg_name, fields)
            if note is not None:
                return note
        return "处理 %s" % msg_name

    def _send_auto_reply(self, msg_name: str, fields: dict[str, Any]):
        res = int(self.result_code)
        res_u8 = res & 0xFF

        handler = self._request_handlers.get(msg_name)
        handled = bool(handler and handler.build_reply(msg_name, fields, res, res_u8))
        if not handled:
            for plugin in self.plugins.values():
                if plugin is not handler and plugin.build_reply(msg_name, fields, res, res_u8):
                    handled = True
                    break

        if not handled:
            rsp_struct = REQ_TO_RESPONSE_STRUCT.get(msg_name)
            if rsp_struct:
                vals: dict[str, Any] = {"result": res_u8}
                self.send_response_struct(msg_name, rsp_struct, vals)

        if not self.closed_loop or res != 0:
            return
        if handler and hasattr(handler, "closed_loop_notify"):
            handler.closed_loop_notify(msg_name, fields)
        else:
            for plugin in self.plugins.values():
                if hasattr(plugin, "closed_loop_notify"):
                    plugin.closed_loop_notify(msg_name, fields)

    def coverage_summary(self) -> dict[str, Any]:
        return {
            "notify_done": len(self.covered_notify),
            "notify_total": len(self._cov_notify),
            "notify_missing": [n for n in self._cov_notify if n not in self.covered_notify],
            "req_done": len([r for r in self._cov_requests if r in self.covered_requests]) if self._cov_requests else len(self.covered_requests),
            "req_total": len(self._cov_requests),
            "req_missing": [n for n in self._cov_requests if n not in self.covered_requests],
            "rsp_done": len([r for r in self._cov_responses if r in self.covered_responses]) if self._cov_responses else len(self.covered_responses),
            "rsp_total": len(self._cov_responses),
            "rsp_missing": [n for n in self._cov_responses if n not in self.covered_responses],
        }

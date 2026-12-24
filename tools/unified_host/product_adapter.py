"""Product-agnostic adapter connecting the workbench/worker to DeviceTwin, Transports, and GeoEngine."""

from __future__ import annotations

import importlib
import json
import os
import sys
import threading
import time
from pathlib import Path
from typing import Any, Callable

from .core import sim_transport
from .core import wire_codec as link
from .core.geo_engine import GeoAuditor
from .core.transport import BoardAgentTransport, TraceReplaySession
from .core.twin import DeviceTwin
from .paths import app_root, ensure_data_root, source_root
from .products import get_product
from .schema import coerce_value, control_map, initial_values, load_schema, resolve

_ALLOWED_MODEL_METHODS = {
    "reset_media_library", "clear_media_library", "reset_reticle_profiles",
    "start_selftest_sim", "apply_camera_exposure", "send_initial_mock_snapshot", "tick_simulations",
    "send_reticle_overall", "send_reticle_update", "send_notify", "send_resource_paths",
    "send_response_struct", "send_raw_response", "send_key", "poll_and_handle",
    "drain_and_handle", "handle_tx_frame",
}


class LinkLostError(RuntimeError):
    """The simulator or remote board bridge is disconnected."""


def json_safe(value: Any) -> Any:
    try:
        return json.loads(json.dumps(value, ensure_ascii=False, default=str))
    except Exception:
        return str(value)


def serialize_audit(audit: dict[str, Any], geo_module) -> dict[str, Any]:
    result = {key: json_safe(value) for key, value in audit.items()
              if key not in ("nodes", "roots")}
    nodes = []
    for node in audit.get("nodes", []):
        x = int(getattr(node, "x", 0))
        y = int(getattr(node, "y", 0))
        w = int(getattr(node, "w", 0))
        h = int(getattr(node, "h", 0))
        try:
            visible_rect, clipped = geo_module.clipped_box(node)
        except Exception:
            visible_rect, clipped = (x, y, x + w, y + h), False
        parent = getattr(node, "parent", None)
        nodes.append({
            "path": str(getattr(node, "path", "")),
            "root": str(getattr(node, "root_name", "")),
            "cls": str(getattr(node, "cls", "")),
            "x": x, "y": y, "w": w, "h": h,
            "right": x + w, "bottom": y + h,
            "rx": int(getattr(node, "rx", 0)),
            "ry": int(getattr(node, "ry", 0)),
            "hidden": bool(getattr(node, "hidden", False)),
            "text": str(getattr(node, "text", "") or ""),
            "depth": int(getattr(node, "depth", 0)),
            "parent_path": str(getattr(parent, "path", "") or ""),
            "rect": list(visible_rect) if visible_rect is not None else None,
            "clipped": bool(clipped),
        })
    result["nodes"] = nodes
    return result


def run_generic_offline_selftest(product_key: str, emit: Callable[[str, dict], None] | None = None) -> dict[str, Any]:
    """Generic manifest-driven offline check that works for ANY 9341 product (including Product #4+)."""
    emit = emit or (lambda *_args, **_kwargs: None)
    product = get_product(product_key)
    twin = DeviceTwin(product, stdout_log=False)
    notif_msgs = list((product.manifest.get("coverage") or {}).get("notifications") or (
        "MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO",
        "MSG_4_NOTIFY_RESOURCE_PATH_INFO",
        "MSG_4_NOTIFY_KEY_EVENT_INFO",
        "MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO",
        "MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO",
    ))
    checks = []
    total = len(notif_msgs) + 4

    def check(name: str, ok: bool, detail: Any = ""):
        checks.append({"name": name, "ok": bool(ok), "detail": str(detail)})
        emit("check_finished", {"name": name, "ok": bool(ok), "detail": str(detail),
                                "index": len(checks), "total": total})

    for msg_name in notif_msgs:
        struct_name = link.registry_data.MSG_TO_NOTIFY_STRUCT.get(msg_name, "")
        try:
            msg_id = link.find_msg(msg_name, exact=True)
            if struct_name == "UiNotificationResourcePathInfo":
                mid, mtext = link.encode_notify_resource_paths("a", "b", "c", "d")
                ok = mid == msg_id and len(mtext) > 22
            elif struct_name == "UiNotificationReticleInfoUpdate":
                ok = msg_id > 0
            else:
                body = link.pack_struct(struct_name, {}, header=True, strict=True)
                ok = len(body) >= link.IPC_HEADER_BYTES
            check("pack " + msg_name, ok)
        except Exception as exc:
            check("pack " + msg_name, False, exc)

    check("media library has 28 entries", len(twin.media_library) == 28, len(twin.media_library))
    check("device twin plugins mounted", len(twin.plugins) >= 1, sorted(twin.plugins.keys()))

    # Verify WiFi password redaction works structurally
    twin._emit("RX<-UI", "MSG_4_REQ_RES_GET_WIFI_INFO", {
        "fields": {"ssid": twin.wifi_ssid, "password": twin.wifi_password},
    }, msg_name="MSG_4_REQ_RES_GET_WIFI_INFO")
    last_fields = ((twin.records[-1].get("detail") or {}).get("fields") or {}) if twin.records else {}
    pw_val = str(last_fields.get("password", ""))
    check("wifi password redacted in log", "REDACTED" in pw_val and twin.wifi_password not in pw_val, pw_val)

    geo_profile = str((product.manifest.get("geo") or {}).get("profile") or "generic")
    auditor = GeoAuditor(geo_profile)
    synthetic = {
        "roots": [
            {"name": "screen", "x": 0, "y": 0, "w": product.canvas_width, "h": product.canvas_height,
             "nodes": [{"p": "screen", "cls": "label", "x": 10, "y": 10, "w": 200, "h": 40,
                        "rx": 10, "ry": 10, "hidden": False, "text": product.title, "kids": []}]},
            {"name": "sys", "x": 0, "y": 0, "w": product.canvas_width, "h": product.canvas_height, "nodes": []},
            {"name": "top", "x": 0, "y": 0, "w": product.canvas_width, "h": product.canvas_height, "nodes": []},
        ],
        "nodes_used": 1,
    }
    try:
        audit = auditor.audit_geometry(synthetic, canvas_w=product.canvas_width, canvas_h=product.canvas_height,
                                       fb_w=product.canvas_width, fb_h=product.canvas_height)
        check("synthetic geometry audit", audit["ok"], audit["errors"][:3])
    except Exception as exc:
        check("synthetic geometry audit", False, exc)

    failures = [item for item in checks if not item["ok"]]
    return {"status": "PASS" if not failures else "FAIL", "checks": checks, "failures": failures}


class ProductAdapter:
    """Product-agnostic host adapter using DeviceTwin, Transports, GeoAuditor, and FaultInjector."""

    def __init__(self, product: str, emit: Callable[[str, dict[str, Any]], None]):
        self.key = product.lower()
        self.product = get_product(self.key)
        self.schema = load_schema(self.key)
        self.controls = control_map(self.schema)
        self.values = initial_values(self.schema)
        self.emit = emit
        self.sim = None
        self.transport_mode = "sim"  # sim | board | replay
        self.replay_session: TraceReplaySession | None = None
        self.link = link
        self.simproc = sim_transport
        self.model = DeviceTwin(self.product, sim=None, log_cb=self._on_model_log, stdout_log=False)
        geo_profile = str((self.product.manifest.get("geo") or {}).get("profile") or self.key)
        self.geo = GeoAuditor(geo_profile)
        self.workflows = None
        self.run = None
        self.canvas = [self.product.canvas_width, self.product.canvas_height,
                       self.product.canvas_width, self.product.canvas_height]
        self.auto_running = False
        self.selftest_running = False
        self.suite_running = False
        self.fault_running = False
        self._frame_seq = 0
        self._record_timer_sec = 0
        self._stop_event = threading.Event()
        self._lock = threading.RLock()
        # Lock order ALWAYS: `_io_lock` before `_lock`.
        self._io_lock = threading.RLock()
        self._load_optional_legacy_suites()
        self._sync_policies()
        self._record_thread = threading.Thread(target=self._record_loop, name="product-record-timer", daemon=True)
        self._record_thread.start()
        self._simulation_thread = threading.Thread(target=self._simulation_loop, name="product-simulation-timer", daemon=True)
        self._simulation_thread.start()

    def _load_optional_legacy_suites(self):
        """Load product_hosts/<key>_host/{run,workflows} when present (for full E2E suites)."""
        if not self.product.host_dir.is_dir():
            return
        for name in list(sys.modules):
            if name in {"_kit", "host_model", "geo", "simproc", "link", "wire_tables", "run", "workflows"}:
                del sys.modules[name]
            elif name.startswith(("bs_case_", "case_", "zk_case_", "bs_gui_case_")):
                del sys.modules[name]
        paths = [str(self.product.host_dir), str(self.product.shared_host_dir), str(app_root())]
        for path in reversed(paths):
            while path in sys.path:
                sys.path.remove(path)
            sys.path.insert(0, path)
        try:
            self.run = importlib.import_module("run")
            self.workflows = importlib.import_module("workflows")
        except Exception:
            self.run = None
            self.workflows = None

    def _on_model_log(self, entry, summary=None, detail=None):
        if isinstance(entry, dict):
            record = dict(entry)
            record.setdefault("time", time.time())
        else:
            record = {"direction": str(entry), "summary": str(summary or ""),
                      "detail": json_safe(detail), "time": time.time()}
        self.emit("log", record)

    def _record_loop(self):
        while not self._stop_event.wait(1.0):
            if (self.values.get("record_auto", False) and self.sim is not None
                    and self.sim.sock is not None and not self._automation_active()):
                if not self._io_lock.acquire(timeout=0.1):
                    continue
                try:
                    with self._lock:
                        if (self._stop_event.is_set() or self._automation_active()
                                or not self.values.get("record_auto", False)
                                or self.sim is None or self.sim.sock is None):
                            continue
                        self._record_timer_sec += 1
                        self.model.send_notify("UiNotificationRecordStatus",
                                               {"countUpTime": self._record_timer_sec})
                except Exception as exc:
                    if not self._note_link_failure(exc):
                        self.emit("log", {"direction": "ERROR", "summary": "record timer failed",
                                          "detail": str(exc), "time": time.time()})
                finally:
                    self._io_lock.release()

    def _simulation_loop(self):
        while not self._stop_event.wait(0.3):
            self._tick_simulations_once()

    def _tick_simulations_once(self):
        if self._automation_active() or self.sim is None or self.sim.sock is None:
            return
        if not self._io_lock.acquire(timeout=0.1):
            return
        try:
            with self._lock:
                if self._stop_event.is_set() or self._automation_active():
                    return
                if self.sim is None or self.sim.sock is None:
                    return
                polled = self.model.poll_and_handle() or []
                selftest = getattr(self.model, "selftest_sim", {})
                was_selftest = bool(selftest.get("active"))
                changed = False
                if self.key == "bs7535" or self.model.live_sensor_sim or was_selftest or self.model.record_sim.get("active") or self.model.calib_sim.get("active") or self.model.lrf_sim.get("active"):
                    changed = bool(self.model.tick_simulations())
                if self.key == "bs7535" and (was_selftest or selftest.get("active")):
                    self._sync_selftest_controls()
                if (changed or polled) and self.values.get("auto_refresh", True) and getattr(self.sim, "supports_geo", True):
                    self.inspect()
        except Exception as exc:
            if not self._note_link_failure(exc):
                self.emit("log", {"direction": "ERROR", "summary": "simulation tick failed",
                                  "detail": str(exc), "time": time.time()})
        finally:
            self._io_lock.release()

    def _sync_selftest_controls(self):
        selftest = getattr(self.model, "selftest_sim", {})
        items = list(selftest.get("items") or [0] * 7)
        values = {"selftest_state": 0 if selftest.get("active") else 1}
        count = min(7, int((self.product.manifest.get("defaults") or {}).get("selftest_count", 6)))
        for index in range(count):
            cid = "selftest_item_%d" % (index + 1)
            if cid in self.controls:
                values[cid] = items[index]
        self.values.update(values)
        self.emit("controls", {"values": json_safe(values)})

    def _sync_camera_exposure_controls(self):
        st = self.model.state
        mapping = (
            ("cam_ae_auto", "ae_auto"),
            ("cam_exp_time_auto", "exposure_time_type"),
            ("cam_isp_dgain_auto", "isp_dgain_type"),
            ("cam_sensor_dgain_auto", "sensor_dgain_type"),
            ("cam_sensor_again_auto", "sensor_again_type"),
            ("cam_exposure_us", "exposure_us"),
            ("cam_min_exposure_us", "exp_info_min_us" if st.get("exp_info_min_us") is not None else "min_exposure_us"),
            ("cam_max_exposure_us", "exp_info_max_us" if st.get("exp_info_max_us") is not None else "max_exposure_us"),
            ("cam_isp_dgain", "isp_dgain"),
            ("cam_sensor_dgain", "sensor_dgain"),
            ("cam_sensor_again", "sensor_again"),
        )
        values = {cid: int(st[key]) for cid, key in mapping if cid in self.controls and key in st and st[key] is not None}
        if values:
            self.values.update(values)
            self.emit("controls", {"values": json_safe(values)})

    def _sync_policies(self):
        if self.model is None:
            return
        for name in ("auto_reply", "closed_loop", "result_code"):
            if name in self.values:
                setattr(self.model, name, self.values[name])
        if hasattr(self.model, "live_sensor_sim"):
            self.model.live_sensor_sim = bool(self.values.get("dynamic_attitude", False))

    def set_control(self, control_id: str, value: Any):
        send_compass = False
        with self._lock:
            if control_id not in self.controls:
                raise KeyError("unknown control %r" % control_id)
            control = self.controls[control_id]
            value = coerce_value(control, value)
            self.values[control_id] = value
            policy = control.get("policy")
            if policy and self.model is not None:
                setattr(self.model, policy, value)
            if control_id == "dynamic_attitude":
                self.model.live_sensor_sim = bool(value)
            if control_id == "wifi_ssid":
                self.model.wifi_ssid = str(value)
            elif control_id == "wifi_password":
                self.model.wifi_password = str(value)
            self.emit("controls", {"values": json_safe(self.values)})
            send_compass = (
                control_id in ("compass_yaw", "compass_pitch", "compass_roll")
                and bool(self.values.get("compass_live_send", False))
                and self.sim is not None and self.sim.sock is not None
                and not self._automation_active()
            )
        if send_compass:
            self._send_compass_if_live(control_id)
        return value

    def _send_compass_if_live(self, changed_control: str):
        if changed_control not in ("compass_yaw", "compass_pitch", "compass_roll"):
            return
        with self._io_lock:
            with self._lock:
                if not self.values.get("compass_live_send", False) or self._automation_active():
                    return
                if self.sim is None or self.sim.sock is None:
                    return
                values = {axis: self.values.get("compass_" + axis, 0.0) for axis in ("yaw", "pitch", "roll")}
                self.model.send_notify("UiNotificationCompassData", values, msg_name="MSG_4_NOTIFY_COMPASS_DATA")

    # ---------------- Process & Transport Connection ----------------
    def _sim_cwd(self) -> str:
        if getattr(sys, "frozen", False):
            return str(app_root() / "assets")
        return str(source_root())

    def _relative_resource(self, path: Path) -> str:
        return os.path.relpath(str(path), self._sim_cwd()).replace("\\", "/")

    def _resource_paths(self):
        if getattr(sys, "frozen", False):
            return (self._relative_resource(self.product.asset_dir), "mock_thumbs", "reticle",
                    self._relative_resource(self.product.lang_dir))
        rel = self.product.asset_relpath
        return rel, "mock_thumbs", "reticle", rel + "/lang"

    def _launch_geometry(self, params):
        option = None
        choice = params.get("canvas", self.values.get("canvas"))
        control = self.controls.get("canvas")
        if control and control.get("type") == "select":
            option = next((item for item in control.get("options", []) if item.get("value") == choice), None)
        canvas = (option or {}).get("canvas") or []
        framebuffer = (option or {}).get("framebuffer") or canvas
        width = int(params.get("width", canvas[0] if canvas else self.product.canvas_width))
        height = int(params.get("height", canvas[1] if canvas else self.product.canvas_height))
        fb_width = int(params.get("fb_width", framebuffer[0] if framebuffer else width))
        fb_height = int(params.get("fb_height", framebuffer[1] if framebuffer else height))
        self.canvas = [width, height, fb_width, fb_height]
        return width, height, fb_width, fb_height

    def _resource_args(self):
        return ["-f", self._relative_resource(self.product.fonts_dir),
                "-i", self._relative_resource(self.product.images_dir)]

    def _launch_args(self, params):
        width, height, fb_width, fb_height = self._launch_geometry(params)
        launch_cfg = self.product.manifest.get("launch") or {}
        port = int(params.get("port", self.values.get("port", self.product.default_port)))
        language = int(params.get("language", self.values.get("language", launch_cfg.get("default_language", 0))))
        first_screen = int(params.get("first_screen", self.values.get("first_screen", launch_cfg.get("default_first_screen", 0))))
        args = ["-W", str(width), "-H", str(height)]
        if (fb_width, fb_height) != (width, height):
            args += ["-fb", "%dx%d" % (fb_width, fb_height)]
        args += ["-l", str(language)]
        if launch_cfg.get("supports_playback_view", True) and self.key != "bs7535":
            args += ["-v", str(int(params.get("playback_view", self.values.get("playback_view", 1))))]
        args += ["-p", str(first_screen)]
        args += self._resource_args()
        args += ["--host-port", str(port)]
        return args, port

    def _attach_startup(self, started: bool, first_screen: int):
        launch_cfg = self.product.manifest.get("launch") or {}
        self.model.attach(self.sim)
        self._sync_policies()
        album, thumb, reticle, translate = self._resource_paths()
        if launch_cfg.get("startup_snapshot", self.key == "bs7535"):
            self.model.send_initial_mock_snapshot(
                album=album, thumb=thumb, reticle=reticle, translate=translate,
                start_selftest=(first_screen == 1),
            )
        else:
            self.model.send_resource_paths(album=album, thumb=thumb, reticle=reticle, translate=translate)
            if launch_cfg.get("startup_reticle_overall", False):
                self.model.send_reticle_overall()
        self.model.drain_and_handle(settle=0.2, timeout=2.5)

    def start(self, params):
        with self._io_lock:
            with self._lock:
                self.stop()
                self.transport_mode = "sim"
                exe = str(Path(params.get("exe", self.product.simulator_exe)).resolve())
                if not os.path.isfile(exe):
                    raise FileNotFoundError("simulator executable not found: %s" % exe)
                args, port = self._launch_args(params)
                headless = bool(params.get("headless", False))
                config = sim_transport.SimConfig(
                    dll_dirs=(str(Path(exe).parent),), verify_hello=True,
                    allow_stage_retry=False, create_no_window=True,
                )
                self.sim = sim_transport.SimProc(exe, args, cwd=self._sim_cwd(),
                                                 headless=headless, config=config)
                self.sim.start_and_connect()
                first_screen = int(params.get("first_screen", self.values.get("first_screen", 0)))
                self._attach_startup(True, first_screen)
                result = self.inspect()
                result.update({"connected": True, "port": self.sim.port, "requested_port": port, "transport": "sim"})
                self.emit("status", {"connected": True, "port": self.sim.port, "transport": "sim"})
                return result

    def connect_existing(self, params):
        with self._io_lock:
            with self._lock:
                self.stop()
                self.transport_mode = "sim"
                port = int(params.get("port", self.values.get("port", self.product.default_port)))
                host = str(params.get("host", "127.0.0.1"))
                self.sim = sim_transport.SimProc.connect_existing(port, host=host)
                self._attach_startup(False, 0)
                result = self.inspect()
                result.update({"connected": True, "port": port, "transport": "sim"})
                self.emit("status", {"connected": True, "port": port, "transport": "sim"})
                return result

    def connect_board(self, params):
        with self._io_lock:
            with self._lock:
                self.stop()
                self.transport_mode = "board"
                host = str(params.get("host", "192.168.1.10")).strip()
                port = int(params.get("port", 29390))
                agent = BoardAgentTransport(host, port)
                agent.connect_and_hello()
                self.sim = agent
                self.model.attach(agent)
                self._sync_policies()
                self.emit("status", {"connected": True, "port": port, "host": host, "transport": "board"})
                self.model._emit("INFO", "已连接 Linux 实机 board_agent %s:%d" % (host, port), agent.hello_info)
                return {"connected": True, "host": host, "port": port, "transport": "board", "hello": agent.hello_info}

    def stop(self):
        with self._io_lock:
            with self._lock:
                if self.sim is not None:
                    try:
                        self.sim.stop(graceful=True)
                    except Exception as exc:
                        self.emit("log", {"direction": "ERROR", "summary": "transport stop failed",
                                          "detail": str(exc), "time": time.time()})
                self.sim = None
                if self.model is not None:
                    self.model.attach(None)
                self.emit("status", {"connected": False, "port": None, "transport": self.transport_mode})
                return {"connected": False}

    # ---------------- Inspection ----------------
    def _require_connected(self):
        if self.sim is None or self.sim.sock is None:
            raise LinkLostError("simulator is not connected")

    def _automation_active(self):
        return self.auto_running or self.selftest_running or self.suite_running or self.fault_running

    def _require_io_idle(self):
        if self._automation_active():
            raise RuntimeError("automation is running")

    def _is_link_failure(self, exc):
        if isinstance(exc, (ConnectionError, sim_transport.SimDied)):
            return True
        return isinstance(exc, OSError) and getattr(exc, "winerror", None) in (10053, 10054, 10058)

    def _note_link_failure(self, exc) -> bool:
        if not self._is_link_failure(exc):
            return False
        sim = self.sim
        if sim is None:
            return False
        with self._lock:
            if self.sim is not sim:
                return False
            self.sim = None
            if self.model is not None:
                self.model.attach(None)
        self.emit("status", {"connected": False, "port": None, "transport": self.transport_mode})
        self.emit("log", {"direction": "ERROR", "summary": "simulator connection lost",
                          "detail": str(exc), "time": time.time()})
        try:
            sim.kill()
        except Exception:
            pass
        return True

    def inspect(self):
        self._require_io_idle()
        try:
            with self._io_lock:
                self._require_io_idle()
                with self._lock:
                    self._require_connected()
                    try:
                        self.model.poll_and_handle()
                    except Exception:
                        pass
                    dump = self.sim.geo()
                    state = self.sim.state()
                    cw, ch, fb_w, fb_h = self.canvas
                    audit = self.geo.audit_geometry(dump, canvas_w=cw, canvas_h=ch, fb_w=fb_w, fb_h=fb_h)
                    result = {"geo": json_safe(dump), "state": json_safe(state),
                              "audit": serialize_audit(audit, self.geo),
                              "coverage": json_safe(self.model.coverage_summary()),
                              "canvas": list(self.canvas), "connected": True,
                              "port": self.sim.port, "transport": self.transport_mode}
                    self.emit("inspection", result)
                    return result
        except Exception as exc:
            if self._note_link_failure(exc):
                raise LinkLostError("simulator connection lost") from exc
            raise

    def fetch_frame(self, params):
        self._require_io_idle()
        try:
            with self._io_lock:
                self._require_io_idle()
                with self._lock:
                    self._require_connected()
                    if not getattr(self.sim, "supports_video", True):
                        return {"sequence": self._frame_seq, "skipped": True, "reason": "board_mode"}
                    width = int(params.get("width", 0))
                    height = int(params.get("height", 0))
                    if width <= 0 or height <= 0:
                        fb_w, fb_h = self.canvas[2], self.canvas[3]
                        scale = min(1.0, 960.0 / max(1, fb_w), 768.0 / max(1, fb_h),
                                    (3_000_000.0 / max(1, fb_w * fb_h * 3)) ** 0.5)
                        width = max(64, int(fb_w * scale))
                        height = max(64, int(fb_h * scale))
                    ppm = self.sim.frame(width, height, timeout=float(params.get("timeout", 3.0)))
                    if not ppm.startswith(b"P6\n"):
                        raise RuntimeError("simulator returned a non-PPM frame")
                    self._frame_seq += 1
                    self.emit("frame", {"sequence": self._frame_seq, "width": width, "height": height, "ppm": ppm})
                    return {"sequence": self._frame_seq, "width": width, "height": height}
        except Exception as exc:
            if self._note_link_failure(exc):
                raise LinkLostError("simulator connection lost") from exc
            raise

    def state(self):
        with self._lock:
            return {
                "connected": self.sim is not None and self.sim.sock is not None,
                "port": self.sim.port if self.sim is not None else None,
                "transport": self.transport_mode,
                "supports_geo": getattr(self.sim, "supports_geo", True) if self.sim is not None else True,
                "supports_video": getattr(self.sim, "supports_video", True) if self.sim is not None else True,
                "values": json_safe(self.values),
                "model_state": json_safe(getattr(self.model, "state", {})),
                "reticle": json_safe(getattr(self.model, "reticle", {})),
                "coverage": json_safe(self.model.coverage_summary()),
                "records": json_safe(list(getattr(self.model, "records", []))[-250:]),
                "delay_rules": json_safe(self.model.fault_injector.delay_rules),
                "trace_recording": self.model.trace_recorder.enabled,
                "auto_running": self.auto_running,
                "selftest_running": self.selftest_running,
                "suite_running": self.suite_running,
                "canvas": list(self.canvas),
            }

    # ---------------- Actions & Fault Injection ----------------
    def _bad_frame(self, kind):
        self._require_connected()
        return self.model.fault_injector.send_bad_frame(kind)

    def _custom(self, name, params):
        if name in ("start_and_connect", "rg26c_start_and_connect"):
            return self.start(params)
        if name in ("run_auto_walkthrough", "rg26c_auto_walkthrough"):
            self._start_auto()
            return {"started": True}
        if name == "connect_existing":
            return self.connect_existing(params)
        if name == "stop_simulator":
            return self.stop()
        if name == "refresh_inspection":
            return self.inspect()
        if name == "run_offline_selftest":
            self._start_selftest()
            return {"started": True}
        if name == "fetch_frame":
            return self.fetch_frame(params)
        if name == "clear_logs":
            self.model.records.clear()
            self.emit("log_cleared", {})
            return {"ok": True}
        if name == "export_report":
            return self._export_report(params)
        if name == "bs7535_full_hud":
            return self._bs7535_full_hud()
        if name == "rg26c_unlock_all":
            self._require_connected()
            ab = dict((self.product.manifest.get("defaults") or {}).get("device_ability") or {})
            self.model.send_notify("UiNotificationDeviceAbility", ab)
            self.model.send_notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
            self.model.send_notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
            return {"ok": True}
        if name == "zk1756_full_status":
            self._require_connected()
            self.model.send_notify("UiNotificationPeripheralRealTimeInfo", {"sdPercent": 62, "sdAvailableGB": 32.5, "batteryPercent": 88, "externalPower": 0})
            self.model.send_notify("UiNotificationVideoZoomInfo", {"zoomValue": 4.5, "precision": 1})
            self.model.send_notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1})
            return {"ok": True}
        if name == "zk1756_attitude_range":
            self._require_connected()
            self.model.send_notify("UiNotificationCompassData", {"yaw": 45.0, "pitch": 3.5, "roll": -6.2})
            self.model.send_notify("UiNotificationRangeFinderStatus", {"state": 1})
            self.model.send_notify("UiNotificationRangeData", {"targetCount": 1, "hasLocation": 0, "firstDistance": 256.4})
            return {"ok": True}
        raise KeyError("unsupported custom action %r" % name)

    def _export_report(self, params):
        directory = ensure_data_root() / "reports"
        directory.mkdir(parents=True, exist_ok=True)
        stamp = time.strftime("%Y%m%d-%H%M%S")
        path = Path(params.get("path") or (directory / ("%s-host-%s.md" % (self.key, stamp))))
        path.parent.mkdir(parents=True, exist_ok=True)
        coverage = self.model.coverage_summary()
        lines = ["# %s 主机测试报告" % self.product.title, "",
                 "导出时间：%s" % time.strftime("%Y-%m-%d %H:%M:%S"), "",
                 "## 协议覆盖", "", "```json", json.dumps(coverage, ensure_ascii=False, indent=2),
                 "```", "", "## 最近日志", ""]
        for record in list(getattr(self.model, "records", []))[-200:]:
            lines.append("- `%s` %s" % (record.get("time", ""), record.get("summary", "")))
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")
        self.model._emit("INFO", "已导出测试报告 -> %s" % path)
        return {"ok": True, "path": str(path)}

    def _bs7535_full_hud(self):
        self._require_connected()
        payloads = [
            ("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0}),
            ("UiNotificationRangeFinderStatus", {"state": 1}),
            ("UiNotificationRangeData", {"targetCount": 2, "firstDistance": 1000.0, "lastDistance": 1240.0}),
            ("UiNotificationRangeCountdown", {"countDown": 58}),
            ("UiNotificationCompassData", {"yaw": 358.0, "pitch": 0.0, "roll": 0.0}),
            ("UiNotificationRecordStatus", {"countUpTime": 83}),
            ("UiNotificationCaptureStatus", {"action": 1}),
            ("UiNotificationPeripheralRealTimeInfo", {"sdPercent": 62, "sdAvailableGB": 30.1,
                                                      "batteryPercent": 86, "externalPower": 0}),
            ("UiNotificationDeviceStatus", {"wifi": 1, "bluetooth": 1, "sle": 0}),
            ("UiNotificationVideoZoomInfo", {"zoomValue": 4.0, "precision": 1}),
            ("UiNotificationInfraredPseudoColorMode", {"mode": 0}),
            ("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1}),
        ]
        for struct_name, values in payloads:
            self.model.send_notify(struct_name, values)
        return {"ok": True, "notifications": len(payloads)}

    def _send_response(self, step):
        msg_name = step["msg"]
        values = dict(step.get("values") or {})
        result = int(values.pop("result", self.model.result_code)) & 0xFF
        raw = step.get("raw")

        if raw == "version":
            version = str(values.pop("version", "")).strip()
            if values:
                raise ValueError("unknown version response field(s): %s" % sorted(values))
            self.model.version_str = version
            msg_id, mtext = self.link.encode_rsp_version(result, version)
            return self.model.send_raw_response(msg_name, msg_id, mtext, {"result": result, "version": version})

        if raw == "wifi":
            ssid = str(values.pop("ssid", "")).strip()
            password = str(values.pop("password", "")).strip()
            url = str(values.pop("url", self.model.wifi_url))
            if values:
                raise ValueError("unknown wifi response field(s): %s" % sorted(values))
            self.model.wifi_ssid = ssid
            self.model.wifi_password = password
            self.model.wifi_url = url
            msg_id, mtext = self.link.encode_rsp_wifi(result, ssid, password, url)
            return self.model.send_raw_response(msg_name, msg_id, mtext, {
                "result": result, "ssid": ssid, "password": password, "url": url,
            })

        if raw:
            raise ValueError("unsupported raw response encoder %r" % raw)
        values["result"] = result
        return self.model.send_response_struct(msg_name, step["struct"], values)

    def _execute_steps(self, steps):
        results = []
        for raw_step in steps:
            step = resolve(raw_step, self.values)
            op = step["op"]
            if op == "notify":
                result = self.model.send_notify(step["struct"], step.get("values", {}), msg_name=step.get("msg"))
                results.append({"op": op, "result": json_safe(result)})
            elif op == "key":
                result = self.model.send_key(int(step["code"]), int(step.get("in_menu", 1)), int(step.get("event", 1)))
                results.append({"op": op, "result": json_safe(result)})
            elif op == "menu":
                result = self.model.send_notify("UiNotificationMainMenuOperate",
                                                {"action": int(step["action"]), "option": int(step["option"])})
                results.append({"op": op, "result": json_safe(result)})
            elif op == "delay":
                time.sleep(max(0.0, min(5.0, float(step.get("seconds", 0)))))
            elif op == "model":
                method = step["method"]
                if method not in _ALLOWED_MODEL_METHODS:
                    raise ValueError("model method is not allowed: %s" % method)
                result = getattr(self.model, method)(*step.get("args", []), **step.get("kwargs", {}))
                if method == "start_selftest_sim":
                    self._sync_selftest_controls()
                elif method == "apply_camera_exposure":
                    self._sync_camera_exposure_controls()
                results.append({"op": op, "result": json_safe(result)})
            elif op == "resource_paths":
                path_params = {key: value for key, value in step.items() if key != "op"}
                result = self.model.send_resource_paths(**path_params)
                results.append({"op": op, "result": json_safe(result)})
            elif op == "response":
                result = self._send_response(step)
                results.append({"op": op, "result": json_safe(result)})
            elif op == "reticle_overall":
                result = self.model.send_reticle_overall(**step.get("values", {}))
                results.append({"op": op, "result": json_safe(result)})
            elif op == "reticle_update":
                result = self.model.send_reticle_update(entries=step.get("entries", []))
                results.append({"op": op, "result": json_safe(result)})
            elif op == "bad_frame":
                results.append({"op": op, "result": self._bad_frame(step["kind"])})
            elif op == "fault_scenario":
                results.append({"op": op, "result": self.model.fault_injector.run_scenario(step["scenario"])})
            elif op == "custom":
                results.append({"op": op, "result": json_safe(self._custom(step["name"], step))})
            else:
                raise ValueError("unsupported action op %r" % op)
        return results

    def execute_action(self, control_id: str, params=None):
        self._require_io_idle()
        with self._io_lock:
            with self._lock:
                self._require_io_idle()
                if control_id not in self.controls:
                    raise KeyError("unknown control %r" % control_id)
                control = self.controls[control_id]
                if control["type"] != "button":
                    raise ValueError("control %r is not a button" % control_id)
                results = self._execute_steps(control["action"])
                if (not self._automation_active()
                        and self.values.get("auto_refresh", True)
                        and self.sim is not None and self.sim.sock is not None
                        and getattr(self.sim, "supports_geo", True)):
                    try:
                        self.inspect()
                    except Exception as exc:
                        self.emit("log", {"direction": "ERROR", "summary": "auto refresh failed",
                                          "detail": str(exc), "time": time.time()})
                return {"ok": True, "results": json_safe(results)}

    # ---------------- New v2 Commands (Packet Crafter / Faults / Trace) ----------------
    def send_raw_packet(self, params: dict[str, Any]) -> dict[str, Any]:
        with self._io_lock:
            with self._lock:
                self._require_connected()
                kind = str(params.get("kind") or "notify")
                msg_name = str(params.get("msg_name") or "")
                struct_name = str(params.get("struct_name") or "")
                fields = dict(params.get("fields") or {})
                allow_oob = bool(params.get("allow_oob", True))
                if kind == "notify":
                    acc, det = self.model.send_notify(struct_name, fields, msg_name=msg_name,
                                                      clamp_bounds=(not allow_oob))
                else:
                    acc, det = self.model.send_response_struct(msg_name, struct_name, fields)
                return {"ok": acc, "accepted": acc, "detail": det}

    def set_delay_rule(self, params: dict[str, Any]) -> dict[str, Any]:
        msg_name = str(params.get("msg_name") or "")
        delay_ms = int(params.get("delay_ms", 0))
        rules = self.model.fault_injector.set_delay_rule(msg_name, delay_ms)
        return {"ok": True, "delay_rules": rules}

    def run_fault_scenario(self, params: dict[str, Any]) -> dict[str, Any]:
        with self._io_lock:
            with self._lock:
                return self.model.fault_injector.run_scenario(str(params.get("scenario") or ""))

    def toggle_trace_record(self, params: dict[str, Any]) -> dict[str, Any]:
        enabled = bool(params.get("enabled", False))
        if enabled:
            path = params.get("path") or str(ensure_data_root() / "traces" / ("%s-%s.jsonl" % (self.key, time.strftime("%Y%m%d-%H%M%S"))))
            saved = self.model.trace_recorder.start(path)
            return {"enabled": True, "path": str(saved)}
        saved = self.model.trace_recorder.stop()
        return {"enabled": False, "path": str(saved) if saved else ""}

    def load_trace(self, params: dict[str, Any]) -> dict[str, Any]:
        path = Path(str(params.get("path") or ""))
        self.replay_session = TraceReplaySession(path)
        self.transport_mode = "replay"
        self.model._emit("INFO", "加载 Trace %s (%d 帧)" % (path.name, self.replay_session.total), {"path": str(path)})
        return {"ok": True, "total": self.replay_session.total, "path": str(path)}

    def step_trace(self, params: dict[str, Any]) -> dict[str, Any]:
        if self.replay_session is None:
            raise RuntimeError("no trace loaded")
        with self._io_lock:
            with self._lock:
                if bool(params.get("all", False)):
                    res = self.replay_session.replay_all(twin=self.model)
                    return {"ok": True, "replayed": len(res), "remaining": self.replay_session.remaining}
                res = self.replay_session.step(twin=self.model)
                if res is None:
                    return {"ok": True, "done": True, "remaining": 0}
                self.model._emit("TX->UI" if res["replayed_to_sim"] else "INFO",
                                 "回放 [%d/%d] %s" % (res["index"], res["total"], res["event"].get("msg_name")),
                                 res["event"])
                return {"ok": True, "done": False, "remaining": self.replay_session.remaining, **res}

    # ---------------- Workflows & Automation ----------------
    def _start_auto(self):
        with self._lock:
            if self._automation_active():
                raise RuntimeError("automation is already running")
            if self.workflows is None:
                return self._start_fault_matrix()
            self._require_connected()
            self.auto_running = True
            was_headless = getattr(self.sim, "headless", False)
            if hasattr(self.sim, "headless"):
                self.sim.headless = False
        saved = {name: getattr(self.model, name) for name in ("auto_reply", "closed_loop", "result_code")}
        emit = lambda event_type, payload: self._workflow_emit(event_type, payload, "auto")

        def worker():
            try:
                with self._io_lock:
                    if self.key != "bs7535" and was_headless and hasattr(self.sim, "start_and_connect"):
                        self.sim.stop(graceful=True)
                        self.sim.start_and_connect()
                        self.model.attach(self.sim)
                    if self.key == "rg26c":
                        result = self.workflows.run_auto(self.model, self.sim, emit=emit, canvas=tuple(self.canvas))
                    else:
                        result = self.workflows.run_auto(self.model, self.sim, emit=emit)
                payload = {"kind": "auto", **json_safe(result)}
            except Exception as exc:
                payload = {"kind": "auto", "status": "FAIL", "error": str(exc), "checks": [], "failures": []}
            finally:
                for name, value in saved.items():
                    setattr(self.model, name, value)
            self.auto_running = False
            self.emit("workflow_result", payload)
            self.emit("status", {"connected": self.sim is not None, "auto_running": False, "selftest_running": False})

        threading.Thread(target=worker, name="product-auto", daemon=True).start()
        return {"started": True}

    def _start_selftest(self):
        with self._lock:
            if self._automation_active():
                raise RuntimeError("automation is already running")
            self.selftest_running = True

        def emit(event_type, payload):
            self._workflow_emit(event_type, payload, "selftest")
            if event_type == "check_finished":
                time.sleep(0.03)

        def worker():
            try:
                if self.workflows is not None:
                    result = self.workflows.run_offline_selftest(emit=emit)
                else:
                    result = run_generic_offline_selftest(self.key, emit=emit)
                payload = {"kind": "selftest", **json_safe(result)}
            except Exception as exc:
                payload = {"kind": "selftest", "status": "FAIL", "error": str(exc), "checks": [], "failures": []}
            self.selftest_running = False
            self.emit("workflow_result", payload)
            self.emit("status", {"auto_running": False, "selftest_running": False})

        threading.Thread(target=worker, name="product-selftest", daemon=True).start()
        return {"started": True}

    def _start_fault_matrix(self):
        with self._lock:
            if self._automation_active():
                raise RuntimeError("automation is already running")
            self.fault_running = True

        def worker():
            try:
                with self._io_lock:
                    res = self.model.fault_injector.run_fault_matrix()
                payload = {"kind": "faults", **json_safe(res)}
            except Exception as exc:
                payload = {"kind": "faults", "status": "FAIL", "error": str(exc), "checks": [], "failures": []}
            self.fault_running = False
            self.emit("workflow_result", payload)
            self.emit("status", {"fault_running": False})

        threading.Thread(target=worker, name="product-faults", daemon=True).start()
        return {"started": True}

    def _workflow_emit(self, event_type, payload, kind):
        self.emit("workflow_progress", {"kind": kind, "type": event_type, **json_safe(payload)})

    def _start_suite(self, params):
        with self._lock:
            if self._automation_active():
                raise RuntimeError("automation is already running")
            self.suite_running = True

        def worker():
            try:
                result = self.run_full_suite(params)
                payload = {"kind": "suite", **json_safe(result)}
            except Exception as exc:
                payload = {"kind": "suite", "status": "FAIL", "error": str(exc),
                           "checks": [], "failures": [], "results": []}
            self.suite_running = False
            self.emit("workflow_result", payload)
            self.emit("status", {"suite_running": False})

        threading.Thread(target=worker, name="product-suite", daemon=True).start()
        return {"started": True}

    def run_full_suite(self, params):
        if self.sim is not None:
            self.stop()
        if self.run is None:
            res = run_generic_offline_selftest(self.key)
            return {
                "status": res["status"], "total": 1,
                "passed": 1 if res["status"] == "PASS" else 0,
                "failed": 0 if res["status"] == "PASS" else 1,
                "skipped": 0,
                "results": [{"name": "manifest_generic_selftest", **res}],
            }
        exe = str(Path(params.get("exe", self.product.simulator_exe)).resolve())
        if not os.path.isfile(exe):
            raise FileNotFoundError(exe)
        suite_kwargs = {}
        if getattr(sys, "frozen", False):
            suite_kwargs = {"sim_cwd": self._sim_cwd(), "sim_extra_args": self._resource_args()}
        result = self.run.run_suite(exe=exe, port=int(params.get("port", self.product.default_port)),
                                    filter_name=str(params.get("filter", "")), headless=False,
                                    progress_cb=lambda item: self.emit("suite_progress", json_safe(item)),
                                    **suite_kwargs)
        passed = sum(item["status"] == "PASS" for item in result)
        failed = sum(item["status"] == "FAIL" for item in result)
        skipped = sum(item["status"] == "SKIP" for item in result)
        error = ""
        if not result:
            error = "No regression cases matched the filter."
        elif skipped == len(result):
            error = "All regression cases were skipped."
            reason = next((item["error"] for item in result if item.get("error")), "")
            if reason:
                error += " " + reason
        return {
            "status": "PASS" if passed and not failed else "FAIL",
            "total": len(result),
            "passed": passed,
            "failed": failed,
            "skipped": skipped,
            "error": error,
            "results": json_safe(result),
        }

    def close(self):
        self._stop_event.set()
        self.stop()

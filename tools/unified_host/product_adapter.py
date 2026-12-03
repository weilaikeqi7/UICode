"""Allowlisted adapter from unified-worker commands to one product's host modules."""

from __future__ import annotations

import importlib
import json
import os
import sys
import threading
import time
from pathlib import Path
from typing import Any, Callable

from .paths import app_root, ensure_data_root, source_root
from .products import get_product
from .schema import coerce_value, control_map, initial_values, load_schema, resolve

_ALLOWED_MODEL_METHODS = {
    "reset_media_library", "clear_media_library", "reset_reticle_profiles",
    "start_selftest_sim", "send_initial_mock_snapshot", "tick_simulations",
    "send_reticle_overall", "send_reticle_update", "send_notify", "send_resource_paths",
    "send_response_struct", "send_raw_response", "send_key", "poll_and_handle",
    "drain_and_handle", "handle_tx_frame",
}


class LinkLostError(RuntimeError):
    """The simulator bridge is disconnected or its socket was reset."""


def json_safe(value: Any) -> Any:
    try:
        return json.loads(json.dumps(value, ensure_ascii=False, default=str))
    except Exception:
        return str(value)


def serialize_audit(audit: dict[str, Any], geo_module) -> dict[str, Any]:
    """Return a JSON-safe audit while preserving each node's visible rectangle.

    The three product ``geo`` modules return ``Node`` objects in ``audit['nodes']``.
    ``json_safe(default=str)`` would turn those into opaque strings, preventing the
    Qt canvas from reproducing the legacy clipped geometry view.  Serialize the
    fields explicitly and let the active product's own ``clipped_box`` decide the
    product-specific clipping containers.
    """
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


class ProductAdapter:
    def __init__(self, product: str, emit: Callable[[str, dict[str, Any]], None]):
        self.key = product.lower()
        self.product = get_product(self.key)
        self.schema = load_schema(self.key)
        self.controls = control_map(self.schema)
        self.values = initial_values(self.schema)
        self.emit = emit
        self.sim = None
        self.model = None
        self.geo = None
        self.workflows = None
        self.run = None
        self.link = None
        self.simproc = None
        self.canvas = [self.product.canvas_width, self.product.canvas_height,
                       self.product.canvas_width, self.product.canvas_height]
        self.auto_running = False
        self.selftest_running = False
        self.suite_running = False
        self._frame_seq = 0
        self._record_timer_sec = 0
        self._stop_event = threading.Event()
        self._lock = threading.RLock()
        # SimProc owns one TCP stream and one incremental frame decoder.  All
        # interactive socket reads/writes must be serialized with each other
        # and with automated runs; otherwise two readers can split the same
        # envelope and corrupt it.  Lock order is ALWAYS `_io_lock` before
        # `_lock` (never acquire `_io_lock` while already holding `_lock`).
        self._io_lock = threading.RLock()
        self._load_product_modules()
        self._record_thread = threading.Thread(target=self._record_loop,
                                               name="product-record-timer", daemon=True)
        self._record_thread.start()
        self._simulation_thread = None
        # Only BS7535 currently owns timed host simulations (self-test,
        # compass calibration, ranging countdown).  Other product models are
        # event-driven; calling a missing tick method every 300 ms used to fill
        # their protocol log with AttributeError records.
        if callable(getattr(self.model, "tick_simulations", None)):
            self._simulation_thread = threading.Thread(target=self._simulation_loop,
                                                       name="product-simulation-timer", daemon=True)
            self._simulation_thread.start()

    # ------------------------------------------------------------------ modules
    def _load_product_modules(self):
        for name in list(sys.modules):
            if name in {"_kit", "host_model", "geo", "simproc", "link", "wire_tables", "run", "workflows"}:
                del sys.modules[name]
            elif name.startswith(("bs_case_", "case_", "zk_case_", "bs_gui_case_")):
                del sys.modules[name]
        paths = [str(self.product.host_dir), str(self.product.shared_host_dir), str(app_root())]
        for path in reversed(paths):
            # Product directories contain many same-named modules.  Always
            # move the selected product to the front, even when a previous
            # adapter already inserted that directory into sys.path.
            while path in sys.path:
                sys.path.remove(path)
            sys.path.insert(0, path)
        self.simproc = importlib.import_module("simproc")
        self.link = importlib.import_module("link")
        host_model = importlib.import_module("host_model")
        self.geo = importlib.import_module("geo")
        self.run = importlib.import_module("run")
        self.workflows = importlib.import_module("workflows")
        model_class = {
            "bs7535": "BsHostControllerModel",
            "rg26c": "HostControllerModel",
            "zk1756": "ZkHostControllerModel",
        }[self.key]
        self.model = getattr(host_model, model_class)(sim=None, log_cb=self._on_model_log,
                                                       stdout_log=False)
        self._sync_policies()

    def _on_model_log(self, entry, summary=None, detail=None):
        # All three legacy models call log_cb with one complete record.  Keep
        # the three-argument form for compatibility with older host models.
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
        # The legacy Tk GUI calls tick_simulations() from a 300 ms timer.  The
        # worker needs the same clock; otherwise actions such as the six-step
        # self-test or active recording counter send only their initial packet
        # and never advance.
        while not self._stop_event.wait(0.3):
            self._tick_simulations_once()

    def _tick_simulations_once(self):
        if self._automation_active():
            return
        if self.sim is None or self.sim.sock is None:
            return
        if not self._io_lock.acquire(timeout=0.1):
            return
        try:
            with self._lock:
                if self._stop_event.is_set() or self._automation_active():
                    return
                if self.sim is None or self.sim.sock is None:
                    return
                polled = []
                poll = getattr(self.model, "poll_and_handle", None)
                if callable(poll):
                    polled = poll() or []
                selftest = getattr(self.model, "selftest_sim", {})
                was_selftest = bool(selftest.get("active"))
                tick = getattr(self.model, "tick_simulations", None)
                changed = bool(tick()) if callable(tick) else False
                if self.key == "bs7535" and (was_selftest or selftest.get("active")):
                    self._sync_selftest_controls()
                if (changed or polled) and self.values.get("auto_refresh", True):
                    self.inspect()
        except Exception as exc:
            if not self._note_link_failure(exc):
                self.emit("log", {"direction": "ERROR", "summary": "simulation tick failed",
                                  "detail": str(exc), "time": time.time()})
        finally:
            self._io_lock.release()

    def _sync_selftest_controls(self):
        if self.key != "bs7535":
            return
        selftest = getattr(self.model, "selftest_sim", {})
        items = list(selftest.get("items") or [0] * 7)
        values = {"selftest_state": 0 if selftest.get("active") else 1}
        for index in range(6):
            values["selftest_item_%d" % (index + 1)] = items[index]
        self.values.update(values)
        self.emit("controls", {"values": json_safe(values)})

    # ------------------------------------------------------------------ policy
    def _sync_policies(self):
        if self.model is None:
            return
        for name in ("auto_reply", "closed_loop", "result_code"):
            if name in self.values:
                setattr(self.model, name, self.values[name])
        if self.key == "bs7535" and hasattr(self.model, "live_sensor_sim"):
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
            if control_id == "dynamic_attitude" and hasattr(self.model, "live_sensor_sim"):
                self.model.live_sensor_sim = bool(value)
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
                values = {axis: self.values.get("compass_" + axis, 0.0)
                          for axis in ("yaw", "pitch", "roll")}
                self.model.send_notify("UiNotificationCompassData", values,
                                       msg_name="MSG_4_NOTIFY_COMPASS_DATA")

    # ------------------------------------------------------------------ process
    def _sim_cwd(self) -> str:
        if getattr(sys, "frozen", False):
            return str(app_root() / "assets")
        return str(source_root())

    def _relative_resource(self, path: Path) -> str:
        # LVGL's stdio filesystem prefixes IPC paths with "A:".  Absolute
        # Windows paths such as A:C:/... are not valid for that driver, so all
        # resource paths passed to the simulator must be relative to its
        # explicitly configured working directory.
        return os.path.relpath(str(path), self._sim_cwd()).replace("\\", "/")

    def _resource_paths(self):
        if getattr(sys, "frozen", False):
            return (self._relative_resource(self.product.asset_dir), "mock_thumbs", "reticle",
                    self._relative_resource(self.product.lang_dir))
        album = self.values.get("album_path", "ui/products/%s" % self.key)
        thumb = self.values.get("thumbnail_path", "mock_thumbs")
        translate = self.values.get("translate_path", "ui/products/%s/lang" % self.key)
        return album, thumb, "reticle", translate

    def _launch_geometry(self, params):
        """Resolve the launch canvas from the selected schema option.

        RG26C exposes its two launch geometries as the ``canvas`` select.  The
        selected option carries both the LVGL canvas size and the physical
        framebuffer size (960x720 inside a 1280x720 frame for the framed
        variant), so the adapter must not guess from a legacy display string.
        Explicit per-field params still win for automated callers.
        """
        option = None
        choice = params.get("canvas", self.values.get("canvas"))
        control = self.controls.get("canvas")
        if control and control.get("type") == "select":
            option = next((item for item in control.get("options", [])
                           if item.get("value") == choice), None)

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
        port = int(params.get("port", self.values.get("port", self.product.default_port)))
        language = int(params.get("language", self.values.get("language", 0)))
        first_screen = int(params.get("first_screen", self.values.get("first_screen", 0)))
        args = ["-W", str(width), "-H", str(height)]
        if (fb_width, fb_height) != (width, height):
            args += ["-fb", "%dx%d" % (fb_width, fb_height)]
        args += ["-l", str(language)]
        if self.key != "bs7535":
            args += ["-v", str(int(params.get("playback_view", self.values.get("playback_view", 1))))]
        args += ["-p", str(first_screen)]
        args += self._resource_args()
        args += ["--host-port", str(port)]
        return args, port

    def _attach_startup(self, started: bool, first_screen: int):
        self.model.attach(self.sim)
        self._sync_policies()
        album, thumb, reticle, translate = self._resource_paths()
        if self.key == "bs7535":
            self.model.send_initial_mock_snapshot(album=album, thumb=thumb, translate=translate,
                                                   start_selftest=(first_screen == 1))
        else:
            self.model.send_resource_paths(album=album, thumb=thumb, reticle=reticle,
                                           translate=translate)
            if self.key == "zk1756":
                self.model.send_reticle_overall()
        self.model.drain_and_handle(settle=0.2, timeout=2.5)

    def start(self, params):
        with self._io_lock:
            with self._lock:
                self.stop()
                exe = str(Path(params.get("exe", self.product.simulator_exe)).resolve())
                if not os.path.isfile(exe):
                    raise FileNotFoundError("simulator executable not found: %s" % exe)
                args, port = self._launch_args(params)
                headless = bool(params.get("headless", False))
                config = self.simproc.SimConfig(
                    dll_dirs=(str(Path(exe).parent),), verify_hello=True,
                    allow_stage_retry=False, create_no_window=True,
                )
                self.sim = self.simproc.SimProc(exe, args, cwd=self._sim_cwd(),
                                                headless=headless, config=config)
                self.sim.start_and_connect()
                first_screen = int(params.get("first_screen", self.values.get("first_screen", 0)))
                self._attach_startup(True, first_screen)
                result = self.inspect()
                result.update({"connected": True, "port": self.sim.port, "requested_port": port})
                self.emit("status", {"connected": True, "port": self.sim.port})
                return result

    def connect_existing(self, params):
        with self._io_lock:
            with self._lock:
                self.stop()
                port = int(params.get("port", self.values.get("port", self.product.default_port)))
                self.sim = self.simproc.SimProc.connect_existing(port)
                self._attach_startup(False, 0)
                result = self.inspect()
                result.update({"connected": True, "port": port})
                self.emit("status", {"connected": True, "port": port})
                return result

    def stop(self):
        with self._io_lock:
            with self._lock:
                if self.sim is not None:
                    try:
                        self.sim.stop(graceful=True)
                    except Exception as exc:
                        self.emit("log", {"direction": "ERROR", "summary": "simulator stop failed",
                                          "detail": str(exc), "time": time.time()})
                self.sim = None
                if self.model is not None:
                    self.model.attach(None)
                self.emit("status", {"connected": False, "port": None})
                return {"connected": False}

    # ------------------------------------------------------------------ inspect
    def _require_connected(self):
        if self.sim is None or self.sim.sock is None:
            raise LinkLostError("simulator is not connected")

    def _automation_active(self):
        return self.auto_running or self.selftest_running or self.suite_running

    def _require_io_idle(self):
        if self._automation_active():
            raise RuntimeError("automation is running")

    def _is_link_failure(self, exc):
        """True when the simulator side of the bridge is gone, not a bad request."""
        if isinstance(exc, (ConnectionError, self.simproc.SimDied)):
            return True
        return isinstance(exc, OSError) and getattr(exc, "winerror", None) in (
            10053, 10054, 10058)  # WSAECONNABORTED / WSAECONNRESET / WSAECONNRESET

    def _note_link_failure(self, exc) -> bool:
        """Drop a dead simulator once instead of leaving the UI polling a reset socket."""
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
        self.emit("status", {"connected": False, "port": None})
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
                    audit = self.geo.audit_geometry(dump, canvas_w=cw, canvas_h=ch,
                                                    fb_w=fb_w, fb_h=fb_h)
                    result = {"geo": json_safe(dump), "state": json_safe(state),
                              "audit": serialize_audit(audit, self.geo),
                              "coverage": json_safe(self.model.coverage_summary()),
                              "canvas": list(self.canvas), "connected": True,
                              "port": self.sim.port}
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
                    self.emit("frame", {"sequence": self._frame_seq, "width": width,
                                        "height": height, "ppm": ppm})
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
                "values": json_safe(self.values),
                "model_state": json_safe(getattr(self.model, "state", {})),
                "reticle": json_safe(getattr(self.model, "reticle", {})),
                "coverage": json_safe(self.model.coverage_summary()),
                "records": json_safe(list(getattr(self.model, "records", []))[-250:]),
                "auto_running": self.auto_running,
                "selftest_running": self.selftest_running,
                "suite_running": self.suite_running,
                "canvas": list(self.canvas),
            }

    # ------------------------------------------------------------------ actions
    def _bad_frame(self, kind):
        self._require_connected()
        if kind == "unknown":
            accepted, detail = self.sim.push_ipc(0x00010203, b"")
        else:
            if self.key == "rg26c":
                msg_name = "MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO"
                struct_name = "UiNotificationDeviceInitConfig"
            else:
                msg_name = "MSG_4_NOTIFY_VIDEO_ZOOM_INFO"
                struct_name = "UiNotificationVideoZoomInfo"
            msg_id = self.link.find_msg(msg_name, exact=True)
            if kind == "truncated":
                # 只有 18B 帧头、无结构体正文：concreteMsgType 正确但 actual_len
                # 小于该消息的最小尺寸，validator 以截断帧拒收。
                mtext = self.link.ipc_frame(msg_id)
                accepted, detail = self.sim.push_raw_frame(msg_id, mtext)
            elif kind == "concrete":
                # 正文合法，但帧头 concreteMsgType 故意错成 0x99，与外层消息号
                # 低 8 位不符，validator 以错位帧拒收。
                body = self.link.pack_struct(struct_name, {}, header=True)[self.link.IPC_HEADER_BYTES:]
                mtext = self.link.ipc_frame(0x0999, body)
                accepted, detail = self.sim.push_raw_frame(msg_id, mtext)
            else:
                raise ValueError("unknown bad-frame kind %r" % kind)
        self.model._emit("REJECT" if not accepted else "TX->UI",
                         "坏帧(%s) -> %s (%s)" % (kind, "已拒收" if not accepted else "意外放行", detail),
                         {"accepted": accepted, "detail": detail})
        return {"accepted": accepted, "detail": detail}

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
            for struct, values in {
                "UiNotificationDeviceAbility": {
                    "cameraVideoInputCount": 1, "lowLightVideoInputCount": 1,
                    "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
                    "mainDisplayCount": 1, "wifiCount": 1, "compassCount": 1,
                    "gnssCount": 1, "rangeFinderCount": 1, "panTiltCount": 1,
                },
                "UiNotificationObserveMode": {"mainScreenMode": 2, "pipMode": 0},
                "UiNotificationMainMenuOperate": {"action": 1, "option": 0},
            }.items():
                self.model.send_notify(struct, values)
            return {"ok": True}
        if name == "zk1756_full_status":
            return self._zk1756_full_status()
        if name == "zk1756_attitude_range":
            return self._zk1756_attitude_range()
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
            ("UiNotificationRangeFinderOperate", {"sw": 1}),
            ("UiNotificationLaserRangeInfo", {"targetCount": 2, "firstDistance": 1000.0,
                                               "lastDistance": 1240.0}),
            ("UiNotificationRangeCoolingCountDown", {"countDown": 58}),
            ("UiNotificationCompassInfo", {"yaw": 358.0, "pitch": 0.0, "roll": 0.0}),
            ("UiNotificationRecordStatus", {"countUpTime": 83}),
            ("UiNotificationCaptureStatus", {"captureStatus": 1}),
            ("UiNotificationRealTimePeripheralStatus", {"sdCardPercent": 62, "sdAvailableGB": 30.1,
                                                         "batteryPercent": 86, "externalPower": 0}),
            ("UiNotificationWifiStatus", {"wifiStatus": 1}),
            ("UiNotificationBluetoothStatus", {"bluetoothStatus": 1}),
            ("UiNotificationStarFlashStatus", {"starFlashStatus": 0}),
            ("UiNotificationVideoZoomInfo", {"zoomValue": 4.0, "precision": 1}),
            ("UiNotificationInfraredPseudoColorMode", {"mode": 0}),
            ("UiNotificationOsdSwitch", {"osdSwitch": 1, "dateTimeSwitch": 1}),
        ]
        for struct, values in payloads:
            self.model.send_notify(struct, values)
        return {"ok": True, "notifications": len(payloads)}

    def _zk1756_full_status(self):
        self._require_connected()
        for struct, values in [
            ("UiNotificationRealTimePeripheralStatus", {"sdCardPercent": 62, "sdAvailableGB": 32.5,
                                                         "batteryPercent": 88}),
            ("UiNotificationVideoZoomInfo", {"zoomValue": 4.5, "precision": 1}),
            ("UiNotificationOsdSwitch", {"osdSwitch": 1, "dateTimeSwitch": 1}),
        ]:
            self.model.send_notify(struct, values)
        return {"ok": True}

    def _zk1756_attitude_range(self):
        self._require_connected()
        for struct, values in [
            ("UiNotificationCompassInfo", {"yaw": 45.0, "pitch": 3.5, "roll": -6.2}),
            ("UiNotificationRangeFinderOperate", {"sw": 1}),
            ("UiNotificationLaserRangeInfo", {"targetCount": 1, "hasLocation": 0,
                                               "firstDistance": 256.4}),
        ]:
            self.model.send_notify(struct, values)
        return {"ok": True}

    def _send_response(self, step):
        """Send fixed or legacy variable-length responses on their shared REQ/RES id."""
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
            return self.model.send_raw_response(msg_name, msg_id, mtext,
                                                {"result": result, "version": version})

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
                result = self.model.send_notify(step["struct"], step.get("values", {}),
                                                msg_name=step.get("msg"))
                results.append({"op": op, "result": json_safe(result)})
            elif op == "key":
                result = self.model.send_key(int(step["code"]), int(step.get("in_menu", 1)),
                                             int(step.get("event", 1)))
                results.append({"op": op, "result": json_safe(result)})
            elif op == "menu":
                result = self.model.send_notify("UiNotificationMainMenuOperate",
                                                {"action": int(step["action"]),
                                                 "option": int(step["option"])})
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
                params = dict(params or {})
                results = self._execute_steps(control["action"])
                if (not self._automation_active()
                        and self.values.get("auto_refresh", True)
                        and self.sim is not None and self.sim.sock is not None):
                    try:
                        self.inspect()
                    except Exception as exc:
                        self.emit("log", {"direction": "ERROR", "summary": "auto refresh failed",
                                          "detail": str(exc), "time": time.time()})
                return {"ok": True, "results": json_safe(results)}

    # ------------------------------------------------------------------ automation
    def _start_auto(self):
        with self._lock:
            if self._automation_active():
                raise RuntimeError("automation is already running")
            self._require_connected()
            self.auto_running = True
            # Automated runs are demonstrative: never keep an inherited SDL
            # dummy driver.  BS7535 restarts before its first module; the other
            # products restart below only when their current simulator is hidden.
            was_headless = self.sim.headless
            self.sim.headless = False
        saved = {name: getattr(self.model, name) for name in ("auto_reply", "closed_loop", "result_code")}
        emit = lambda event_type, payload: self._workflow_emit(event_type, payload, "auto")

        def worker():
            try:
                with self._io_lock:
                    if self.key != "bs7535" and was_headless:
                        self.sim.stop(graceful=True)
                        self.sim.start_and_connect()
                        self.model.attach(self.sim)
                    if self.key == "rg26c":
                        result = self.workflows.run_auto(self.model, self.sim, emit=emit,
                                                         canvas=tuple(self.canvas))
                    else:
                        result = self.workflows.run_auto(self.model, self.sim, emit=emit)
                payload = {"kind": "auto", **json_safe(result)}
            except Exception as exc:
                payload = {"kind": "auto", "status": "FAIL",
                           "error": str(exc), "checks": [], "failures": []}
            finally:
                for name, value in saved.items():
                    setattr(self.model, name, value)
            self.auto_running = False
            self.emit("workflow_result", payload)
            self.emit("status", {"connected": self.sim is not None,
                                 "auto_running": False, "selftest_running": False})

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
                # Keep each offline check visible in the UI instead of
                # flashing the entire list in one event-loop turn.
                time.sleep(0.03)

        def worker():
            try:
                result = self.workflows.run_offline_selftest(emit=emit)
                payload = {"kind": "selftest", **json_safe(result)}
            except Exception as exc:
                payload = {"kind": "selftest", "status": "FAIL",
                           "error": str(exc), "checks": [], "failures": []}
            self.selftest_running = False
            self.emit("workflow_result", payload)
            self.emit("status", {"auto_running": False, "selftest_running": False})

        threading.Thread(target=worker, name="product-selftest", daemon=True).start()
        return {"started": True}

    def _workflow_emit(self, event_type, payload, kind):
        self.emit("workflow_progress", {"kind": kind, "type": event_type, **json_safe(payload)})

    def _start_suite(self, params):
        with self._lock:
            if self.auto_running or self.selftest_running or self.suite_running:
                raise RuntimeError("automation is already running")
            self.suite_running = True

        def worker():
            try:
                result = self.run_full_suite(params)
                payload = {"kind": "suite", **json_safe(result)}
            except Exception as exc:
                payload = {
                    "kind": "suite", "status": "FAIL", "error": str(exc),
                    "checks": [], "failures": [], "results": [],
                }
            # Clear the running flag before publishing the result so the GUI
            # can immediately enable a new run without a transient "already
            # running" race.
            self.suite_running = False
            self.emit("workflow_result", payload)
            self.emit("status", {"suite_running": False})

        threading.Thread(target=worker, name="product-suite", daemon=True).start()
        return {"started": True}

    def run_full_suite(self, params):
        if self.sim is not None:
            self.stop()
        exe = str(Path(params.get("exe", self.product.simulator_exe)).resolve())
        if not os.path.isfile(exe):
            raise FileNotFoundError(exe)
        suite_kwargs = {}
        if getattr(sys, "frozen", False):
            # The legacy CLI defaults to the source tree.  A portable run must
            # use the same assets working directory and font/image overrides as
            # the interactive adapter, otherwise language packs and thumbnails
            # are silently missing even though the simulator itself starts.
            suite_kwargs = {"sim_cwd": self._sim_cwd(),
                            "sim_extra_args": self._resource_args()}
        result = self.run.run_suite(exe=exe, port=int(params.get("port", self.product.default_port)),
                                    filter_name=str(params.get("filter", "")), headless=False,
                                    progress_cb=lambda item: self.emit("suite_progress", json_safe(item)),
                                    **suite_kwargs)
        summary = {
            "status": "PASS" if all(item["status"] != "FAIL" for item in result) else "FAIL",
            "total": len(result),
            "passed": sum(1 for item in result if item["status"] == "PASS"),
            "failed": sum(1 for item in result if item["status"] == "FAIL"),
            "skipped": sum(1 for item in result if item["status"] == "SKIP"),
            "results": json_safe(result),
        }
        return summary

    def close(self):
        self._stop_event.set()
        self.stop()

"""Worker process entry point and command dispatcher."""

from __future__ import annotations

import contextlib
import json
import os
import sys
import threading
import time
import traceback
from typing import Any

from .paths import ensure_data_root
from .product_adapter import LinkLostError, ProductAdapter, json_safe, run_generic_offline_selftest
from .products import get_product
from .protocol import FrameDecoder, ProtocolError, decode_json, encode_binary_frame, encode_json, event, response


class Worker:
    def __init__(self, product: str):
        self.product = product
        self._send_lock = threading.Lock()
        self._closed = False
        self.adapter = ProductAdapter(product, emit=self.emit)

    def _send(self, data: bytes):
        with self._send_lock:
            if self._closed:
                return
            view = memoryview(data)
            while view:
                written = os.write(1, view)
                view = view[written:]

    def emit(self, event_type: str, payload: dict[str, Any] | None = None):
        payload = dict(payload or {})
        if event_type == "frame":
            ppm = payload.pop("ppm")
            self._send(encode_binary_frame(payload["sequence"], payload["width"], payload["height"], ppm))
            return
        self._send(encode_json(event(event_type, **json_safe(payload))))

    def dispatch(self, command: dict[str, Any]):
        request_id = int(command.get("id", 0))
        name = command.get("command")
        params = command.get("params") or {}
        try:
            if name == "ping":
                result = {"pong": True, "time": time.time()}
            elif name == "set_control":
                result = self.adapter.set_control(str(params["id"]), params.get("value"))
            elif name == "execute_action":
                result = self.adapter.execute_action(str(params["id"]), params.get("params"))
            elif name == "start":
                result = self.adapter.start(params)
            elif name == "connect":
                result = self.adapter.connect_existing(params)
            elif name == "connect_board":
                result = self.adapter.connect_board(params)
            elif name == "stop":
                result = self.adapter.stop()
            elif name == "inspect":
                result = self.adapter.inspect()
            elif name == "frame":
                result = self.adapter.fetch_frame(params)
            elif name == "state":
                result = self.adapter.state()
            elif name == "auto":
                result = self.adapter._start_auto()
            elif name == "selftest":
                result = self.adapter._start_selftest()
            elif name == "fault_matrix":
                result = self.adapter._start_fault_matrix()
            elif name == "run_fault_scenario":
                result = self.adapter.run_fault_scenario(params)
            elif name == "set_delay_rule":
                result = self.adapter.set_delay_rule(params)
            elif name == "send_raw_packet":
                result = self.adapter.send_raw_packet(params)
            elif name == "toggle_trace_record":
                result = self.adapter.toggle_trace_record(params)
            elif name == "load_trace":
                result = self.adapter.load_trace(params)
            elif name == "step_trace":
                result = self.adapter.step_trace(params)
            elif name == "suite":
                result = self.adapter._start_suite(params)
            elif name == "shutdown":
                result = self.adapter.close()
                self.emit("shutdown", {"ok": True})
                self._closed = True
            else:
                raise KeyError("unknown command %r" % name)
            if not self._closed:
                self._send(encode_json(response(request_id, True, json_safe(result))))
        except LinkLostError as exc:
            if not self._closed:
                self._send(encode_json(response(request_id, False, error=str(exc))))
        except Exception as exc:
            if not self._closed:
                self._send(encode_json(response(request_id, False, error=str(exc))))
                self.emit("log", {"direction": "ERROR", "summary": "worker command failed",
                                  "detail": traceback.format_exc(), "time": time.time()})
        return name == "shutdown"

    def run(self):
        ensure_data_root()
        self.emit("ready", {"product": self.product, "title": get_product(self.product).title,
                            "version": 2, "pid": os.getpid()})
        decoder = FrameDecoder()
        while not self._closed:
            data = os.read(0, 65536)
            if not data:
                break
            try:
                frames = decoder.feed(data)
            except ProtocolError as exc:
                self.emit("log", {"direction": "ERROR", "summary": "protocol error",
                                  "detail": str(exc), "time": time.time()})
                break
            for _kind, payload in frames:
                try:
                    command = decode_json(payload)
                except ProtocolError as exc:
                    self.emit("log", {"direction": "ERROR", "summary": "invalid command",
                                      "detail": str(exc), "time": time.time()})
                    continue
                if self.dispatch(command):
                    break
        self.adapter.close()
        return 0


def worker_main(product: str) -> int:
    diagnostic = sys.stderr
    if diagnostic is None:
        diagnostic = open(os.devnull, "w", encoding="utf-8")
    with contextlib.redirect_stdout(diagnostic):
        worker = Worker(product)
    return worker.run()


def headless_selftest(products: list[str], with_simulator: bool = False) -> int:
    """Packaged CLI selftest; does not import Qt or Tk."""
    reports = []
    failed = False
    diagnostic = sys.stderr
    if diagnostic is None:
        diagnostic = open(os.devnull, "w", encoding="utf-8")
    for key in products:
        with contextlib.redirect_stdout(diagnostic):
            adapter = ProductAdapter(key, emit=lambda *args, **kwargs: None)
            try:
                if with_simulator:
                    report = adapter.run_full_suite({})
                elif adapter.workflows is not None:
                    report = adapter.workflows.run_offline_selftest()
                else:
                    report = run_generic_offline_selftest(key)
            finally:
                adapter.close()
        report["product"] = key
        reports.append(report)
        failed = failed or report.get("status") != "PASS"
    output = json.dumps({"status": "FAIL" if failed else "PASS", "reports": reports},
                        ensure_ascii=False, indent=2, default=str) + "\n"
    encoded = output.encode("utf-8")
    if sys.stdout is not None and hasattr(sys.stdout, "buffer"):
        sys.stdout.buffer.write(encoded)
        sys.stdout.buffer.flush()
    else:
        os.write(1, encoded)
    return 1 if failed else 0

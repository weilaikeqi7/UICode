"""Worker process entry point and command dispatcher."""

from __future__ import annotations

import contextlib
import json
import os
import sys
import threading
import traceback
from typing import Any

from .paths import ensure_data_root
from .product_adapter import LinkLostError, ProductAdapter, json_safe
from .products import get_product, product_list
from .protocol import (
    FrameDecoder,
    ProtocolError,
    decode_binary_frame,
    decode_json,
    encode_binary_frame,
    encode_json,
    event,
    response,
)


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
            # A windowed PyInstaller process has sys.stdout == None even when
            # QProcess redirected the underlying standard handle.  Writing to
            # fd 1 keeps the worker protocol alive in both console and
            # windowed builds.
            view = memoryview(data)
            while view:
                written = os.write(1, view)
                view = view[written:]

    def emit(self, event_type: str, payload: dict[str, Any] | None = None):
        payload = dict(payload or {})
        if event_type == "frame":
            ppm = payload.pop("ppm")
            self._send(encode_binary_frame(payload["sequence"], payload["width"],
                                           payload["height"], ppm))
            return
        self._send(encode_json(event(event_type, **json_safe(payload))))

    def dispatch(self, command: dict[str, Any]):
        request_id = int(command.get("id", 0))
        name = command.get("command")
        params = command.get("params") or {}
        try:
            if name == "ping":
                result = {"pong": True, "time": __import__("time").time()}
            elif name == "set_control":
                result = self.adapter.set_control(str(params["id"]), params.get("value"))
            elif name == "execute_action":
                result = self.adapter.execute_action(str(params["id"]), params.get("params"))
            elif name == "start":
                result = self.adapter.start(params)
            elif name == "connect":
                result = self.adapter.connect_existing(params)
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
            # A disconnected simulator is an expected state, not a worker crash.
            # The adapter already emitted one concise "connection lost" log when
            # it dropped the socket; do not add a traceback on every queued frame.
            if not self._closed:
                self._send(encode_json(response(request_id, False, error=str(exc))))
        except Exception as exc:
            if not self._closed:
                self._send(encode_json(response(request_id, False, error=str(exc))))
                self.emit("log", {"direction": "ERROR", "summary": "worker command failed",
                                  "detail": traceback.format_exc(), "time": __import__("time").time()})
        return name == "shutdown"

    def run(self):
        ensure_data_root()
        self.emit("ready", {"product": self.product, "title": get_product(self.product).title,
                            "version": 1, "pid": __import__("os").getpid()})
        decoder = FrameDecoder()
        while not self._closed:
            # os.read returns as soon as any pipe bytes are available.  A
            # buffered stdin.read(65536) can wait for a full buffer or EOF,
            # which deadlocks the request/response protocol.
            data = os.read(0, 65536)
            if not data:
                break
            try:
                frames = decoder.feed(data)
            except ProtocolError as exc:
                self.emit("log", {"direction": "ERROR", "summary": "protocol error",
                                  "detail": str(exc), "time": __import__("time").time()})
                break
            for _kind, payload in frames:
                try:
                    command = decode_json(payload)
                except ProtocolError as exc:
                    self.emit("log", {"direction": "ERROR", "summary": "invalid command",
                                      "detail": str(exc), "time": __import__("time").time()})
                    continue
                if self.dispatch(command):
                    break
        self.adapter.close()
        return 0


def worker_main(product: str) -> int:
    # Product modules are legacy host tools and may print diagnostics.  Keep
    # fd 1 pristine for the binary protocol while imports are initialised.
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
                else:
                    report = adapter.workflows.run_offline_selftest()
            finally:
                adapter.close()
        report["product"] = key
        reports.append(report)
        failed = failed or report.get("status") != "PASS"
    output = json.dumps({"status": "FAIL" if failed else "PASS", "reports": reports},
                        ensure_ascii=False, indent=2, default=str) + "\n"
    encoded = output.encode("utf-8")
    if sys.stdout is not None and hasattr(sys.stdout, "buffer"):
        # Redirected Windows stdout commonly uses GBK.  Write UTF-8 bytes
        # directly so non-ASCII check names cannot abort an otherwise valid run.
        sys.stdout.buffer.write(encoded)
        sys.stdout.buffer.flush()
    else:
        os.write(1, encoded)
    return 1 if failed else 0

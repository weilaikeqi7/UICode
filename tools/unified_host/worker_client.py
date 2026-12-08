from __future__ import annotations

import os
import sys
from typing import Any, Callable

from PySide6.QtCore import QObject, QProcess, QProcessEnvironment, QTimer, Signal

from .paths import app_root, source_root
from .protocol import (
    FrameDecoder,
    ProtocolError,
    decode_binary_frame,
    decode_json,
    encode_json,
    KIND_FRAME,
)


class WorkerClient(QObject):
    response_received = Signal(int, bool, object, str)
    event_received = Signal(str, dict)
    frame_received = Signal(object)
    stderr_received = Signal(str)
    started_changed = Signal(bool)
    process_error = Signal(str)

    def __init__(self, parent=None):
        super().__init__(parent)
        self.product = ""
        self._request_id = 0
        self._pending: dict[int, tuple[Callable, QTimer]] = {}
        self._decoder = FrameDecoder()
        self.process = QProcess(self)
        self.process.setProcessChannelMode(QProcess.SeparateChannels)
        self.process.readyReadStandardOutput.connect(self._read_stdout)
        self.process.readyReadStandardError.connect(self._read_stderr)
        self.process.started.connect(self._on_started)
        self.process.finished.connect(self._on_finished)
        self.process.errorOccurred.connect(self._on_error)

    @property
    def running(self) -> bool:
        return self.process.state() != QProcess.NotRunning

    def start(self, product: str):
        self.stop()
        self.product = product
        self._decoder = FrameDecoder()
        if getattr(sys, "frozen", False):
            program = QProcessEnvironment.systemEnvironment().value("UNIFIED_BS_HOST_EXE") or sys.executable
            args = ["--worker", "--product", product]
        else:
            program = sys.executable
            args = ["-m", "unified_host", "--worker", "--product", product]
        env = QProcessEnvironment.systemEnvironment()
        tools_root = str(source_root() / "tools")
        current = env.value("PYTHONPATH", "")
        env.insert("PYTHONPATH", tools_root + (os.pathsep + current if current else ""))
        self.process.setProcessEnvironment(env)
        self.process.setWorkingDirectory(str(app_root()))
        self.process.start(program, args)

    def request(self, command: str, params: dict[str, Any] | None = None,
                callback: Callable[[bool, Any, str], None] | None = None,
                timeout_ms: int = 30000) -> int:
        if not self.running:
            if callback:
                callback(False, None, "worker is not running")
            return 0
        self._request_id += 1
        request_id = self._request_id
        timer = QTimer(self)
        timer.setSingleShot(True)
        timer.timeout.connect(lambda: self._timeout(request_id))
        timer.start(timeout_ms)
        self._pending[request_id] = (callback, timer)
        self.process.write(encode_json({"type": "command", "id": request_id,
                                        "command": command, "params": params or {}}))
        return request_id

    def _timeout(self, request_id: int):
        pending = self._pending.pop(request_id, None)
        if pending:
            pending[1].stop()
            if pending[0]:
                pending[0](False, None, "request timed out")

    def _read_stdout(self):
        data = bytes(self.process.readAllStandardOutput())
        if not data:
            return
        try:
            frames = self._decoder.feed(data)
        except ProtocolError as exc:
            self.process_error.emit("worker protocol error: %s" % exc)
            return
        for kind, payload in frames:
            if kind == KIND_FRAME:
                try:
                    self.frame_received.emit(decode_binary_frame(payload))
                except ProtocolError as exc:
                    self.process_error.emit("invalid worker frame: %s" % exc)
                continue
            try:
                message = decode_json(payload)
            except ProtocolError as exc:
                self.process_error.emit("invalid worker JSON: %s" % exc)
                continue
            if message.get("type") == "response":
                request_id = int(message.get("id", 0))
                pending = self._pending.pop(request_id, None)
                if pending:
                    pending[1].stop()
                    if pending[0]:
                        pending[0](bool(message.get("ok")), message.get("result"),
                                   str(message.get("error", "")))
            elif message.get("type") == "event":
                self.event_received.emit(str(message.get("event", "")),
                                         {key: value for key, value in message.items()
                                          if key not in ("type", "event")})

    def _read_stderr(self):
        data = bytes(self.process.readAllStandardError())
        if data:
            self.stderr_received.emit(data.decode("utf-8", "replace"))

    def _on_started(self):
        try:
            self.started_changed.emit(True)
        except RuntimeError:
            pass

    def _on_finished(self, _code: int = 0, _status=None):
        for request_id, (callback, timer) in list(self._pending.items()):
            try:
                timer.stop()
            except RuntimeError:
                pass
            if callback:
                callback(False, None, "worker exited")
        self._pending.clear()
        try:
            self.started_changed.emit(False)
        except RuntimeError:
            pass

    def _on_error(self, error):
        if error == QProcess.FailedToStart:
            self.process_error.emit("failed to start worker process")
        elif error not in (QProcess.Crashed,):
            self.process_error.emit(self.process.errorString())

    def stop(self, wait_ms: int = 2500):
        if not self.running:
            return
        try:
            self.request("shutdown", timeout_ms=wait_ms)
        except Exception:
            pass
        if not self.process.waitForFinished(wait_ms):
            self.process.kill()
            self.process.waitForFinished(1500)

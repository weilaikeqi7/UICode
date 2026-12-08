"""Pluggable transports (Windows Simulator, Linux Board Agent, Trace Replay) and TraceRecorder."""

from __future__ import annotations

import json
import threading
import time
from pathlib import Path
from typing import Any

from . import sim_transport
from . import wire_codec as link

SimTcpTransport = sim_transport.SimProc


class BoardAgentTransport(sim_transport._UibgTcpClient):
    """Connects over TCP using 24B UIBG envelopes to a remote Linux board_agent."""

    def __init__(self, host: str, port: int = 29390, timeout: float = 6.0):
        super().__init__()
        self.host = str(host)
        self.port = int(port)
        self._timeout = float(timeout)
        self.supports_geo = False
        self.supports_video = False
        self.hello_info: dict[str, Any] = {}

    def connect_and_hello(self) -> "BoardAgentTransport":
        self.connect(timeout=self._timeout, host=self.host)
        try:
            self.hello_info = self.hello()
            self.supports_geo = bool(self.hello_info.get("supports_geo", False))
            self.supports_video = bool(self.hello_info.get("supports_video", False))
        except Exception:
            self.hello_info = {"mode": "board_agent", "host": self.host, "port": self.port}
        return self

    def geo(self, timeout: float = 5.0) -> dict[str, Any]:
        if not self.supports_geo:
            return {
                "roots": [],
                "nodes_used": 0,
                "board_mode": True,
                "host": self.host,
                "port": self.port,
            }
        return super().geo(timeout=timeout)

    def state(self, timeout: float = 5.0) -> dict[str, Any]:
        return {
            "transport": "board_agent",
            "host": self.host,
            "port": self.port,
            "hello": self.hello_info,
        }

    def frame(self, width: int = 0, height: int = 0, timeout: float = 3.0) -> bytes:
        if not self.supports_video:
            raise RuntimeError("remote Linux board_agent does not provide framebuffer dump")
        return super().frame(width=width, height=height, timeout=timeout)

    def stop(self, graceful: bool = True):
        if graceful and self.sock is not None:
            self.quit()
        self.close()

    def kill(self):
        self.close()


class TraceRecorder:
    """Thread-safe sanitized JSONL recorder for 9341 frames."""

    def __init__(self, path: str | Path | None = None):
        self.path = Path(path) if path else None
        self.enabled = self.path is not None
        self.entries: list[dict[str, Any]] = []
        self._lock = threading.Lock()

    def start(self, path: str | Path) -> Path:
        with self._lock:
            self.path = Path(path)
            self.path.parent.mkdir(parents=True, exist_ok=True)
            self.enabled = True
            return self.path

    def stop(self) -> Path | None:
        with self._lock:
            self.enabled = False
            return self.path

    def record(self, direction: str, msg_name: str, msg_type: int | str,
               fields: dict[str, Any] | None = None, hex_str: str = "") -> dict[str, Any]:
        sanitized_fields = link.redact_fields(msg_name, dict(fields or {}))
        safe_hex = (
            "[REDACTED]" if msg_name in link.registry_data.SENSITIVE_FIELDS else str(hex_str or "")
        )
        entry = {
            "ts": round(time.time(), 4),
            "direction": str(direction),
            "msg_name": str(msg_name),
            "msg_type": msg_type if isinstance(msg_type, str) else ("0x%08x" % (int(msg_type) & 0xFFFFFFFF)),
            "fields": sanitized_fields,
            "hex": safe_hex,
        }
        with self._lock:
            self.entries.append(entry)
            if len(self.entries) > 2000:
                self.entries = self.entries[-1500:]
            if self.enabled and self.path is not None:
                self.path.parent.mkdir(parents=True, exist_ok=True)
                with self.path.open("a", encoding="utf-8") as stream:
                    stream.write(json.dumps(entry, ensure_ascii=False, default=str) + "\n")
        return entry


class TraceReplaySession:
    """Loads a .jsonl trace and replays TX->UI frames step-by-step or in batch."""

    def __init__(self, path: str | Path):
        self.path = Path(path)
        self.events = self._load(self.path)
        self.cursor = 0

    @staticmethod
    def _load(path: Path) -> list[dict[str, Any]]:
        out: list[dict[str, Any]] = []
        with path.open("r", encoding="utf-8") as stream:
            for line_no, raw in enumerate(stream, start=1):
                raw = raw.strip()
                if not raw:
                    continue
                obj = json.loads(raw)
                if not isinstance(obj, dict):
                    raise ValueError("trace line %d is not a JSON object" % line_no)
                out.append(obj)
        return out

    @property
    def total(self) -> int:
        return len(self.events)

    @property
    def remaining(self) -> int:
        return max(0, len(self.events) - self.cursor)

    def reset(self):
        self.cursor = 0

    def step(self, twin=None) -> dict[str, Any] | None:
        if self.cursor >= len(self.events):
            return None
        ev = self.events[self.cursor]
        self.cursor += 1
        direction = str(ev.get("direction", ""))
        msg_name = str(ev.get("msg_name", ""))
        fields = dict(ev.get("fields") or {})
        replayed = False
        if twin is not None and "TX" in direction and twin.sim is not None:
            struct_name = link.registry_data.MSG_TO_NOTIFY_STRUCT.get(msg_name)
            if struct_name and struct_name != "UiNotificationResourcePathInfo":
                twin.send_notify(struct_name, fields, msg_name=msg_name)
                replayed = True
        return {
            "index": self.cursor,
            "total": len(self.events),
            "event": ev,
            "replayed_to_sim": replayed,
        }

    def replay_all(self, twin=None, interval_sec: float = 0.0) -> list[dict[str, Any]]:
        results = []
        while self.cursor < len(self.events):
            res = self.step(twin=twin)
            if res is not None:
                results.append(res)
            if interval_sec > 0 and self.cursor < len(self.events):
                time.sleep(min(interval_sec, 0.25))
        return results

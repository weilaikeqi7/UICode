"""Versioned binary framing for the unified host GUI/worker protocol."""

from __future__ import annotations

import json
import struct
from dataclasses import dataclass
from typing import Any, Iterable

MAGIC = b"UBH1"
VERSION = 1
KIND_JSON = 1
KIND_FRAME = 2
HEADER = struct.Struct("<4sII")
FRAME_HEADER = struct.Struct("<QII")  # sequence, width, height, then PPM bytes
MAX_PAYLOAD = 64 * 1024 * 1024


class ProtocolError(ValueError):
    """Raised for malformed or unsupported protocol frames."""


def encode_frame(kind: int, payload: bytes) -> bytes:
    if kind not in (KIND_JSON, KIND_FRAME):
        raise ProtocolError("unsupported message kind: %r" % (kind,))
    if len(payload) > MAX_PAYLOAD:
        raise ProtocolError("message payload too large: %d" % len(payload))
    return HEADER.pack(MAGIC, kind, len(payload)) + payload


def decode_frame(frame: bytes) -> tuple[int, bytes]:
    if len(frame) < HEADER.size:
        raise ProtocolError("short frame header")
    magic, kind, size = HEADER.unpack_from(frame)
    if magic != MAGIC:
        raise ProtocolError("bad protocol magic")
    if kind not in (KIND_JSON, KIND_FRAME):
        raise ProtocolError("unsupported message kind: %r" % (kind,))
    if size > MAX_PAYLOAD:
        raise ProtocolError("message payload too large: %d" % size)
    if len(frame) != HEADER.size + size:
        raise ProtocolError("frame length mismatch")
    return kind, frame[HEADER.size:]


class FrameDecoder:
    """Incremental decoder that tolerates arbitrary TCP/pipe chunk boundaries."""

    def __init__(self, max_payload: int = MAX_PAYLOAD):
        self.max_payload = int(max_payload)
        self._buffer = bytearray()

    @property
    def pending(self) -> int:
        return len(self._buffer)

    def feed(self, data: bytes) -> list[tuple[int, bytes]]:
        if not data:
            return []
        self._buffer.extend(data)
        out: list[tuple[int, bytes]] = []
        while len(self._buffer) >= HEADER.size:
            magic, kind, size = HEADER.unpack_from(self._buffer)
            if magic != MAGIC:
                raise ProtocolError("bad protocol magic")
            if kind not in (KIND_JSON, KIND_FRAME):
                raise ProtocolError("unsupported message kind: %r" % (kind,))
            if size > self.max_payload:
                raise ProtocolError("message payload too large: %d" % size)
            total = HEADER.size + size
            if len(self._buffer) < total:
                break
            payload = bytes(self._buffer[HEADER.size:total])
            del self._buffer[:total]
            out.append((kind, payload))
        return out


def json_bytes(message: dict[str, Any]) -> bytes:
    return json.dumps(message, ensure_ascii=False, separators=(",", ":")).encode("utf-8")


def encode_json(message: dict[str, Any]) -> bytes:
    return encode_frame(KIND_JSON, json_bytes(message))


def decode_json(payload: bytes) -> dict[str, Any]:
    try:
        value = json.loads(payload.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ProtocolError("invalid JSON payload: %s" % exc) from exc
    if not isinstance(value, dict):
        raise ProtocolError("JSON payload must be an object")
    return value


def encode_binary_frame(sequence: int, width: int, height: int, ppm: bytes) -> bytes:
    if not ppm.startswith(b"P6\n"):
        raise ProtocolError("frame payload must be a binary PPM (P6)")
    return encode_frame(KIND_FRAME, FRAME_HEADER.pack(int(sequence), int(width), int(height)) + ppm)


@dataclass(frozen=True)
class BinaryFrame:
    sequence: int
    width: int
    height: int
    ppm: bytes


def decode_binary_frame(payload: bytes) -> BinaryFrame:
    if len(payload) < FRAME_HEADER.size:
        raise ProtocolError("short binary frame header")
    sequence, width, height = FRAME_HEADER.unpack_from(payload)
    ppm = payload[FRAME_HEADER.size:]
    if width <= 0 or height <= 0:
        raise ProtocolError("invalid frame dimensions")
    if not ppm.startswith(b"P6\n"):
        raise ProtocolError("frame payload must be a binary PPM (P6)")
    return BinaryFrame(sequence, width, height, ppm)


def response(request_id: int, ok: bool, result: Any = None, error: str | None = None) -> dict[str, Any]:
    message: dict[str, Any] = {"type": "response", "id": int(request_id), "ok": bool(ok)}
    if ok:
        message["result"] = result
    else:
        message["error"] = error or "request failed"
    return message


def event(event_type: str, **fields: Any) -> dict[str, Any]:
    # Progress payloads use ``type`` for their own phase (case_started,
    # case_finished, ...).  Keep that value without letting it overwrite the
    # outer WorkerClient envelope's ``type: event`` marker.
    fields = dict(fields)
    if "type" in fields:
        fields.setdefault("progress_type", fields.pop("type"))
    fields.pop("event", None)
    return {"type": "event", "event": event_type, **fields}


def iter_json_lines(messages: Iterable[dict[str, Any]]) -> Iterable[bytes]:
    for message in messages:
        yield json_bytes(message)

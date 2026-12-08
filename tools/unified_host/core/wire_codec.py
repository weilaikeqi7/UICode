"""Shared 9341 wire codec and 24B UIBG envelope framing.

All protocol structures, enum IDs, static sizes, sensitive-field redaction
rules, and domain hints come from the single-source generated registry
``core.registry_data`` (derived directly from ``ui/ipc/protocol/*.h``).
"""

from __future__ import annotations

import struct
from typing import Any

from . import registry_data

MAGIC = b"UIBG"
HEADER = struct.Struct("<4sBBHIIII")
HEADER_BYTES = HEADER.size            # 24B UIBG envelope header
MAX_PAYLOAD = 4096
MAX_CHUNKS = 1024                     # 1024 * 4096 = 4MB

KIND_CONTROL = 1
KIND_TX_IPC = 2
KIND_RX_IPC = 3

FLAG_REPLY = 0x01
OP_REPLY_BIT = 0x8000

OP_HELLO = 1
OP_GEO_DUMP = 2
OP_STATE_DUMP = 3
OP_PING = 4
OP_QUIT = 5
OP_RX_IPC = 6
OP_FRAME_DUMP = 7

MSG_VERSION = 0
MAX_DATA_LENGTH = 636
IPC_HEADER_BYTES = 18

_SKIP_SUFFIXES = ("_OFFSET", "_BUTT", "_INIT")

PRIM = {
    "ROE_U8": "<B", "ROE_S8": "<b",
    "ROE_U16": "<H", "ROE_S16": "<h",
    "ROE_U32": "<I", "ROE_S32": "<i",
    "ROE_U64": "<Q", "ROE_S64": "<q",
    "ROE_SL": "<i", "ROE_UL": "<I",
    "char": "<c", "ROE_CHAR": "<c",
    "int": "<i", "unsigned int": "<I", "float": "<f", "double": "<d",
    "ROE_F32": "<f", "ROE_F64": "<d", "ROE_BOOL": "<B", "bool": "<B",
    "ROE_FLOAT": "<f", "ROE_DOUBLE": "<d",
}

PRIM_BOUNDS = {
    "ROE_U8": (0, 255),
    "ROE_S8": (-128, 127),
    "ROE_U16": (0, 65535),
    "ROE_S16": (-32768, 32767),
    "ROE_U32": (0, 4294967295),
    "ROE_S32": (-2147483648, 2147483647),
    "ROE_BOOL": (0, 1),
    "bool": (0, 1),
}


def _build_msg_by_id() -> dict[int, str]:
    out: dict[int, str] = {}
    for name, value in registry_data.MSG.items():
        if name.endswith(_SKIP_SUFFIXES):
            continue
        out.setdefault(value, name)
    return out


def _build_req_by_msg() -> dict[int, dict[str, Any]]:
    out: dict[int, dict[str, Any]] = {}
    for item in registry_data.REQUESTS:
        msg_name = item.get("msg")
        msg_id = registry_data.MSG.get(msg_name)
        if msg_id is not None:
            out[msg_id] = item
    return out


_MSG_BY_ID: dict[int, str] | None = None
_REQ_BY_MSG: dict[int, dict[str, Any]] | None = None


def msg_name_by_id(msg_type: int) -> str:
    global _MSG_BY_ID
    if _MSG_BY_ID is None:
        _MSG_BY_ID = _build_msg_by_id()
    return _MSG_BY_ID.get(msg_type, "UNKNOWN_0x%08X" % (msg_type & 0xFFFFFFFF))


def req_meta_by_msg(msg_type: int) -> dict[str, Any] | None:
    global _REQ_BY_MSG
    if _REQ_BY_MSG is None:
        _REQ_BY_MSG = _build_req_by_msg()
    return _REQ_BY_MSG.get(msg_type)


def envelope(kind: int, op: int, seq: int, payload: bytes = b"",
             flags: int = 0, total: int = 1, index: int = 0) -> bytes:
    payload = payload or b""
    if len(payload) > MAX_PAYLOAD:
        raise ValueError("payload exceeds %d bytes" % MAX_PAYLOAD)
    return HEADER.pack(MAGIC, kind, flags, op, seq, len(payload), total, index) + payload


class Frame:
    __slots__ = ("kind", "flags", "op", "seq", "payload", "total", "index")

    def __init__(self, kind, flags, op, seq, payload, total, index):
        self.kind = kind
        self.flags = flags
        self.op = op
        self.seq = seq
        self.payload = payload
        self.total = total
        self.index = index

    @property
    def is_reply(self) -> bool:
        return bool(self.flags & FLAG_REPLY)

    @property
    def base_op(self) -> int:
        return self.op & ~OP_REPLY_BIT

    def __repr__(self) -> str:
        return "Frame(kind=%d op=0x%04x seq=%d len=%d %d/%d)" % (
            self.kind, self.op, self.seq, len(self.payload), self.index + 1, self.total)


class ProtocolError(Exception):
    pass


class Reader:
    """Streaming envelope decoder supporting multi-chunk reassembly."""

    def __init__(self):
        self.buf = b""
        self.pending = {}

    def feed(self, data: bytes) -> list[Frame]:
        self.buf += data
        out: list[Frame] = []
        while len(self.buf) >= HEADER_BYTES:
            magic, kind, flags, op, seq, length, total, index = HEADER.unpack_from(self.buf, 0)
            if magic != MAGIC:
                self.buf = b""
                raise ProtocolError("bad envelope magic: %r" % (magic,))
            if length > MAX_PAYLOAD:
                self.buf = b""
                raise ProtocolError("payload length %d exceeds %d" % (length, MAX_PAYLOAD))
            if len(self.buf) < HEADER_BYTES + length:
                break
            payload = self.buf[HEADER_BYTES:HEADER_BYTES + length]
            self.buf = self.buf[HEADER_BYTES + length:]
            if total <= 1:
                out.append(Frame(kind, flags, op, seq, payload, total, index))
                continue
            if total > MAX_CHUNKS:
                self.buf = b""
                raise ProtocolError("unexpected chunk total %d" % total)
            key = (kind, op, seq)
            slots = self.pending.setdefault(key, {})
            slots[index] = payload
            if len(slots) == total:
                joined = b"".join(slots[i] for i in range(total))
                del self.pending[key]
                out.append(Frame(kind, flags, op, seq, joined, total, 0))
        return out


def ipc_frame(msg_type: int, payload: bytes = b"", strings=()) -> bytes:
    payload = payload or b""
    body = bytes([MSG_VERSION, msg_type & 0xFF]) + struct.pack("<qq", 0, 0) + payload
    for text in strings:
        raw = text.encode("utf-8") + b"\x00"
        if len(raw) > 254:
            raise ValueError("string too long for wire: %r" % (text,))
        body += bytes([len(raw)]) + raw
    if len(body) > MAX_DATA_LENGTH:
        raise ValueError("dataLength %d exceeds %d" % (len(body), MAX_DATA_LENGTH))
    return struct.pack("<i", len(body)) + body


def ipc_message(msg_type: int, payload: bytes = b"", strings=()) -> bytes:
    return struct.pack("<I", msg_type & 0xFFFFFFFF) + ipc_frame(msg_type, payload, strings)


def ipc_message_from_raw(msg_type: int, mtext: bytes) -> bytes:
    if len(mtext) < 4:
        raise ValueError("short mtext (%d)" % len(mtext))
    data_len = struct.unpack_from("<i", mtext, 0)[0]
    if data_len < IPC_HEADER_BYTES or data_len > MAX_DATA_LENGTH or data_len != len(mtext) - 4:
        raise ValueError("bad mtext dataLength %d (len=%d)" % (data_len, len(mtext)))
    return struct.pack("<I", msg_type & 0xFFFFFFFF) + mtext


def ipc_message_from_body(msg_type: int, body: bytes) -> bytes:
    if len(body) > MAX_DATA_LENGTH:
        raise ValueError("dataLength %d exceeds %d" % (len(body), MAX_DATA_LENGTH))
    return struct.pack("<I", msg_type & 0xFFFFFFFF) + struct.pack("<i", len(body)) + body


def req_struct_map() -> dict[str, int]:
    out: dict[str, int] = {}
    for item in registry_data.REQUESTS:
        if item.get("payload"):
            out[item["payload"]] = registry_data.MSG[item["msg"]]
    return out


def find_msg(needle: str, exact: bool = False) -> int:
    if exact:
        if needle in registry_data.MSG:
            return registry_data.MSG[needle]
        raise KeyError("unknown exact message %r" % (needle,))
    needle_up = needle.upper()
    hits = [(k, v) for k, v in registry_data.MSG.items() if needle_up in k.upper()]
    if not hits:
        raise KeyError("no message matching %r" % (needle,))
    if len(hits) > 1:
        raise KeyError("ambiguous message %r: %s" % (needle, [k for k, _ in hits[:6]]))
    return hits[0][1]


def split_ipc_message(raw: bytes) -> tuple[int, int, bytes]:
    if len(raw) < 8:
        raise ProtocolError("short ipc payload (%d)" % len(raw))
    msg_type, data_len = struct.unpack_from("<Ii", raw, 0)
    return msg_type, data_len, raw[4:]


def _structs() -> dict[str, dict]:
    return registry_data.STRUCTS


def _coerce_prim(fmt: str, value: Any):
    if fmt == "<c":
        return value if isinstance(value, bytes) else str(value).encode("utf-8")[:1]
    if isinstance(value, str):
        text = value.strip()
        if fmt in ("<f", "<d"):
            return float(text)
        return int(text, 0) if text.lower().startswith(("0x", "-0x", "+0x")) else int(text)
    if fmt in ("<f", "<d"):
        return float(value)
    return int(value) if isinstance(value, bool) else value


def pack_struct(name: str, values: dict[str, Any] | None = None,
                header: bool = True, tail: bytes = b"", strict: bool = True,
                clamp_bounds: bool = False) -> bytes:
    values = dict(values or {})
    structs = _structs()
    meta = structs.get(name)
    if meta is None:
        raise KeyError("unknown struct %s" % name)

    if strict and values:
        valid_fields = {f for f, _, _ in meta["fields"] if f != "header"}
        unknown = set(values.keys()) - valid_fields
        if unknown:
            raise KeyError("pack_struct(%s): unknown field(s) %s (valid: %s)" % (
                name, sorted(unknown), sorted(valid_fields)))

    out = b""
    for field, ctype, count in meta["fields"]:
        if field == "header" and header:
            out += bytes([MSG_VERSION, 0]) + struct.pack("<qq", 0, 0)
            continue
        if ctype.startswith("Ui") and ctype in structs and count == 1:
            out += pack_struct(ctype, values.get(field), header=False, strict=strict,
                               clamp_bounds=clamp_bounds)
            continue
        fmt = PRIM.get(ctype)
        if fmt is None:
            raise KeyError("pack_struct(%s): unsupported type %s" % (name, ctype))
        if count < 0:
            raw = values.get(field, b"")
            if isinstance(raw, str):
                raw = raw.encode("utf-8")
            out += raw
            continue
        if count == 1:
            value = values.get(field, b"\x00" if fmt == "<c" else 0)
            coerced = _coerce_prim(fmt, value)
            if clamp_bounds and ctype in PRIM_BOUNDS and isinstance(coerced, int):
                lo, hi = PRIM_BOUNDS[ctype]
                coerced = max(lo, min(hi, coerced))
            out += struct.pack(fmt, coerced)
            continue
        seq = values.get(field, None)
        if seq is None:
            out += b"\x00" * (count * struct.calcsize(fmt))
        elif isinstance(seq, str):
            raw = seq.encode("utf-8")
            size = count * struct.calcsize(fmt)
            out += raw[:size].ljust(size, b"\x00")
        else:
            vals = list(seq)[:count]
            if len(vals) < count:
                vals.extend([0] * (count - len(vals)))
            for item in vals:
                coerced = _coerce_prim(fmt, item)
                if clamp_bounds and ctype in PRIM_BOUNDS and isinstance(coerced, int):
                    lo, hi = PRIM_BOUNDS[ctype]
                    coerced = max(lo, min(hi, coerced))
                out += struct.pack(fmt, coerced)
    return out + (tail or b"")


def unpack_struct(name: str, buf: bytes, offset: int = 0, has_header: bool = False):
    structs = _structs()
    meta = structs.get(name)
    if meta is None:
        raise KeyError("unknown struct %s" % name)

    out: dict[str, Any] = {}
    pos = offset
    for field, ctype, count in meta["fields"]:
        if field == "header":
            if has_header:
                if pos + IPC_HEADER_BYTES > len(buf):
                    raise ValueError("unpack_struct(%s): short header" % name)
                pos += IPC_HEADER_BYTES
            continue
        if ctype.startswith("Ui") and ctype in structs and count == 1:
            sub, pos = unpack_struct(ctype, buf, pos, has_header=False)
            out[field] = sub
            continue
        fmt = PRIM.get(ctype)
        if fmt is None:
            raise KeyError("unpack_struct(%s): unsupported type %s" % (name, ctype))
        elem_size = struct.calcsize(fmt)
        if count < 0:
            out[field] = buf[pos:]
            pos = len(buf)
            continue
        if count == 1:
            if pos + elem_size > len(buf):
                raise ValueError("unpack_struct(%s.%s): truncated at %d/%d" % (name, field, pos, len(buf)))
            val = struct.unpack_from(fmt, buf, pos)[0]
            pos += elem_size
            if isinstance(val, float):
                val = round(val, 4)
            out[field] = val
            continue
        total_bytes = count * elem_size
        if pos + total_bytes > len(buf):
            raise ValueError("unpack_struct(%s.%s[%d]): truncated" % (name, field, count))
        if fmt == "<c":
            raw = buf[pos:pos + total_bytes]
            out[field] = raw.split(b"\x00", 1)[0].decode("utf-8", "replace")
        else:
            out[field] = [struct.unpack_from(fmt, buf, pos + i * elem_size)[0] for i in range(count)]
        pos += total_bytes
    return out, pos


def decode_tx_request(msg_type: int, mtext: bytes) -> dict[str, Any]:
    if len(mtext) < 4 + IPC_HEADER_BYTES:
        raise ProtocolError("short tx mtext (%d bytes)" % len(mtext))
    data_len = struct.unpack_from("<i", mtext, 0)[0]
    ver = mtext[4]
    concrete = mtext[5]
    ts_sec, ts_usec = struct.unpack_from("<qq", mtext, 6)
    payload = mtext[4 + IPC_HEADER_BYTES:]

    msg_name = msg_name_by_id(msg_type)
    meta = req_meta_by_msg(msg_type)
    info: dict[str, Any] = {
        "msg_type": msg_type,
        "msg_name": msg_name,
        "snake": meta["snake"] if meta else "unknown",
        "pascal": meta["pascal"] if meta else "Unknown",
        "kind": meta["kind"] if meta else "unknown",
        "payload_struct": meta.get("payload", "") if meta else "",
        "data_len": data_len,
        "version": ver,
        "concrete_type": concrete,
        "ts_sec": ts_sec,
        "ts_usec": ts_usec,
        "fields": {},
        "raw_payload": payload,
        "hex": format_hex(mtext),
        "valid_len": (data_len == len(mtext) - 4),
    }
    if not meta:
        return info

    kind = meta["kind"]
    if kind == "EMPTY":
        info["valid_len"] = info["valid_len"] and (len(payload) == 0)
    elif kind == "VAR":
        if len(payload) >= 1:
            fn_len = payload[0]
            raw_name = payload[1:1 + fn_len]
            info["fields"] = {
                "fileNameLength": fn_len,
                "fileName": raw_name.split(b"\x00", 1)[0].decode("utf-8", "replace"),
            }
            info["valid_len"] = info["valid_len"] and (len(payload) == 1 + fn_len)
        else:
            info["valid_len"] = False
    elif meta.get("payload"):
        try:
            fields, end_pos = unpack_struct(meta["payload"], payload, 0, has_header=False)
            info["fields"] = fields
            info["valid_len"] = info["valid_len"] and (end_pos == len(payload))
        except Exception as exc:
            info["decode_error"] = str(exc)
            info["valid_len"] = False
    return info


# ---------------------------------------------------------------------------
# Sensitive-field redaction (prevents WiFi plaintext passwords entering logs)
# ---------------------------------------------------------------------------
def redact_fields(msg_or_struct: str, fields: Any) -> Any:
    if not isinstance(fields, dict):
        return fields
    sensitive = set(registry_data.SENSITIVE_FIELDS.get(msg_or_struct, ()))
    out: dict[str, Any] = {}
    for k, v in fields.items():
        if k in sensitive or k in ("password", "wifi_password"):
            s = "" if v is None else str(v)
            out[k] = "[REDACTED · %dB]" % len(s.encode("utf-8"))
        elif isinstance(v, dict):
            out[k] = redact_fields(msg_or_struct, v)
        else:
            out[k] = v
    return out


def safe_hex_for_log(msg_or_struct: str, data: bytes, limit: int = 96) -> str:
    if msg_or_struct in registry_data.SENSITIVE_FIELDS:
        return "[HEX REDACTED · %dB sensitive payload]" % len(data or b"")
    return format_hex(data, limit=limit)


# ---------------------------------------------------------------------------
# Variable-length encoders matching ui/ipc/codec/validator.c
# ---------------------------------------------------------------------------
def _truncate_utf8_cstr(text: str, max_content_bytes: int) -> bytes:
    raw = (text or "").encode("utf-8")
    if len(raw) > max_content_bytes:
        raw = raw[:max_content_bytes]
        while raw and (raw[-1] & 0xC0) == 0x80:
            raw = raw[:-1]
    return raw + b"\x00"


def encode_notify_resource_paths(album: str, thumbnail: str, reticle: str, translate: str):
    msg_id = find_msg("MSG_4_NOTIFY_RESOURCE_PATH_INFO", exact=True)
    return msg_id, ipc_frame(msg_id, b"", [album, thumbnail, reticle, translate])


def encode_notify_reticle_update(entries):
    msg_id = find_msg("MSG_4_NOTIFY_RETICLE_INFO_UPDATING", exact=True)
    items = list(entries or ())[:3]
    buf = bytearray(struct.pack("<b", len(items)))
    for it in items:
        raw_name = _truncate_utf8_cstr(it.get("name", ""), 64)
        entry = struct.pack(
            "<bHHhhhhHHB",
            int(it.get("state", 0)),
            int(it.get("width", 0)) & 0xFFFF,
            int(it.get("height", 0)) & 0xFFFF,
            int(it.get("displayX", 0)),
            int(it.get("displayY", 0)),
            int(it.get("cuttingX", 0)),
            int(it.get("cuttingY", 0)),
            int(it.get("cuttingWidth", 0)) & 0xFFFF,
            int(it.get("cuttingHeight", 0)) & 0xFFFF,
            len(raw_name),
        ) + raw_name
        if IPC_HEADER_BYTES + len(buf) + len(entry) > MAX_DATA_LENGTH:
            break
        buf.extend(entry)
    return msg_id, ipc_frame(msg_id, bytes(buf))


def encode_rsp_version(result: int, version_str: str):
    msg_id = find_msg("MSG_4_REQ_RES_GET_VERSION_INFO", exact=True)
    return msg_id, ipc_frame(msg_id, struct.pack("<B", result & 0xFF), [version_str])


def encode_rsp_wifi(result: int, ssid: str, password: str, video_url: str):
    msg_id = find_msg("MSG_4_REQ_RES_GET_WIFI_INFO", exact=True)
    return msg_id, ipc_frame(msg_id, struct.pack("<B", result & 0xFF), [ssid, password, video_url])


def encode_rsp_media_list(result: int, total_count: int, items):
    msg_id = find_msg("MSG_4_REQ_RES_GET_MEDIA_FILE_LIST", exact=True)
    page_items = list(items)[:12]
    buf = bytearray(struct.pack("<BIB", result & 0xFF, total_count & 0xFFFFFFFF, len(page_items)))
    for it in page_items:
        raw_name = _truncate_utf8_cstr(it.get("name", ""), 32)
        entry = struct.pack(
            "<BqiIB",
            int(it.get("type", 1)) & 0xFF,
            int(it.get("size", 0)),
            int(it.get("duration", 0)),
            int(it.get("createTime", 0)) & 0xFFFFFFFF,
            len(raw_name),
        ) + raw_name
        if IPC_HEADER_BYTES + len(buf) + len(entry) > MAX_DATA_LENGTH:
            break
        buf.extend(entry)
    return msg_id, ipc_frame(msg_id, bytes(buf))


def format_hex(data: bytes, limit: int = 96) -> str:
    if not data:
        return ""
    part = data[:limit]
    text = " ".join("%02X" % b for b in part)
    if len(data) > limit:
        text += " ... (+%dB)" % (len(data) - limit)
    return text

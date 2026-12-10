#!/usr/bin/env python3
"""Generate single-source 9341 IPC protocol registry from C headers.

Parsed sources (read-only single source of truth):
  ui/ipc/protocol/protocol.h                 -> MSG + ordered notify/req enums
  ui/ipc/protocol/wire_*.h                   -> STRUCTS (name, source, fields)
  ui/ipc/protocol/protocol_static_asserts.h  -> STRUCT_SIZES (compile-time sizeof)
  ui/ipc/client/request_list.h               -> REQUESTS (95 outbound requests)

Output: tools/unified_host/core/registry_data.py
Usage:
  python tools/gen_wire_tables.py [--check]
"""
from __future__ import annotations

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]  # UICode/
OUT = ROOT / "tools" / "unified_host" / "core" / "registry_data.py"

PROTOCOL = ROOT / "ui" / "ipc" / "protocol" / "protocol.h"
WIRE_FILES = [
    ROOT / "ui" / "ipc" / "protocol" / "wire_notifications.h",
    ROOT / "ui" / "ipc" / "protocol" / "wire_requests.h",
    ROOT / "ui" / "ipc" / "protocol" / "wire_responses.h",
]
STATIC_ASSERTS = ROOT / "ui" / "ipc" / "protocol" / "protocol_static_asserts.h"
REQUEST_LIST = ROOT / "ui" / "ipc" / "client" / "request_list.h"

DEFINE_RE = re.compile(r"^\s*#define\s+([A-Za-z_][A-Za-z0-9_]*)\s+(\d+)[uUlL]*\b", re.M)
ENUM_RE = re.compile(
    r"^\s*(MSG_4_[A-Z0-9_]+)\s*(?:=\s*(0[xX][0-9a-fA-F]+|\d+|[A-Za-z_][A-Za-z0-9_]*))?\s*,?",
    re.M,
)
STRUCT_RE = re.compile(r"typedef\s+struct\s*\{(.*?)\}\s*([A-Za-z_][A-Za-z0-9_]*)\s*;", re.S)
FIELD_RE = re.compile(
    r"^\s*([A-Za-z_][A-Za-z0-9_]*)\s+([A-Za-z_][A-Za-z0-9_]*)\s*"
    r"(?:\[\s*([A-Za-z0-9_]*)\s*\])?\s*(?:/\*(.*?)\*/)?\s*;",
    re.M | re.S,
)
REQ_RE = re.compile(r"^UI_REQ(_EMPTY|_VAR)?\(([^)]*)\)", re.M)
ASSERT_RE = re.compile(r"UI_IPC_STATIC_ASSERT\(sizeof\(([A-Za-z0-9_]+)\)\s*==\s*(\d+)")

SENSITIVE_FIELDS = {
    "MSG_4_REQ_RES_GET_WIFI_INFO": ("password",),
    "UiResponseGetWifiInfo": ("password",),
    "wifi_password": ("password",),
}

RATE_LIMITED_LOG_MSGS = (
    "MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO",
    "MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO",
    "MSG_4_NOTIFY_COMPASS_DATA",
    "MSG_4_NOTIFY_GNSS_DATA",
    "MSG_4_NOTIFY_RANGE_DATA",
    "MSG_4_NOTIFY_RANGE_COUNT_DOWN",
    "MSG_4_NOTIFY_PANTILT_HORIZONTAL_ANGLE",
    "MSG_4_NOTIFY_PANTILT_VERTICAL_ANGLE",
    "MSG_4_NOTIFY_RECORD_STATUS",
)

FIELD_HINTS = {
    "batteryPercent": {"min": 0, "max": 255, "ui_clamp_max": 100, "unit": "%"},
    "sdPercent": {"min": 0, "max": 100, "unit": "%"},
    "externalPower": {"min": 0, "max": 1},
    "language": {"min": 0, "max": 255},
    "langType": {"min": 0, "max": 255},
    "declination": {"min": -180.0, "max": 180.0, "unit": "deg"},
    "magneticDeclination": {"min": -180.0, "max": 180.0, "unit": "deg"},
    "yaw": {"min": 0.0, "max": 360.0, "unit": "deg"},
    "pitch": {"min": -90.0, "max": 90.0, "unit": "deg"},
    "roll": {"min": -180.0, "max": 180.0, "unit": "deg"},
    "requestCount": {"min": 1, "max": 12},
}


def parse_defines(text: str) -> dict[str, int]:
    return {m.group(1): int(m.group(2), 10) for m in DEFINE_RE.finditer(text)}


def parse_enum(text: str) -> dict[str, int]:
    values: dict[str, int] = {}
    current = None
    for m in ENUM_RE.finditer(text):
        name, explicit = m.group(1), m.group(2)
        if explicit is not None:
            current = values[explicit] if explicit in values else int(explicit, 0)
        elif current is None:
            current = 0
        else:
            current += 1
        values[name] = current
    return values


def parse_structs(text: str, source: str, defines: dict[str, int] | None = None) -> dict[str, dict]:
    defines = defines or {}
    structs: dict[str, dict] = {}
    for sm in STRUCT_RE.finditer(text):
        body, name = sm.group(1), sm.group(2)
        fields = []
        for fm in FIELD_RE.finditer(body):
            ctype, field, count = fm.group(1), fm.group(2), fm.group(3)
            if field in ("header",):
                fields.append((field, ctype, 1))
            elif count is None:
                fields.append((field, ctype, 1))
            elif count == "":
                fields.append((field, ctype, -1))
            elif count in defines:
                fields.append((field, ctype, defines[count]))
            else:
                fields.append((field, ctype, int(count)))
        if fields:
            structs[name] = {"source": source, "fields": fields}
    return structs


def parse_static_asserts(text: str) -> dict[str, int]:
    return {m.group(1): int(m.group(2), 10) for m in ASSERT_RE.finditer(text)}


def parse_requests(text: str) -> list[dict]:
    reqs = []
    for m in REQ_RE.finditer(text):
        kind = (m.group(1) or "").strip("_") or "fixed"
        args = [a.strip() for a in m.group(2).split(",")]
        if kind == "fixed":
            snake, pascal, msg, flags, payload = args[:5]
        else:
            snake, pascal, msg = args[:3]
            flags, payload = "0", ""
        reqs.append({
            "kind": kind,
            "snake": snake,
            "pascal": pascal,
            "msg": msg,
            "flags": int(flags, 0) if flags.startswith("0x") or flags.isdigit() else flags,
            "payload": payload,
        })
    return reqs


def build_mappings(msg: dict[str, int], notif_structs: dict[str, dict], rsp_structs: dict[str, dict]):
    notify_msgs = [
        name for name in msg
        if name.startswith("MSG_4_NOTIFY_") and not name.endswith(("_INIT", "_OFFSET", "_BUTT"))
    ]
    notify_struct_names = [s for s in notif_structs if s.startswith("UiNotification")]
    if len(notify_msgs) != len(notify_struct_names):
        raise RuntimeError(
            "notify enum/struct mismatch: %d vs %d" % (len(notify_msgs), len(notify_struct_names))
        )
    notify_struct_to_msg = {
        sname: mname for sname, mname in zip(notify_struct_names, notify_msgs)
    }

    req_msgs = [
        name for name in msg
        if name.startswith("MSG_4_REQ_RES_") and not name.endswith(("_INIT", "_OFFSET", "_BUTT"))
    ]
    rsp_struct_names = [s for s in rsp_structs if s.startswith("UiResponse")]
    if len(req_msgs) != len(rsp_struct_names):
        raise RuntimeError(
            "req_res enum/struct mismatch: %d vs %d" % (len(req_msgs), len(rsp_struct_names))
        )
    req_to_rsp_struct = {
        mname: sname for mname, sname in zip(req_msgs, rsp_struct_names)
    }
    return notify_struct_to_msg, req_to_rsp_struct


def render(msg, structs, struct_sizes, reqs, notify_struct_to_msg, req_to_rsp_struct) -> str:
    lines = [
        '"""Single-source 9341 IPC protocol registry generated by tools/gen_wire_tables.py.',
        "",
        "Do NOT edit manually. Re-run: python tools/gen_wire_tables.py",
        '"""',
        "",
        "MSG = {",
    ]
    for name, value in msg.items():
        lines.append(f'    "{name}": {value:#010x},')
    lines.append("}")
    lines.append("")
    lines.append("STRUCT_SIZES = {")
    for sname, size in sorted(struct_sizes.items()):
        lines.append(f'    "{sname}": {size},')
    lines.append("}")
    lines.append("")
    lines.append("STRUCTS = {")
    for sname, meta in structs.items():
        lines.append(f'    "{sname}": {{')
        lines.append(f'        "source": "{meta["source"]}",')
        if sname in struct_sizes:
            lines.append(f'        "size": {struct_sizes[sname]},')
        lines.append('        "fields": [')
        for fname, ctype, count in meta["fields"]:
            lines.append(f'            ("{fname}", "{ctype}", {count}),')
        lines.append("        ],")
        lines.append("    },")
    lines.append("}")
    lines.append("")
    lines.append("REQUESTS = [")
    for r in reqs:
        lines.append("    {" + ", ".join([
            f'"kind": "{r["kind"]}"',
            f'"snake": "{r["snake"]}"',
            f'"pascal": "{r["pascal"]}"',
            f'"msg": "{r["msg"]}"',
            f'"flags": {r["flags"]!r}',
            f'"payload": "{r["payload"]}"',
        ]) + "},")
    lines.append("]")
    lines.append("")
    lines.append("NOTIFY_STRUCT_TO_MSG = {")
    for sname, mname in notify_struct_to_msg.items():
        lines.append(f'    "{sname}": "{mname}",')
    lines.append("}")
    lines.append("")
    lines.append("MSG_TO_NOTIFY_STRUCT = {")
    for sname, mname in notify_struct_to_msg.items():
        lines.append(f'    "{mname}": "{sname}",')
    lines.append("}")
    lines.append("")
    lines.append("REQ_TO_RESPONSE_STRUCT = {")
    for mname, sname in req_to_rsp_struct.items():
        lines.append(f'    "{mname}": "{sname}",')
    lines.append("}")
    lines.append("")
    lines.append(f"SENSITIVE_FIELDS = {SENSITIVE_FIELDS!r}")
    lines.append(f"RATE_LIMITED_LOG_MSGS = {RATE_LIMITED_LOG_MSGS!r}")
    lines.append(f"FIELD_HINTS = {FIELD_HINTS!r}")
    lines.append("")
    return "\n".join(lines)


def generate_text() -> tuple[str, dict]:
    proto_text = PROTOCOL.read_text(encoding="utf-8", errors="replace")
    defines = parse_defines(proto_text)
    msg = parse_enum(proto_text)
    notif_structs = parse_structs(WIRE_FILES[0].read_text(encoding="utf-8", errors="replace"), WIRE_FILES[0].name, defines)
    req_structs = parse_structs(WIRE_FILES[1].read_text(encoding="utf-8", errors="replace"), WIRE_FILES[1].name, defines)
    rsp_structs = parse_structs(WIRE_FILES[2].read_text(encoding="utf-8", errors="replace"), WIRE_FILES[2].name, defines)
    structs = {}
    structs.update(notif_structs)
    structs.update(req_structs)
    structs.update(rsp_structs)
    struct_sizes = parse_static_asserts(STATIC_ASSERTS.read_text(encoding="utf-8", errors="replace"))
    reqs = parse_requests(REQUEST_LIST.read_text(encoding="utf-8", errors="replace"))
    if not msg or not structs or not reqs:
        raise RuntimeError(f"parsed empty registry: msg={len(msg)} structs={len(structs)} reqs={len(reqs)}")
    notify_struct_to_msg, req_to_rsp_struct = build_mappings(msg, notif_structs, rsp_structs)
    text = render(msg, structs, struct_sizes, reqs, notify_struct_to_msg, req_to_rsp_struct)
    stats = {
        "msg": len(msg),
        "structs": len(structs),
        "reqs": len(reqs),
        "notifs": len(notify_struct_to_msg),
        "rsps": len(req_to_rsp_struct),
    }
    return text, stats


def main(argv=None) -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true", help="Verify generated registry matches C headers without writing")
    ns = ap.parse_args(argv)

    try:
        text, stats = generate_text()
    except Exception as exc:
        print(f"[FAIL] codegen error: {exc}")
        return 1

    if ns.check:
        current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if current != text:
            print(f"[FAIL] {OUT.relative_to(ROOT)} is stale; run: python tools/gen_wire_tables.py")
            return 1
        print(
            "[PASS] registry_data.py matches C headers "
            f"(msg {stats['msg']} / struct {stats['structs']} / notif {stats['notifs']} / req {stats['reqs']} / rsp {stats['rsps']})"
        )
        return 0

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(text, encoding="utf-8")
    print(
        f"[OK] {OUT.relative_to(ROOT)}: "
        f"msg {stats['msg']}, struct {stats['structs']}, notif {stats['notifs']}, req {stats['reqs']}, rsp {stats['rsps']}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())

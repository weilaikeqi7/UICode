#!/usr/bin/env python3
"""从 C 头文件机械生成 rg26c 主机侧线格式表（禁止手写消息号）。

解析源（单一真源，全部只读）：
  ui/ipc/protocol/protocol.h             -> MSG: 名字 -> 数值（枚举，含隐式递增）
  ui/ipc/protocol/wire_*.h               -> STRUCTS: 结构体 -> 字段 [(name, ctype, count)]
  ui/ipc/client/request_list.h           -> REQUESTS: 93 条出站请求

输出：tools/unified_host/product_hosts/rg26c_host/wire_tables.py
用法：python3 tools/gen_wire_tables.py [--check]
      --check 只比对不落盘，供 run.py 做"表已过期"判定。
"""
import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]          # UICode/
OUT = ROOT / "tools" / "unified_host" / "product_hosts" / "rg26c_host" / "wire_tables.py"

PROTOCOL = ROOT / "ui" / "ipc" / "protocol" / "protocol.h"
WIRE_FILES = [
    ROOT / "ui" / "ipc" / "protocol" / "wire_notifications.h",
    ROOT / "ui" / "ipc" / "protocol" / "wire_requests.h",
    ROOT / "ui" / "ipc" / "protocol" / "wire_responses.h",
]
REQUEST_LIST = ROOT / "ui" / "ipc" / "client" / "request_list.h"

DEFINE_RE = re.compile(r"^\s*#define\s+([A-Za-z_][A-Za-z0-9_]*)\s+(\d+)[uUlL]*\b", re.M)
ENUM_RE = re.compile(
    r"^\s*(MSG_4_[A-Z0-9_]+)\s*(?:=\s*(0[xX][0-9a-fA-F]+|\d+|[A-Za-z_][A-Za-z0-9_]*))?\s*,?",
    re.M,
)
STRUCT_RE = re.compile(r"typedef\s+struct\s*\{(.*?)\}\s*([A-Za-z_][A-Za-z0-9_]*)\s*;", re.S)
FIELD_RE = re.compile(
    r"^\s*([A-Za-z_][A-Za-z0-9_]*)\s+([A-Za-z_][A-Za-z0-9_]*)\s*"
    r"(?:\[\s*([A-Za-z0-9_]*)\s*\])?\s*(?:/\*.*?\*/)?\s*;",
    re.M,
)
REQ_RE = re.compile(r"^UI_REQ(_EMPTY|_VAR)?\(([^)]*)\)", re.M)


def parse_defines(text):
    return {m.group(1): int(m.group(2), 10) for m in DEFINE_RE.finditer(text)}


def parse_enum(text):
    """枚举成员顺序推进，显式值（字面量或已有符号别名）覆盖。"""
    values = {}
    current = None
    for m in ENUM_RE.finditer(text):
        name, explicit = m.group(1), m.group(2)
        if explicit is not None:
            if explicit in values:
                current = values[explicit]
            else:
                current = int(explicit, 0)
        elif current is None:
            current = 0
        else:
            current += 1
        values[name] = current
    return values


def parse_structs(text, source, defines=None):
    defines = defines or {}
    structs = {}
    for sm in STRUCT_RE.finditer(text):
        body, name = sm.group(1), sm.group(2)
        fields = []
        for fm in FIELD_RE.finditer(body):
            ctype, field, count = fm.group(1), fm.group(2), fm.group(3)
            if field in ("header",):
                fields.append((field, ctype, 1))
                continue
            if count is None:
                fields.append((field, ctype, 1))
            elif count == "":
                fields.append((field, ctype, -1))       # 柔性数组
            elif count in defines:
                fields.append((field, ctype, defines[count]))
            else:
                fields.append((field, ctype, int(count)))
        if fields:
            structs[name] = {"source": source, "fields": fields}
    return structs


def parse_requests(text):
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
            "kind": kind, "snake": snake, "pascal": pascal, "msg": msg,
            "flags": int(flags, 0) if flags.startswith("0x") or flags.isdigit() else flags,
            "payload": payload,
        })
    return reqs


def render(msg, structs, reqs):
    lines = [
        '"""rg26c 主机侧线格式表 —— 由 tools/gen_wire_tables.py 生成，禁止手改。',
        "",
        "来源：ui/ipc/protocol/protocol.h、ui/ipc/protocol/wire_*.h、",
        "      ui/ipc/client/request_list.h",
        '"""',
        "",
        "MSG = {",
    ]
    for name, value in msg.items():
        lines.append(f'    "{name}": {value:#010x},')
    lines.append("}")
    lines.append("")
    lines.append("STRUCTS = {")
    for sname, meta in structs.items():
        lines.append(f'    "{sname}": {{')
        lines.append(f'        "source": "{meta["source"]}",')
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
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true", help="只比对，不写盘")
    ns = ap.parse_args()

    proto_text = PROTOCOL.read_text(encoding="utf-8", errors="replace")
    defines = parse_defines(proto_text)
    msg = parse_enum(proto_text)
    structs = {}
    for path in WIRE_FILES:
        structs.update(parse_structs(path.read_text(encoding="utf-8", errors="replace"), path.name, defines))
    reqs = parse_requests(REQUEST_LIST.read_text(encoding="utf-8", errors="replace"))

    if not msg or not structs or not reqs:
        print(f"[FAIL] parsed nothing msg={len(msg)} structs={len(structs)} reqs={len(reqs)}")
        return 1

    text = render(msg, structs, reqs)
    if ns.check:
        current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if current != text:
            print("[FAIL] wire_tables.py is stale, run python3 tools/gen_wire_tables.py")
            return 1
        print(f"[PASS] wire_tables.py matches headers (msg {len(msg)} / struct {len(structs)} / req {len(reqs)})")
        return 0

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(text, encoding="utf-8")
    print(f"[OK] {OUT.relative_to(ROOT)}: msg {len(msg)}, struct {len(structs)}, req {len(reqs)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

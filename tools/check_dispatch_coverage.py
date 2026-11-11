"""校验 rg26c_message_migrated() 里的类型是否都能被共享层真正分发。

protocol.h 的枚举是隐式递增的（`X = OFFSET, Y, Z, BUTT`），需要按顺序求值。
对每个「已让位给共享层」的报文类型：
  1. 求它的数值，定位所属区间；
  2. 找到该区间的 handler 表；
  3. 计算表内下标，检查越界 / NULL。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
PROTO = ROOT / "ui/ipc/protocol/protocol.h"
INTEROP = ROOT / "ui/product/rg26c/ipc/interop.c"
DISPATCH_FILES = [
    ROOT / "ui/ipc/dispatch/notification_dispatch.c",
    ROOT / "ui/ipc/dispatch/response_dispatch.c",
]


def eval_enums():
    text = PROTO.read_text(encoding="utf-8", errors="replace")
    body = re.search(r"typedef\s+enum\s*\{", text)
    if not body:
        return {}
    i = body.end()
    depth = 1
    start = i
    while i < len(text) and depth > 0:
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
        i += 1
    chunk = text[start:i - 1]
    chunk = re.sub(r"/\*.*?\*/", "", chunk, flags=re.S)
    chunk = re.sub(r"//[^\n]*", "", chunk)

    vals = {}
    cur = None
    for item in chunk.split(","):
        item = item.strip()
        if not item:
            continue
        if "=" in item:
            name, expr = item.split("=", 1)
            name = name.strip()
            expr = expr.strip()
            if expr in vals:
                cur = vals[expr]
            else:
                try:
                    cur = int(expr, 0)
                except ValueError:
                    cur = None
            if cur is not None:
                vals[name] = cur
        else:
            if cur is not None:
                cur += 1
                vals[item] = cur
    return vals


def macros():
    text = PROTO.read_text(encoding="utf-8", errors="replace")
    return {m.group(1): int(m.group(2), 0)
            for m in re.finditer(r"(?m)^#define\s+(MSG_4_[A-Z0-9_]+)\s+(0x[0-9A-Fa-f]+|\d+)", text)}


def tables():
    named = []
    for path in DISPATCH_FILES:
        text = path.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(
            r"[fg]_\w+\s*\[\s*(MSG_4_[A-Z0-9_]+)_BUTT\s*-\s*(MSG_4_[A-Z0-9_]+)_OFFSET\s*\]\s*=\s*\{([^}]*)\}",
            text, re.S
        ):
            entries = [e.strip() for e in m.group(3).split(",") if e.strip()]
            named.append((m.group(2), entries, path.name))
    return named


def main():
    vals = eval_enums()
    mac = macros()
    tabs = tables()
    print(f"枚举值解析: {len(vals)} 个；区间表: {len(tabs)} 个")

    interop = INTEROP.read_text(encoding="utf-8", errors="replace")
    migrated = sorted(set(re.findall(r"^\s*case\s+(MSG_4_[A-Z0-9_]+)\s*:", interop, re.M)))
    print(f"已让位类型: {len(migrated)}\n")

    problems, nocover = [], []
    for name in migrated:
        if name not in vals:
            problems.append((name, "枚举里找不到"))
            continue
        value = vals[name]
        hit = None
        for offset_name, entries, fname in tabs:
            # OFFSET / BUTT 是枚举成员，不是宏
            lo, hi = vals.get(offset_name + "_OFFSET"), vals.get(offset_name + "_BUTT")
            if lo is None or hi is None:
                continue
            if lo <= value < hi:
                hit = (offset_name, entries, fname, value - lo)
                break
        if hit is None:
            nocover.append(name)
            continue
        offset_name, entries, fname, idx = hit
        if idx >= len(entries):
            problems.append((name, f"{offset_name} 表仅 {len(entries)} 项，下标 {idx} 越界"))
        elif entries[idx].upper() == "NULL":
            problems.append((name, f"{offset_name}[{idx}] 为 NULL"))

    print(f"区间表覆盖不到: {len(nocover)}")
    for n in nocover:
        print(f"  {n}")
    print(f"\n无法分发: {len(problems)}")
    for n, why in problems:
        print(f"  {n}: {why}")
    if not problems and not nocover:
        print("\n全部可被共享层分发。")
    return 0


if __name__ == "__main__":
    sys.exit(main())

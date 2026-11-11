"""量化接收侧迁移缺口：

对每条 RG26C 处理的通知报文，找出共享层对应的 handler 函数，
判断它是否 emit 了 ui_ipc_product_port 事件。
  emit  -> 可以直接迁移到适配器
  不 emit -> 共享层只更新了 g_app，迁移前必须给共享层补一个产品事件
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
RG_RECV = ROOT / "ui/product/rg26c/ipc/recv.c"
DISPATCH = ROOT / "ui/ipc/dispatch/notification_dispatch.c"
IPC = ROOT / "ui/ipc"


def rg_notify_cases():
    text = RG_RECV.read_text(encoding="utf-8", errors="replace")
    return re.findall(r"case\s+(MSG_4_NOTIFY_[A-Z0-9_]+)\s*:", text)


def dispatch_map():
    """MSG_4_NOTIFY_* -> handler 函数名（按 dispatch 表里的顺序推算）。"""
    text = DISPATCH.read_text(encoding="utf-8", errors="replace")
    # 每个区间数组：名称 + 元素列表
    arrays = {}
    for m in re.finditer(r"static\s+const\s+UiIpcNotificationHandler\s+(f_\w+)\s*\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S):
        arrays[m.group(1)] = [x.strip() for x in m.group(2).split(",") if x.strip()]

    ranges = []
    for m in re.finditer(r"\{\s*(MSG_4_NOTIFY_\w+)\s*,\s*(MSG_4_NOTIFY_\w+)\s*,\s*(f_\w+)\s*\}", text):
        ranges.append((m.group(1), m.group(2), m.group(3)))

    # 枚举值
    proto = (IPC / "protocol/protocol.h").read_text(encoding="utf-8", errors="replace")
    proto = re.sub(r"/\*.*?\*/", "", proto, flags=re.S)
    proto = re.sub(r"//[^\n]*", "", proto)
    blocks = re.findall(r"typedef\s+enum\s*\{(.*?)\}", proto, re.S)
    body = max(blocks, key=len)
    values, nxt = {}, 0
    for item in body.split(","):
        item = item.strip().replace("\n", " ")
        if not item:
            continue
        m = re.match(r"([A-Za-z_]\w*)\s*(?:=\s*(.+))?$", item)
        if not m:
            continue
        name, expr = m.group(1), m.group(2)
        if expr is not None:
            try:
                val = int(expr.strip(), 0)
            except ValueError:
                val = values.get(expr.strip(), nxt)
        else:
            val = nxt
        values[name] = val
        nxt = val + 1

    out = {}
    for start, butt, fname in ranges:
        if start not in values or butt not in values or fname not in arrays:
            continue
        base = values[start]
        for i, handler in enumerate(arrays[fname]):
            out[base + i] = handler
    return out, values


def handler_emits(handler: str):
    for c in IPC.rglob("*.c"):
        text = c.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r"ROE_S32\s+" + re.escape(handler) + r"\s*\([^)]*\)\s*\{", text):
            start = m.end() - 1
            depth, i = 0, start
            while i < len(text):
                if text[i] == "{":
                    depth += 1
                elif text[i] == "}":
                    depth -= 1
                    if depth == 0:
                        break
                i += 1
            body = text[start:i + 1]
            ev = re.search(r"ui_ipc_product_port_emit\(\s*(UI_IPC_PRODUCT_EVENT_\w+)", body)
            return (ev.group(1) if ev else None)
    return "?"


def main():
    dmap, values = dispatch_map()
    cases = rg_notify_cases()

    ok, need = [], []
    for msg in cases:
        val = values.get(msg)
        handler = dmap.get(val) if val is not None else None
        if handler is None:
            need.append((msg, "-", "共享层无 handler"))
            continue
        ev = handler_emits(handler)
        if ev and ev != "?":
            ok.append((msg, handler, ev))
        elif ev == "?":
            need.append((msg, handler, "handler 未找到"))
        else:
            need.append((msg, handler, "只更新 g_app，未发事件"))

    print(f"RG26C 通知条数: {len(cases)}")
    print(f"  可直接迁（共享层已发事件）: {len(ok)}")
    print(f"  需先给共享层补事件       : {len(need)}\n")

    print("=== 可直接迁移 ===")
    for msg, h, ev in ok:
        print(f"  {msg:48} {ev}")

    print("\n=== 需先补产品事件 ===")
    for msg, h, why in need:
        print(f"  {msg:48} {h:44} {why}")


if __name__ == "__main__":
    sys.exit(main())

"""生成 RG26C 迁移映射表：共享事件/载荷 -> RG26C 现有 setter。

输出三段：
  1. 共享层每个 ui_ipc_product_port_emit 的事件与载荷类型
  2. RG26C msgNotify.h 里的 set_xxx 签名
  3. 共享层某个 handler 处理哪个 MSG_4_*（用于和 recv.c 对照）
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
SHARED = ROOT / "ui/ipc"
RG_NOTIFY_H = ROOT / "ui/product/rg26c/business/app/msgNotify.h"


def collect_emits():
    """事件 -> 载荷类型。载荷有两种写法：
       直接强转: (const T *)msgData
       局部变量: T * data = (T *)msgData;  ... emit(EVENT, data)
    """
    out = {}
    for c in SHARED.rglob("*.c"):
        text = c.read_text(encoding="utf-8", errors="replace")

        # 先建立「本文件里 变量名 -> 类型」的映射（局部变量声明）
        var_type = {}
        for m in re.finditer(r"\b(\w+)\s*\*\s*(\w+)\s*=\s*\(\s*(?:const\s+)?(\w+)\s*\*\s*\)\s*msgData", text):
            var_type[m.group(2)] = m.group(1)

        for m in re.finditer(
            r"ui_ipc_product_port_emit\(\s*(UI_IPC_PRODUCT_EVENT_[A-Z_]+)\s*,\s*([^;]*?)\)\s*;",
            text,
            re.S,
        ):
            ev, payload = m.group(1), " ".join(m.group(2).split())

            t = None
            mm = re.match(r"\(\s*(?:const\s+)?(\w+)\s*\*?\s*\)", payload)
            if mm:
                t = mm.group(1)
            elif payload in var_type:
                t = var_type[payload]
            elif payload == "NULL":
                t = None

            out.setdefault(ev, set())
            if t:
                out[ev].add(t)
    return out


def collect_rg_setters():
    text = RG_NOTIFY_H.read_text(encoding="utf-8", errors="replace")
    out = {}
    for m in re.finditer(r"void\s+(set_\w+)\s*\(([^)]*)\)\s*;", text):
        out[m.group(1)] = m.group(2).strip()
    return out


def main():
    emits = collect_emits()
    setters = collect_rg_setters()

    print(f"=== 共享层事件 {len(emits)} 个 ===")
    for ev in sorted(emits):
        types = ", ".join(sorted(emits[ev])) or "(无载荷)"
        print(f"  {ev:46} {types}")

    print(f"\n=== RG26C set_xxx 共 {len(setters)} 个 ===")
    for name in sorted(setters):
        print(f"  {name:36}({setters[name]})")


if __name__ == "__main__":
    sys.exit(main())

"""校验 RG26C 适配器里的每个产品事件，共享层是否真的会 emit。

适配器里加了 case 但共享层没有 emit，等于这条通路永远不触发（静默死路）；
这类错误编译期发现不了。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
ADAPTER = ROOT / "ui/product/rg26c/business/app/ui_ipc_adapter.c"
IPC = ROOT / "ui/ipc"
PORT_H = ROOT / "ui/ipc/product_port.h"


def main():
    port = PORT_H.read_text(encoding="utf-8", errors="replace")
    body = port[port.index("typedef enum"):]
    declared = re.findall(r"(UI_IPC_PRODUCT_EVENT_[A-Z0-9_]+)", body)

    emitted = set()
    for p in IPC.rglob("*.c"):
        text = p.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r"ui_ipc_product_port_emit\s*\(\s*(UI_IPC_PRODUCT_EVENT_[A-Z0-9_]+)", text):
            emitted.add(m.group(1))

    adapter = ADAPTER.read_text(encoding="utf-8", errors="replace")
    handled = set(re.findall(r"case\s+(UI_IPC_PRODUCT_EVENT_[A-Z0-9_]+)", adapter))

    print(f"枚举声明 {len(declared)} 个")
    print(f"共享层实际 emit {len(emitted)} 个")
    print(f"RG26C 适配器处理 {len(handled)} 个\n")

    print("=== 适配器处理了、但共享层从不 emit（死分支）===")
    dead = sorted(handled - emitted)
    for e in dead:
        print(f"  {e}")
    if not dead:
        print("  无")

    print("\n=== 共享层 emit 了、RG26C 不处理（由别的产品或默认分支忽略）===")
    unhandled = sorted(emitted - handled)
    for e in unhandled:
        print(f"  {e}")
    if not unhandled:
        print("  无")

    print("\n=== 声明了但既不发也不处理（未使用）===")
    unused = sorted(set(declared) - emitted - handled)
    for e in unused:
        print(f"  {e}")
    if not unused:
        print("  无")
    return 0


if __name__ == "__main__":
    sys.exit(main())

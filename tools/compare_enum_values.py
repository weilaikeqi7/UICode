"""按 C 枚举求值规则，比较共享层与 RG26C 副本的 MSG_4_* 数值是否完全一致。

规则：
  显式赋值 `A = 0x02000000` 取其值
  隐式 `B` 取前一项 + 1
  形如 `C = A` 取 A 的已求值结果
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
SHARED = ROOT / "ui/ipc/protocol/protocol.h"
RG = ROOT / "ui/product/rg26c/protocol/ipcMsgQue4UiTypeCommon.h"


def eval_enum(path: Path, label: str):
    text = path.read_text(encoding="utf-8", errors="replace")
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)

    # 找最大的 enum 块
    blocks = re.findall(r"typedef\s+enum\s*\{(.*?)\}", text, re.S)
    body = max(blocks, key=len) if blocks else ""

    values = {}
    nxt = 0
    for item in body.split(","):
        item = item.strip().replace("\n", " ")
        if not item:
            continue
        m = re.match(r"([A-Za-z_]\w*)\s*(?:=\s*(.+))?$", item)
        if not m:
            continue
        name, expr = m.group(1), m.group(2)
        if expr is not None:
            expr = expr.strip()
            try:
                val = int(expr, 0)
            except ValueError:
                val = values.get(expr)
                if val is None:
                    print(f"  [{label}] 无法求值: {name} = {expr}")
                    continue
        else:
            val = nxt
        values[name] = val
        nxt = val + 1
    return values


def main():
    sh = eval_enum(SHARED, "shared")
    rg = eval_enum(RG, "rg26c")

    common = set(sh) & set(rg)
    bad = [(n, rg[n], sh[n]) for n in common if rg[n] != sh[n]]
    only_rg = sorted(set(rg) - set(sh))
    only_sh = sorted(set(sh) - set(rg))

    print(f"共享层 {len(sh)} 项, RG26C {len(rg)} 项, 同名 {len(common)} 项\n")

    if bad:
        print(f"!!! 数值不一致 {len(bad)} 项（这是危险项，切换枚举会改变线上协议）")
        for n, a, b in bad[:40]:
            print(f"  {n:56} rg26c={a:#x}  shared={b:#x}")
    else:
        print("同名项数值全部一致 ✓")

    print(f"\nRG26C 独有 {len(only_rg)} 项:")
    for n in only_rg:
        print(f"  {n:56} = {rg[n]:#x}")
    print(f"\n共享层独有 {len(only_sh)} 项（RG26C 不用，无害）")


if __name__ == "__main__":
    sys.exit(main())

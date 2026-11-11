"""统计 RG26C 协议副本里的类型在业务代码中的引用量。

用途：评估「删掉 protocol/ 副本、改用共享 ui/ipc/protocol/*.h」的真实爆炸半径。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
RG = ROOT / "ui/product/rg26c"
PROTO = RG / "protocol"

def collect_types():
    types = set()
    for h in PROTO.glob("*.h"):
        text = h.read_text(encoding="utf-8", errors="replace")
        types.update(re.findall(r"}\s*(\w+)\s*;", text))          # } Name_t;
        types.update(re.findall(r"typedef\s+\w+\s+(\w+)\s*;", text))  # typedef X Y;
    return types

def count_usages(types):
    usage = {}
    for f in RG.rglob("*.c"):
        if PROTO in f.parents:
            continue
        text = f.read_text(encoding="utf-8", errors="replace")
        for t in types:
            n = len(re.findall(r"\b" + re.escape(t) + r"\b", text))
            if n:
                usage.setdefault(str(f.relative_to(RG)), {})[t] = n
    for f in RG.rglob("*.h"):
        if PROTO in f.parents:
            continue
        text = f.read_text(encoding="utf-8", errors="replace")
        for t in types:
            n = len(re.findall(r"\b" + re.escape(t) + r"\b", text))
            if n:
                usage.setdefault(str(f.relative_to(RG)), {})[t] = n
    return usage

def main():
    types = collect_types()
    usage = count_usages(types)

    total = sum(sum(v.values()) for v in usage.values())
    print(f"协议副本导出类型: {len(types)}   业务代码引用总次数: {total}\n")

    print("=== 按文件（降序）===")
    for f, m in sorted(usage.items(), key=lambda kv: -sum(kv[1].values())):
        print(f"  {f:52} {sum(m.values()):4} 次, {len(m):3} 种类型")

    used = set()
    for m in usage.values():
        used.update(m)
    print(f"\n业务代码实际用到的类型: {len(used)} / {len(types)}")
    print("\n=== 用到的类型（按引用次数）===")
    agg = {}
    for m in usage.values():
        for t, n in m.items():
            agg[t] = agg.get(t, 0) + n
    for t, n in sorted(agg.items(), key=lambda kv: -kv[1]):
        print(f"  {t:44} {n}")

if __name__ == "__main__":
    sys.exit(main())

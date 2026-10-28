"""逐行对比两个产品的生成代码，找出不符合 1.25 倍关系的改动。"""
import re, sys, glob, os

ZK = "ui/product/zk1756"
BS = "ui/product/bs7535"
K = 1.25

# 只检查位置/尺寸类调用
PAT = re.compile(
    r'(lv_obj_set_(?:x|y|width|height|style_pad_top|style_pad_bottom|style_pad_left|'
    r'style_pad_right|style_pad_row|style_pad_column|style_radius|style_border_width))'
    r'\(([^,]+),\s*(-?\d+)(.*)')

def collect(root):
    """收集所有 (文件, 行号, 函数, 对象, 值) """
    out = []
    for path in sorted(glob.glob(os.path.join(root, "generated", "**", "*.c"), recursive=True)):
        rel = os.path.relpath(path, root)
        for ln, line in enumerate(open(path, encoding="utf-8"), 1):
            m = PAT.search(line)
            if m:
                out.append((rel, ln, m.group(1), m.group(2).strip(), int(m.group(3))))
    return out

zk = collect(ZK)
bs = collect(BS)

print(f"zk1756 匹配 {len(zk)} 处 / bs7535 匹配 {len(bs)} 处")

# 按 (文件, 函数, 对象) 配对；同 key 多次出现按顺序
from collections import defaultdict
def index(items):
    d = defaultdict(list)
    for rel, ln, fn, obj, val in items:
        d[(rel, fn, obj)].append((ln, val))
    return d

zk_idx, bs_idx = index(zk), index(bs)

bad = []
missing = []
for key, zvals in zk_idx.items():
    bvals = bs_idx.get(key, [])
    if len(bvals) != len(zvals):
        missing.append((key, len(zvals), len(bvals)))
        continue
    for (zln, zv), (bln, bv) in zip(zvals, bvals):
        if zv == 0:
            if bv != 0:
                bad.append((key[0], zln, key[1], key[2], zv, bv, "零值被改"))
            continue
        if -10 <= zv < 0:
            if bv != zv:
                bad.append((key[0], zln, key[1], key[2], zv, bv, "小负偏移被改"))
            continue
        expect = int(zv * K + 0.5) if zv >= 0 else -int(-zv * K + 0.5)
        if bv != expect:
            bad.append((key[0], zln, key[1], key[2], zv, bv, f"应为 {expect}"))

print(f"\n=== 不符合 1.25 倍的位置/尺寸 ({len(bad)} 处) ===")
for rel, ln, fn, obj, zv, bv, why in bad:
    print(f"  {rel}:{ln}  {fn}({obj})  {zv} -> {bv}   {why}")

if missing:
    print(f"\n=== 结构不匹配 ({len(missing)} 组) ===")
    for key, zc, bc in missing[:10]:
        print(f"  {key[0]} {key[1]}({key[2]})  zk:{zc} bs:{bc}")

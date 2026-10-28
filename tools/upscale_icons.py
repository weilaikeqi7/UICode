"""
把 BS7535 图标按 1.25 倍放大。

策略按颜色复杂度分档：
  单色扁平  -> 只缩放 alpha 通道，颜色保持原值（避免色彩通道插值产生毛边）
  少色/多色 -> Lanczos + 轻度 USM 锐化（保住渐变的平滑）

1.25 是非整数倍，任何算法都无法做到像素级无损；
对扁平图标这种做法能得到最干净的边缘。
"""
from PIL import Image, ImageFilter
import glob, os, sys

SCALE = 1.25
SRC = sys.argv[1] if len(sys.argv) > 1 else "."
OUT = sys.argv[2] if len(sys.argv) > 2 else None

def target_size(w, h):
    return (max(1, int(w * SCALE + 0.5)), max(1, int(h * SCALE + 0.5)))

def dominant_color(im):
    px = list(im.getdata())
    op = [(r, g, b) for r, g, b, a in px if a > 200]
    if not op:
        return (255, 255, 255)
    return max(set(op), key=op.count)

def upscale(im):
    im = im.convert("RGBA")
    tgt = target_size(*im.size)

    px = list(im.getdata())
    opaque = [(r, g, b) for r, g, b, a in px if a > 200]
    ncolors = len(set(opaque))

    if ncolors <= 1:
        # 单色扁平：只缩放透明度，颜色保持纯色
        alpha = im.getchannel("A").resize(tgt, Image.LANCZOS)
        out = Image.new("RGBA", tgt, dominant_color(im) + (0,))
        out.putalpha(alpha)
        kind = "alpha-only"
    else:
        out = im.resize(tgt, Image.LANCZOS)
        # 8 色以内线条图锐化强一些，彩色渐变图弱一些
        pct = 85 if ncolors <= 8 else 45
        out = out.filter(ImageFilter.UnsharpMask(radius=0.8, percent=pct, threshold=2))
        kind = "lanczos+usm"
    return out, kind, ncolors

def main():
    files = sorted(glob.glob(os.path.join(SRC, "*.png")))
    stats = {}
    for f in files:
        im = Image.open(f)
        out, kind, n = upscale(im)
        dst = os.path.join(OUT, os.path.basename(f)) if OUT else f
        os.makedirs(os.path.dirname(dst) or ".", exist_ok=True)
        out.save(dst, "PNG", optimize=True)
        stats[kind] = stats.get(kind, 0) + 1
    print("处理完成:", len(files), "个")
    for k, v in stats.items():
        print(f"  {k}: {v}")

main()

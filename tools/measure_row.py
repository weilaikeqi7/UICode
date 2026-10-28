"""在截图上按列扫描，找指定横坐标处的控件纵向范围（用于核对同一行控件是否对齐）。"""

import sys
from collections import Counter
from PIL import Image

TOL = 14


def runs_at(im, x, bg, y_from, y_to, min_run=8):
    out, cur = [], None
    for y in range(y_from, y_to):
        px = im.getpixel((x, y))
        near = all(abs(px[i] - bg[i]) <= TOL for i in range(3))
        if not near and cur is None:
            cur = y
        elif near and cur is not None:
            if y - cur >= min_run:
                out.append((cur, y - cur))
            cur = None
    if cur is not None and y_to - cur >= min_run:
        out.append((cur, y_to - cur))
    return out


def main():
    path = sys.argv[1]
    im = Image.open(path).convert("RGB")
    w, h = im.size
    sample = Counter(im.getpixel((x, y)) for y in range(0, h, 7) for x in range(0, w, 7))
    bg = sample.most_common(1)[0][0]

    # 横坐标由命令行给出：左筛选按钮内 / 右模式按钮内
    for spec in sys.argv[2:]:
        label, xs = spec.split("=")
        x = int(xs)
        rs = runs_at(im, x, bg, 0, int(h * 0.25))
        print(f"  {label:10} x={x:4d} 纵向非背景段: {[(a, b) for a, b in rs]}")
        for top, hh in rs:
            print(f"       top={top} height={hh} center={top + hh / 2:.1f}")


if __name__ == "__main__":
    main()

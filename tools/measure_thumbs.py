"""测量播放列表截图里缩略图卡片的实际像素尺寸与列间距。

背景色用「全图出现最多的颜色」估计，避免取到窗口标题栏。
在指定比例高度取一条水平扫描线，按是否接近背景色分段，输出每段宽度与段间距。
"""

import sys
from collections import Counter
from PIL import Image

BG_TOL = 14
MIN_RUN = 40


def main():
    path = sys.argv[1]
    y_ratio = float(sys.argv[2]) if len(sys.argv) > 2 else 0.25

    im = Image.open(path).convert("RGB")
    w, h = im.size

    # 全图众数当背景色（播放列表页背景占比最大）
    sample = Counter(im.getpixel((x, y))
                     for y in range(0, h, 7)
                     for x in range(0, w, 7))
    bg = sample.most_common(1)[0][0]

    y = int(h * y_ratio)
    runs, cur = [], None
    for x in range(w):
        px = im.getpixel((x, y))
        near = all(abs(px[i] - bg[i]) <= BG_TOL for i in range(3))
        if not near and cur is None:
            cur = x
        elif near and cur is not None:
            runs.append((cur, x - cur))
            cur = None
    if cur is not None:
        runs.append((cur, w - cur))

    runs = [r for r in runs if r[1] >= MIN_RUN]

    print(f"图像 {w}x{h}  背景={bg}  扫描线 y={y}")
    print(f"卡片段数：{len(runs)}")
    for i, (x, width) in enumerate(runs):
        gap = x - (runs[i - 1][0] + runs[i - 1][1]) if i else 0
        print(f"  #{i}: x={x:4d}  宽={width:3d}  左间距={gap:3d}")


if __name__ == "__main__":
    main()

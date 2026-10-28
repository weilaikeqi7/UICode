"""
把 ZK1756 的生成界面代码按 1.25 倍换算到 BS7535。

关键点：
1. 用 int(x*1.25 + 0.5) 而不是 round()。Python 的 round() 是银行家舍入，
   10*1.25=12.5 会得到 12，而设计意图是 13。
2. 覆盖所有几何属性，不只是 set_x/y/width/height。漏掉 pad_* 和 radius
   会让内边距、圆角明显偏小。
3. 不碰不透明度（bg_opa/border_opa/text_opa），它们的量纲是 0-255，
   缩放会让界面变透明。
4. 不碰 0（无意义）和小负数（视觉微调偏移，缩放会失真）。
5. lv_pct() / LV_SIZE_CONTENT / LV_SIZE_CONTENT 等非数字参数原样保留。

用法：
  python tools/scale_ui.py <zk源目录> <bs目标目录> [倍率]
"""
import re
import sys
import os

# 需要缩放的函数：位置、尺寸、内边距、圆角、边框宽度
GEOMETRY_FUNCS = (
    "lv_obj_set_x",
    "lv_obj_set_y",
    "lv_obj_set_width",
    "lv_obj_set_height",
    "lv_obj_set_style_pad_top",
    "lv_obj_set_style_pad_bottom",
    "lv_obj_set_style_pad_left",
    "lv_obj_set_style_pad_right",
    "lv_obj_set_style_pad_row",
    "lv_obj_set_style_pad_column",
    "lv_obj_set_style_pad_all",
    "lv_obj_set_style_radius",
    "lv_obj_set_style_border_width",
    "lv_obj_set_style_outline_width",
    "lv_obj_set_style_text_letter_space",
    "lv_obj_set_style_line_width",
    "lv_obj_set_style_arc_width",
)

# 明确不缩放：不透明度量纲是 0-255
SKIP_FUNCS = (
    "lv_obj_set_style_bg_opa",
    "lv_obj_set_style_border_opa",
    "lv_obj_set_style_text_opa",
    "lv_obj_set_style_arc_opa",
    "lv_obj_set_style_outline_opa",
    "lv_obj_set_style_shadow_opa",
    "lv_obj_set_style_line_opa",
)


def make_pattern(funcs):
    return re.compile(
        r"\b(" + "|".join(re.escape(f) for f in funcs) + r")\("
        r"([^,()]+),\s*(-?\d+)(\s*[,)])"
    )


def scale_value(v, factor):
    """四舍五入，不用银行家舍入。"""
    return int(v * factor + 0.5) if v >= 0 else -int(-v * factor + 0.5)


def process_file(src_path, dst_path, factor):
    src = open(src_path, encoding="utf-8").read()
    pat = make_pattern(GEOMETRY_FUNCS)
    stats = {"scaled": 0, "kept_zero": 0, "kept_small_neg": 0}

    def repl(m):
        fn, obj, val, tail = m.group(1), m.group(2), int(m.group(3)), m.group(4)
        if val == 0:
            stats["kept_zero"] += 1
            return m.group(0)
        # 小负数（-10..-1）是相对父容器的视觉微调，按比例缩放会破坏对齐
        if -10 <= val < 0:
            stats["kept_small_neg"] += 1
            return m.group(0)
        stats["scaled"] += 1
        return f"{fn}({obj}, {scale_value(val, factor)}{tail}"

    out = pat.sub(repl, src)
    os.makedirs(os.path.dirname(dst_path), exist_ok=True)
    open(dst_path, "w", encoding="utf-8", newline="\n").write(out)
    return stats


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(1)
    src_dir, dst_dir = sys.argv[1], sys.argv[2]
    factor = float(sys.argv[3]) if len(sys.argv) > 3 else 1.25

    total = {"scaled": 0, "kept_zero": 0, "kept_small_neg": 0}
    count = 0
    for root, _, files in os.walk(src_dir):
        for name in sorted(files):
            if not name.endswith(".c"):
                continue
            src_path = os.path.join(root, name)
            rel = os.path.relpath(src_path, src_dir)
            dst_path = os.path.join(dst_dir, rel)
            st = process_file(src_path, dst_path, factor)
            for k in total:
                total[k] += st[k]
            count += 1

    print(f"处理 {count} 个文件，倍率 {factor}")
    print(f"  缩放:        {total['scaled']}")
    print(f"  保留 0:      {total['kept_zero']}")
    print(f"  保留小负数:  {total['kept_small_neg']}")


if __name__ == "__main__":
    main()

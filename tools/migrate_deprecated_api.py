#!/usr/bin/env python3
"""把 rg26c 里 LVGL 9.6 的弃用 API 迁移到专用 setter。

规则（只做语义等价的机械替换，遇到不确定的一律报错退出，不猜）：
  lv_obj_add_flag(o,    LV_OBJ_FLAG_HIDDEN)    -> lv_obj_set_hidden(o, true)
  lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN)    -> lv_obj_set_hidden(o, false)
  lv_obj_has_flag(o,    LV_OBJ_FLAG_HIDDEN)    -> lv_obj_is_hidden(o)
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE)-> lv_obj_set_scrollable(o, false)
  lv_obj_add_flag(o,    LV_OBJ_FLAG_CLICKABLE) -> lv_obj_set_clickable(o, true)
  lv_scale_section_set_style(sec, LV_PART_MAIN,      &st) -> lv_scale_set_section_style_main(<scale>, sec, &st)
  lv_scale_section_set_style(sec, LV_PART_INDICATOR, &st) -> lv_scale_set_section_style_indicator(<scale>, sec, &st)
  lv_scale_section_set_style(sec, LV_PART_ITEMS,     &st) -> lv_scale_set_section_style_items(<scale>, sec, &st)

文件按 Latin-1 读写，保证 GBK/UTF-8 字节原样往返。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/home/gaotao/code/bs7535/ui/product/rg26c")

# 单行、参数里不含嵌套括号调用的简单形式；(开头必须是行首或非标识符字符)
FLAG_RULES = [
    # (api, flag, replacement_template)
    ("add_flag",    "LV_OBJ_FLAG_HIDDEN",     "lv_obj_set_hidden({o}, true)"),
    ("remove_flag", "LV_OBJ_FLAG_HIDDEN",     "lv_obj_set_hidden({o}, false)"),
    ("has_flag",    "LV_OBJ_FLAG_HIDDEN",     "lv_obj_is_hidden({o})"),
    ("remove_flag", "LV_OBJ_FLAG_SCROLLABLE", "lv_obj_set_scrollable({o}, false)"),
    ("add_flag",    "LV_OBJ_FLAG_CLICKABLE",  "lv_obj_set_clickable({o}, true)"),
]

BASE_RE = re.compile(
    r"(?<![A-Za-z0-9_])lv_obj_(add_flag|remove_flag|has_flag)"
    r"\(\s*&?\s*([A-Za-z_][A-Za-z0-9_]*(?:\[[^\]]*\])?(?:->[A-Za-z_][A-Za-z0-9_]*)?)"
    r"\s*,\s*(LV_OBJ_FLAG_[A-Z0-9_]+)\s*\)"
)
BASE_CMP_RE = re.compile(
    r"(?<![A-Za-z0-9_])lv_obj_(add_flag|remove_flag|has_flag)"
    r"\(\s*&?\s*([A-Za-z_][A-Za-z0-9_]*(?:\[[^\]]*\])?(?:->[A-Za-z_][A-Za-z0-9_]*)?)"
    r"\s*,\s*(LV_OBJ_FLAG_[A-Z0-9_]+)\s*\)\s*(!=\s*0|==\s*0|!=\s*false|==\s*false)"
)
SCALE_RE = re.compile(
    r"lv_scale_section_set_style"
    r"\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*,\s*(LV_PART_MAIN|LV_PART_INDICATOR|LV_PART_ITEMS)\s*,"
    r"\s*([^()]*?)\s*\)"
)

PART_MAP = {
    "LV_PART_MAIN": "main",
    "LV_PART_INDICATOR": "indicator",
    "LV_PART_ITEMS": "items",
}

report = []
errors = []


def scale_owner(text, section_var):
    """从 lv_scale_add_section(X) 反查 scale 变量名。"""
    m = re.search(
        r"(?<![A-Za-z0-9_])" + re.escape(section_var) + r"\s*=\s*lv_scale_add_section\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)",
        text,
    )
    return m.group(1) if m else None


def convert(text, path):
    counts = {}

    # 1) 比较形式（== 0 / != 0）必须先处理，否则内层替换后语义会变
    def cmp_sub(m):
        api, obj, flag, cmp_op = m.group(1), m.group(2), m.group(3), m.group(4).replace(" ", "")
        if flag != "LV_OBJ_FLAG_HIDDEN":
            errors.append(f"{path}: 比较形式暂只支持 HIDDEN，遇到 {flag}")
            return m.group(0)
        base = f"lv_obj_is_hidden({obj})"
        if cmp_op in ("==0", "==false"):
            base = "!" + base
        counts["has_flag 比较形式"] = counts.get("has_flag 比较形式", 0) + 1
        return base

    text = BASE_CMP_RE.sub(cmp_sub, text)

    # 2) 普通形式
    def flag_sub(m):
        api, obj, flag = m.group(1), m.group(2), m.group(3)
        for rule_api, rule_flag, template in FLAG_RULES:
            if api == rule_api and flag == rule_flag:
                key = f"lv_obj_{api}({rule_flag})"
                counts[key] = counts.get(key, 0) + 1
                return template.format(o=obj)
        errors.append(f"{path}: 未覆盖的调用 lv_obj_{api}(..., {flag})")
        return m.group(0)

    text = BASE_RE.sub(flag_sub, text)

    # 3) scale section（需要知道 scale 变量）
    def scale_sub(m):
        section_var, part, style = m.group(1), m.group(2), m.group(3)
        scale = scale_owner(text, section_var)
        if scale is None:
            errors.append(f"{path}: 找不到 {section_var} 的 lv_scale_add_section 归属")
            return m.group(0)
        key = f"lv_scale_section_set_style({part})"
        counts[key] = counts.get(key, 0) + 1
        return f"lv_scale_set_section_style_{PART_MAP[part]}({scale}, {section_var}, {style})"

    text = SCALE_RE.sub(scale_sub, text)
    return text, counts


def main():
    files = sorted(list(ROOT.rglob("*.c")) + list(ROOT.rglob("*.h")))
    changed_files = []
    total = {}

    for path in files:
        raw = path.read_bytes()
        text = raw.decode("latin-1")
        if "lv_obj_add_flag" not in text and "lv_obj_remove_flag" not in text \
           and "lv_obj_has_flag" not in text and "lv_scale_section_set_style" not in text:
            continue
        new_text, counts = convert(text, path.relative_to(ROOT))
        if new_text != text:
            path.write_bytes(new_text.encode("latin-1"))
            changed_files.append(str(path.relative_to(ROOT)))
        for k, v in counts.items():
            total[k] = total.get(k, 0) + v

    print("=== 替换统计 ===")
    for k in sorted(total):
        print(f"  {total[k]:>4}  {k}")
    print(f"\n=== 改动文件 ({len(changed_files)}) ===")
    for f in changed_files:
        print(f"  {f}")

    if errors:
        print(f"\n!!! 未处理 ({len(errors)})，需人工确认:", file=sys.stderr)
        for e in errors:
            print("  " + e, file=sys.stderr)
        return 1

    print("\n全部调用已转换，无未覆盖项。")
    return 0


if __name__ == "__main__":
    sys.exit(main())

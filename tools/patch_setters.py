"""把 5 个 setter 的参数类型从 RG26C 私有结构体换成共享层的强类型结构体。

只改指定函数的函数头与函数体内部，避免误伤同名字段（例如全局 badPoint.）。
"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/business/app/msgNotify.c")

# 函数名 -> (旧参数类型, 新参数类型, [(函数体内 旧字段, 新字段)])
PATCHES = {
    "set_zoom_data": (
        "NotifyZoom_st*",
        "const UiNotificationVideoZoomInfo*",
        [("->accuracy", "->precision"), ("->curRatio", "->zoomValue")],
    ),
    "set_bad_point_th": (
        "NotifyBadPointTh_st*",
        "const UiNotificationInfraredBadPixelThreshold*",
        [("->badPoint_max", "->maxValue"),
         ("->badPoint_min", "->minValue"),
         ("->badPoint;", "->defaultValue;")],
    ),
    "set_bad_point_num": (
        "NotifyBadPointNum_st*",
        "const UiNotificationInfraredBadPixelCount*",
        [("->badPoint_num", "->badPixelCount")],
    ),
    "set_DialogBox_data": (
        "NotifyDialogBox_st*",
        "const UiNotificationDialogBoxDisplay*",
        [("->dialogBoxStatus", "->dialogType"), ("->dialogBoxItem", "->option")],
    ),
    "set_menu_display": (
        "NotifyMenu_st*",
        "const UiNotificationMainMenuOperate*",
        [("->menuStatus", "->action"), ("->menuItem", "->option")],
    ),
}


def find_body(text, name):
    m = re.search(r"\bvoid\s*\n?\s*" + re.escape(name) + r"\s*\([^)]*\)\s*\{", text)
    if not m:
        return None
    start = m.end() - 1
    depth, i = 0, start
    while i < len(text):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                break
        i += 1
    return m.start(), i + 1


def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")
    changed = 0

    for name, (old_t, new_t, fields) in PATCHES.items():
        span = find_body(text, name)
        if span is None:
            print(f"!!! 未找到函数 {name}")
            continue
        s, e = span
        body = text[s:e]
        before = body

        if old_t not in body:
            print(f"!!! {name} 里未找到参数类型 {old_t}")
            continue
        body = body.replace(old_t, new_t, 1)

        for old_f, new_f in fields:
            n = body.count(old_f)
            body = body.replace(old_f, new_f)
            print(f"  {name}: {old_f} -> {new_f}  ({n} 处)")

        if body != before:
            text = text[:s] + body + text[e:]
            changed += 1

    SRC.write_text(text, encoding="utf-8")
    print(f"\n已修改 {changed} 个函数")


if __name__ == "__main__":
    sys.exit(main())

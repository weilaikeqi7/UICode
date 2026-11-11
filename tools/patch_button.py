"""把 set_button_status 的参数换成共享层的 UiNotificationKeyEventInfo。

RG26C: NotifyButton_st { head; ButtonEvent_st { mode, code, value } }
共享层: UiNotificationKeyEventInfo { header; inMenu, keyCode, keyEvent }
两者载荷都是 3 字节且顺序一一对应，只是命名不同。
"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/business/app/msgNotify.c")
HDR = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/business/app/msgNotify.h")

FUNC = "set_button_status"
OLD_T = "NotifyButton_st*"
NEW_T = "const UiNotificationKeyEventInfo*"
FIELDS = [("->event.code", "->keyCode"), ("->event.value", "->keyEvent")]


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
    span = find_body(text, FUNC)
    if span is None:
        print(f"!!! 未找到 {FUNC}")
        return 1
    s, e = span
    body = text[s:e]
    if OLD_T not in body:
        print(f"!!! {FUNC} 里没有 {OLD_T}")
        return 1
    body = body.replace(OLD_T, NEW_T, 1)
    for old_f, new_f in FIELDS:
        n = body.count(old_f)
        body = body.replace(old_f, new_f)
        print(f"  {FUNC}: {old_f} -> {new_f}  ({n} 处)")
    text = text[:s] + body + text[e:]
    SRC.write_text(text, encoding="utf-8")

    h = HDR.read_text(encoding="utf-8", errors="replace")
    old_decl = f"void {FUNC}({OLD_T} buttonData);"
    new_decl = f"void {FUNC}({NEW_T} buttonData);"
    if old_decl not in h:
        print(f"!!! 头文件里没找到 {old_decl}")
        return 1
    HDR.write_text(h.replace(old_decl, new_decl), encoding="utf-8")
    print(f"  头文件声明已更新")
    return 0


if __name__ == "__main__":
    sys.exit(main())

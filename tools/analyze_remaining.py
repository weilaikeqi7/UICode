"""更严格地判断 recv.c 剩余 handler 是否真的没有副作用。

除了 set_/ui_ 调用，还要抓：
  - 任何其它函数调用（排除日志、强转、return）
  - 对全局变量的赋值（g_/reticle/menu_state/playlist_state/...）
"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/ipc/recv.c")

IGNORED = {"return", "if", "for", "while", "switch", "sizeof", "memset", "memcpy", "strcpy", "snprintf", "sprintf"}


def strip_comments(s):
    s = re.sub(r"/\*.*?\*/", "", s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    return s


def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")
    cases = re.findall(r"case\s+(MSG_4_[A-Z0-9_]+)\s*:\s*return\s+(\w+)\s*\(", text)

    funcs = {}
    for m in re.finditer(r"^(?:static\s+)?ROE_S32\s*\n?\s*(\w+)\s*\(([^)]*)\)\s*\{", text, re.M):
        name = m.group(1)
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
        funcs[name] = text[start:i + 1]

    pure, impure = [], []
    for msg, fn in cases:
        body = strip_comments(funcs.get(fn, ""))
        body = re.sub(r"LV_LOG_USER\s*\([^;]*\)\s*;", "", body)
        body = body.replace("{", "").replace("}", "")

        calls = set(re.findall(r"\b([a-z_][a-z0-9_]*)\s*\(", body))
        calls -= IGNORED
        calls -= {"ROE_SUCCESS", "msgData", "sizeof"}

        assigns = set(re.findall(r"(?m)^\s*([a-zA-Z_]\w*)\s*(?:\[[^\]]*\])?\s*(?:\.\w+\s*)?=\s*[^=]", body))

        interesting_calls = {c for c in calls if not c.startswith("LV_")}
        if interesting_calls or assigns:
            impure.append((msg, fn, sorted(interesting_calls), sorted(assigns)))
        else:
            pure.append((msg, fn))

    print(f"纯空转 {len(pure)} 条 / 有副作用 {len(impure)} 条\n")
    print("=== 纯空转（可安全删）===")
    for msg, fn in pure:
        print(f"  {msg:52} {fn}")
    print("\n=== 有副作用（需人工确认）===")
    for msg, fn, calls, assigns in impure:
        print(f"  {msg:52} {fn}")
        if calls:
            print(f"      调用: {', '.join(calls)}")
        if assigns:
            print(f"      赋值: {', '.join(assigns)}")


if __name__ == "__main__":
    sys.exit(main())

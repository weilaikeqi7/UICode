"""列出 RG26C recv.c 里每条报文 handler 调用了哪些 setter、传了什么字段。"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/ipc/recv.c")


def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")

    # case 表
    cases = re.findall(r"case\s+(MSG_4_[A-Z0-9_]+)\s*:\s*return\s+(\w+)\s*\(", text)

    # 函数体
    funcs = {}
    for m in re.finditer(r"^(\w+)\s*\(([^)]*)\)\s*\{", text, re.M):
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

    # 只看通知类，响应类另议
    for msg, fn in cases:
        if "NOTIFY" not in msg:
            continue
        body = funcs.get(fn, "")
        calls = re.findall(r"(set_\w+)\s*\(([^;]*)\)\s*;", body)
        cast = re.search(r"\(\s*(\w+)\s*\*\s*\)\s*msgData", body)
        print(f"{msg}")
        print(f"    handler : {fn}   强转类型: {cast.group(1) if cast else '-'}")
        for c, arg in calls:
            print(f"    -> {c}({' '.join(arg.split())})")
        print()


if __name__ == "__main__":
    sys.exit(main())

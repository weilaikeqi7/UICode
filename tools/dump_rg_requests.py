"""列出 RG26C requests.c 里每个封装：函数名 + 参数 + 用到的 MSG_4_* 与载荷。"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/ipc/requests.c")


def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")

    # 匹配：ROE_S32\nSendMsg4UiXxx(args) {\n body \n}
    pat = re.compile(r"ROE_S32\s*\n?\s*(SendMsg4Ui\w+)\s*\(([^)]*)\)\s*\{(.*?)\n\}", re.S)
    items = []
    for m in pat.finditer(text):
        name, args, body = m.group(1), " ".join(m.group(2).split()), m.group(3)
        msg = re.search(r"(MSG_4_\w+)", body)
        items.append((name, args, msg.group(1) if msg else "-", " ".join(body.split())))

    print(f"共 {len(items)} 个封装\n")
    for name, args, msg, body in items:
        print(f"### {name}")
        print(f"    args: {args}")
        print(f"    msg : {msg}")
        print(f"    body: {body[:180]}")
        print()


if __name__ == "__main__":
    sys.exit(main())

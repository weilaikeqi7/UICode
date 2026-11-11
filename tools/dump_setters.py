"""导出 msgNotify.c 里每个 set_xxx 的实现，便于逐个适配共享类型。"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/business/app/msgNotify.c")


def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")
    # 形如：void\nset_xxx(args) {\n ... \n}
    pat = re.compile(r"\bvoid\s*\n?\s*(set_\w+)\s*\(([^)]*)\)\s*\{", re.S)
    for m in pat.finditer(text):
        name, args = m.group(1), " ".join(m.group(2).split())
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
        body = text[start:i + 1]
        print(f"### {name}({args})")
        for line in body.split("\n"):
            print(f"    {line.rstrip()}")
        print()


if __name__ == "__main__":
    sys.exit(main())

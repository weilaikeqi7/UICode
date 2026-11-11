"""把共享层 request_types.h 的结构体压成「名字 + 字段」清单，便于逐个映射。"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/ipc/protocol/request_types.h")


def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")
    # typedef struct { ... } Name;
    for m in re.finditer(r"typedef\s+struct\s*\{(.*?)\}\s*(\w+)\s*;", text, re.S):
        body, name = m.group(1), m.group(2)
        fields = []
        for line in body.split(";"):
            line = line.strip()
            if not line or line.startswith("/*") or line.startswith("//"):
                continue
            line = re.sub(r"/\*.*?\*/", "", line).strip()
            line = re.sub(r"//.*", "", line).strip()
            if not line:
                continue
            parts = line.replace("\n", " ").split()
            if len(parts) >= 2:
                fields.append(f"{parts[-1]}:{parts[-2]}")
        print(f"{name}  {{ {', '.join(fields) if fields else '(空)'} }}")


if __name__ == "__main__":
    sys.exit(main())

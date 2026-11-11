"""找出 msgRes.h / msgNotify.h 里已无人调用的 setter（迁移后产生的死代码）。

这些函数的 handler 已经迁走或删除，声明还在、定义还在，但没有任何调用点。
删掉它们可以连带去掉对应的私有协议类型引用。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c")
HEADERS = [ROOT / "business/app/msgRes.h", ROOT / "business/app/msgNotify.h"]


def main():
    decls = []
    for h in HEADERS:
        text = h.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r"(?m)^void\s+(set_\w+)\s*\(([^)]*)\)\s*;", text):
            decls.append((m.group(1), m.group(2).strip(), h.name))

    sources = list(ROOT.rglob("*.c"))
    corpus = {p: p.read_text(encoding="utf-8", errors="replace") for p in sources}

    dead = []
    for name, params, hname in decls:
        callers = []
        for p, text in corpus.items():
            # 排除定义本身（形如 "void\nset_xxx(" 后面紧跟 {）
            for m in re.finditer(r"\b" + re.escape(name) + r"\s*\(", text):
                # 判断是否是定义：往回找 void / ROE_S32
                prefix = text[max(0, m.start() - 40):m.start()]
                if re.search(r"(void|ROE_S32)\s*$", prefix):
                    continue
                line = text.count("\n", 0, m.start()) + 1
                callers.append(f"{p.name}:{line}")
        if not callers:
            dead.append((name, params, hname))

    print(f"共 {len(decls)} 个 setter，无人调用 {len(dead)} 个\n")
    for name, params, hname in dead:
        print(f"  {name:32} ({params})   [{hname}]")


if __name__ == "__main__":
    sys.exit(main())

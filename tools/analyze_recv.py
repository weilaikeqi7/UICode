"""分析 RG26C recv.c 的 77 条报文分发，区分「真有逻辑」和「空壳 handler」。

对每个 handleXxx 函数，统计其函数体里除注释/return 之外的有效语句数：
  0 条 -> 空壳，迁移时可丢弃
  >=1 -> 有逻辑，需要映射到共享层事件/端口
"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/ipc/recv.c")

def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")

    # case X: return handleY(msgData);
    mapping = re.findall(r"case\s+(MSG_4_[A-Z0-9_]+)\s*:\s*return\s+(\w+)\s*\(", text)

    # 抓每个函数的函数体（从 { 到配对的 }）
    funcs = {}
    for m in re.finditer(r"^(\w+)\s*\(([^)]*)\)\s*\{", text, re.M):
        name = m.group(1)
        start = m.end() - 1
        depth = 0
        i = start
        while i < len(text):
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
                if depth == 0:
                    break
            i += 1
        funcs[name] = text[start:i + 1]

    def effective_lines(body: str) -> int:
        # 去掉注释与空行，统计以 ; 或 ) 结尾的语句行 + 控制语句
        body = re.sub(r"/\*.*?\*/", "", body, flags=re.S)
        body = re.sub(r"//[^\n]*", "", body)
        n = 0
        for line in body.split("\n"):
            s = line.strip()
            if not s or s in ("{", "}"):
                continue
            if s.startswith("/* 具体操作"):
                continue
            if re.match(r"^(return|break|continue)\b", s):
                continue
            n += 1
        return n

    real, stub, unknown = [], [], []
    for msg, fn in mapping:
        if fn not in funcs:
            unknown.append((msg, fn, "函数未找到"))
            continue
        n = effective_lines(funcs[fn])
        (real if n > 0 else stub).append((msg, fn, n))

    print(f"分发条数: {len(mapping)}   处理的函数: {len(set(f for _, f in mapping))}\n")
    print(f"=== 有实际逻辑 ({len(real)}) ===")
    for msg, fn, n in sorted(real, key=lambda x: -x[2]):
        print(f"  {msg:52} {fn:44} {n} 行")
    print(f"\n=== 空壳，可直接丢弃 ({len(stub)}) ===")
    for msg, fn, n in stub:
        print(f"  {msg:52} {fn}")
    if unknown:
        print(f"\n=== 未识别 ({len(unknown)}) ===")
        for msg, fn, why in unknown:
            print(f"  {msg:52} {fn}  ({why})")

if __name__ == "__main__":
    sys.exit(main())

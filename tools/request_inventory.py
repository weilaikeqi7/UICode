"""盘点 ipc/requests.c 里所有封装：签名、映射到哪个共享 API、调用点数量。

输出用于确认「折叠调用点」这件事的可行性与规模。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c")
REQ = ROOT / "ipc/requests.c"


def parse_wrappers():
    text = REQ.read_text(encoding="utf-8", errors="replace")
    out = []
    for m in re.finditer(r"ROE_S32\s*\n\s*(SendMsg4Ui\w+)\s*\(([^)]*)\)\s*\{", text):
        name = m.group(1)
        params = [p.strip() for p in m.group(2).split(",") if p.strip()]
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

        api = re.search(r"return\s+(UiIpcSend\w+)\s*\(", body)
        struct = re.search(r"(UiRequest\w+)\s+req\s*=\s*\{", body)
        # 字段映射 .field = <expr>
        mapping = {}
        if struct:
            init = body[body.index("= {", body.index("req")) + 2:]
            fm = re.search(r"\{([^}]*)\}", init)
            if fm:
                for pair in fm.group(1).split(","):
                    if "=" in pair:
                        f, e = pair.split("=", 1)
                        mapping[f.strip().lstrip(".")] = e.strip()
        out.append({
            "name": name,
            "params": params,
            "api": api.group(1) if api else None,
            "struct": struct.group(1) if struct else None,
            "mapping": mapping,
        })
    return out


def main():
    wraps = parse_wrappers()
    sources = [p for p in ROOT.rglob("*.c") if p != REQ]
    corpus = {p: p.read_text(encoding="utf-8", errors="replace") for p in sources}

    total_sites = 0
    rows = []
    for w in wraps:
        sites = 0
        files = set()
        pat = re.compile(r"\b" + re.escape(w["name"]) + r"\s*\(")
        for p, text in corpus.items():
            n = len(pat.findall(text))
            if n:
                sites += n
                files.add(p.name)
        total_sites += sites
        rows.append((w, sites, sorted(files)))

    print(f"封装 {len(wraps)} 个，调用点合计 {total_sites} 处\n")
    print(f"{'封装':38} {'共享API':44} {'结构体':34} 调用点")
    for w, sites, files in sorted(rows, key=lambda r: -r[1]):
        print(f"{w['name']:38} {(w['api'] or '-'):44} {(w['struct'] or '-'):34} {sites}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

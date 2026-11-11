"""把 ipc/requests.c 的封装折叠掉：调用点直接调共享 API。

三类封装：
  struct  —— 包一个 UiRequestXxx，字段直接取自形参
               SendMsg4UiXxx(q, v) -> UiIpcSendYyyRequest(Q, &(UiRequestZzz){.f = v})
  direct  —— 无结构体、形参原样传给共享 API
               SendMsg4UiXxx(q, v) -> UiIpcSendYyyRequest(Q, v)
  noarg   —— 只有队列 id
               SendMsg4UiXxx(q)    -> UiIpcSendYyyRequest(Q)

用法：
  python3 fold_requests.py          # 只检查
  python3 fold_requests.py --apply  # 执行（会补 include、删封装文件）
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c")
REQ = ROOT / "ipc/requests.c"
REQ_H = ROOT / "ipc/rg26c_requests.h"
QUEUE = "global_parameters.send_msg_queue_id"
NEED_INCLUDES = ['#include "ui/core/types.h"',
                 '#include "ui/ipc/requests/request_sender.h"']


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
        struct = re.search(r"(UiRequest\w+)\s+req\s*=\s*\{([^}]*)\}", body)
        mapping = []
        if struct:
            for pair in struct.group(2).split(","):
                if "=" in pair:
                    f, e = pair.split("=", 1)
                    mapping.append((f.strip().lstrip("."), e.strip()))
        out.append({"name": name, "params": params,
                    "api": api.group(1) if api else None,
                    "struct": struct.group(1) if struct else None,
                    "mapping": mapping})
    return out


def param_name(decl):
    d = decl.replace("*", " ").strip()
    parts = [p for p in d.split() if p]
    return parts[-1] if parts else ""


def classify(w):
    if not w["api"]:
        return None, "找不到共享 API"
    if len(w["params"]) < 1:
        return None, "没有参数"
    if re.search(r"msgQue\w*", param_name(w["params"][0]), re.I) is None:
        return None, f"首参不是队列 id: {w['params'][0]}"
    rest = [param_name(p) for p in w["params"][1:]]

    if w["struct"]:
        if len(w["mapping"]) != 1 or len(rest) != 1:
            return None, f"struct 但有 {len(w['mapping'])} 字段 / {len(rest)} 形参"
        field, expr = w["mapping"][0]
        core = re.sub(r"^\(\s*\w+\s*\)\s*", "", expr).strip()
        if core != rest[0]:
            return None, f"字段 {field} 的值 {expr!r} 不等于形参 {rest[0]}"
        return ("struct", field, len(rest)), None
    if rest:
        return ("direct", None, len(rest)), None
    return ("noarg", None, 0), None


def split_args(inner):
    args, cur, d = [], "", 0
    for ch in inner:
        if ch in "([{":
            d += 1
        elif ch in ")]}":
            d -= 1
        if ch == "," and d == 0:
            args.append(cur.strip())
            cur = ""
        else:
            cur += ch
    if cur.strip():
        args.append(cur.strip())
    return args


def ensure_includes(path, text):
    if "ui/ipc/requests/request_sender.h" in text:
        return text
    m = re.search(r'#include\s+"[^"]*"\s*\n', text)
    if not m:
        return text
    add = "\n" + "\n".join(NEED_INCLUDES) + "\n"
    return text[:m.end()] + add + text[m.end():]


def main():
    apply = "--apply" in sys.argv
    wraps = parse_wrappers()
    plan, bad = [], []
    for w in wraps:
        kind, why = classify(w)
        if kind is None:
            bad.append((w, why))
        else:
            plan.append((w, kind))

    print(f"可折叠 {len(plan)} 个，需人工 {len(bad)} 个")
    for w, why in bad:
        print(f"  ✗ {w['name']}: {why}")

    sources = [p for p in ROOT.rglob("*.c") if p != REQ]
    counts = {}
    for w, _ in plan:
        n = 0
        for p in sources:
            n += len(re.findall(r"\b" + re.escape(w["name"]) + r"\s*\(",
                                p.read_text(encoding="utf-8", errors="replace")))
        counts[w["name"]] = n
    print(f"调用点合计 {sum(counts.values())} 处")

    if not apply:
        print("\n（检查模式，未改文件；加 --apply 执行）")
        return 0

    changed = 0
    touched = set()
    for w, (kind, field, nargs) in plan:
        pat = re.compile(r"\b" + re.escape(w["name"]) + r"\s*\(")
        for p in sources:
            t = p.read_text(encoding="utf-8", errors="replace")
            if w["name"] not in t:
                continue
            new, idx, did = t, 0, 0
            while True:
                m = pat.search(new, idx)
                if not m:
                    break
                depth, i = 0, m.end() - 1
                while i < len(new):
                    if new[i] == "(":
                        depth += 1
                    elif new[i] == ")":
                        depth -= 1
                        if depth == 0:
                            break
                    i += 1
                args = split_args(new[m.end():i])
                if not args or args[0] != "sendMsgQueId":
                    print(f"  !!! {p.name}: {w['name']} 首参 {args[0] if args else '-'}，跳过")
                    idx = i + 1
                    continue
                rest = args[1:]
                if len(rest) != nargs:
                    print(f"  !!! {p.name}: {w['name']} 实参 {len(rest)}（期望 {nargs}），跳过")
                    idx = i + 1
                    continue
                if kind == "struct":
                    expr = f"{w['api']}({QUEUE}, &({w['struct']}){{.{field} = {rest[0]}}})"
                elif kind == "direct":
                    expr = f"{w['api']}({QUEUE}, " + ", ".join(rest) + ")"
                else:
                    expr = f"{w['api']}({QUEUE})"
                new = new[:m.start()] + expr + new[i + 1:]
                idx = m.start() + len(expr)
                did += 1
            if did:
                new = ensure_includes(p, new)
                p.write_text(new, encoding="utf-8")
                touched.add(p)
                changed += did

    print(f"\n已替换 {changed} 处，涉及 {len(touched)} 个文件")
    for p in sorted(touched):
        print(f"  {p.relative_to(ROOT)}")

    # 删封装文件 + 清理 include
    REQ.unlink()
    REQ_H.unlink()
    print(f"\n已删除 {REQ.name} / {REQ_H.name}")
    for p in ROOT.rglob("*.[ch]"):
        t = p.read_text(encoding="utf-8", errors="replace")
        nt = re.sub(r'(?m)^#include\s+"rg26c_requests\.h"\s*\r?\n', "", t)
        if nt != t:
            p.write_text(nt, encoding="utf-8")
            print(f"  已移除 {p.relative_to(ROOT)} 里的 rg26c_requests.h 引用")
    return 0


if __name__ == "__main__":
    sys.exit(main())

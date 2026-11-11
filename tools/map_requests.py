"""核对 RG26C 自带的 SendMsg4Ui* 封装能否映射到共享层 UiIpcSend* API。

做法：两边都归一化成「语义名」再比对。
  SendMsg4UiGainMediaListReq   -> gainmedialistreq
  UiIpcSendRequestMediaList    -> requestmedialist
  UiIpcSendGainMediaListReq    -> gainmedialistreq
去掉前缀 UiIpcSend / SendMsg4Ui，再把 Request/Req 之类后缀差异放宽，用包含关系双向匹配。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
RG = ROOT / "ui/product/rg26c/ipc/requests.c"
SHARED = ROOT / "ui/ipc"

def norm(name: str) -> str:
    s = name.lower()
    for p in ("sendmsg4ui", "uiipcsend"):
        if s.startswith(p):
            s = s[len(p):]
    # 去掉不影响语义的词形差异
    for w in ("request", "req", "adjust", "switch", "operate", "control",
              "set", "get", "response", "res"):
        s = s.replace(w, "")
    s = re.sub(r"[^a-z0-9]", "", s)
    return s

def collect_rg():
    text = RG.read_text(encoding="utf-8", errors="replace")
    # 形如：SendMsg4UiXxx(ROE_S32 msgQueId, ...)
    return sorted(set(re.findall(r"\b(SendMsg4Ui[A-Za-z0-9_]+)\s*\(", text)))

def collect_shared():
    names = set()
    for h in SHARED.rglob("*.h"):
        text = h.read_text(encoding="utf-8", errors="replace")
        names.update(re.findall(r"\b(UiIpcSend[A-Za-z0-9_]+)\s*\(", text))
    return sorted(names)

def main():
    rg = collect_rg()
    sh = collect_shared()
    sh_norm = {}
    for n in sh:
        sh_norm.setdefault(norm(n), []).append(n)

    exact, fuzzy, missing = [], [], []
    for n in rg:
        k = norm(n)
        if k in sh_norm:
            exact.append((n, sh_norm[k][0]))
            continue
        hit = None
        for sk, sns in sh_norm.items():
            if k and sk and (k in sk or sk in k):
                hit = sns[0]
                break
        if hit:
            fuzzy.append((n, hit))
        else:
            missing.append(n)

    print(f"RG26C 封装: {len(rg)}   共享 API: {len(sh)}\n")
    print(f"=== 精确对应 ({len(exact)}) ===")
    for a, b in exact:
        print(f"  {a:44} -> {b}")
    print(f"\n=== 放宽匹配，需人工确认 ({len(fuzzy)}) ===")
    for a, b in fuzzy:
        print(f"  {a:44} ~  {b}")
    print(f"\n=== 共享层无对应 ({len(missing)}) ===")
    for a in missing:
        print(f"  {a}")

if __name__ == "__main__":
    sys.exit(main())

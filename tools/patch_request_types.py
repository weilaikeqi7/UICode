"""把 ui_MenuContent.c 里三组请求结构体换成共享类型，并改为直接调共享 API。

涉及 23 处调用点，变量名在文件内唯一，可安全按名替换：
  requestHolderRunStatus  -> UiRequestPanTiltMoveControl     .dir->.direction .type->.ctrlType
  requestHolderSpeedStatus-> UiRequestPanTiltSpeedControl    .dir->.direction .speed->.ctrlType
  threshold_st            -> UiRequestInfraredSetBadPixelThreshold  .threshold 不变
随后删除 requests.c 里对应的三个封装。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
MENU = ROOT / "ui/product/rg26c/business/app/ui_MenuContent.c"
REQ = ROOT / "ui/product/rg26c/ipc/requests.c"
REQ_H = ROOT / "ui/product/rg26c/ipc/rg26c_requests.h"

# (变量名, 旧类型, 新类型, [(旧字段, 新字段)], 旧调用, 新调用)
GROUPS = [
    ("requestHolderRunStatus", "RequestHolderRunStatus_st", "UiRequestPanTiltMoveControl",
     [(".dir", ".direction"), (".type", ".ctrlType")],
     "SendMsg4UiHolderRunStatusReq", "UiIpcSendPanTiltMoveControlRequest"),
    ("requestHolderSpeedStatus", "RequestHolderRunSpeed_st", "UiRequestPanTiltSpeedControl",
     [(".dir", ".direction"), (".speed", ".ctrlType")],
     "SendMsg4UiHolderRunSpeedReq", "UiIpcSendPanTiltSpeedControlRequest"),
    ("threshold_st", "RequestThreshold_st", "UiRequestInfraredSetBadPixelThreshold",
     [],
     "SendMsg4UiRequestThresholdReq", "UiIpcSendInfraredSetBadPixelThresholdRequest"),
]

QUEUE = "global_parameters.send_msg_queue_id"


def main():
    text = MENU.read_text(encoding="utf-8", errors="replace")
    total = 0

    for var, old_t, new_t, fields, old_call, new_call in GROUPS:
        # 1) 声明类型
        decl_old = f"{old_t} {var};"
        n_decl = text.count(decl_old)
        text = text.replace(decl_old, f"{new_t} {var};")
        # 2) 字段
        n_field = 0
        for old_f, new_f in fields:
            pat = var + re.escape(old_f) + r"\b"
            n_field += len(re.findall(pat, text))
            text = re.sub(var + re.escape(old_f) + r"\b", var + new_f, text)
        # 3) 调用
        call_old = f"{old_call}(sendMsgQueId, &{var})"
        n_call = text.count(call_old)
        text = text.replace(call_old, f"{new_call}({QUEUE}, &{var})")

        total += n_decl + n_field + n_call
        print(f"  {var:26} 声明 {n_decl}, 字段 {n_field}, 调用 {n_call}")

    # 4) 补 include
    if '#include "ui/core/types.h"' not in text:
        m = re.search(r'#include "ui\.h"', text)
        if m:
            text = text[:m.end()] + '\n#include "ui/core/types.h"\n#include "ui/ipc/requests/request_sender.h"' + text[m.end():]
            print("  已补 include")

    MENU.write_text(text, encoding="utf-8")
    print(f"ui_MenuContent.c 共 {total} 处\n")

    # 5) 删除 requests.c 里的三个封装
    req = REQ.read_text(encoding="utf-8", errors="replace")
    removed = 0
    for _, _, _, _, _, _ in GROUPS:
        pass
    for func in ("SendMsg4UiHolderRunStatusReq", "SendMsg4UiHolderRunSpeedReq", "SendMsg4UiRequestThresholdReq"):
        m = re.search(r"ROE_S32\s*\n?" + re.escape(func) + r"\s*\([^)]*\)\s*\{", req)
        if not m:
            print(f"  !!! requests.c 未找到 {func}")
            continue
        start = m.start()
        brace = req.index("{", m.end() - 1)
        depth, i = 0, brace
        while i < len(req):
            if req[i] == "{":
                depth += 1
            elif req[i] == "}":
                depth -= 1
                if depth == 0:
                    break
            i += 1
        tail = req[i + 1:]
        while tail.startswith("\n"):
            tail = tail[1:]
        req = req[:start] + tail
        removed += 1
        print(f"  requests.c 删除 {func}")
    REQ.write_text(req, encoding="utf-8")

    h = REQ_H.read_text(encoding="utf-8", errors="replace")
    for func in ("SendMsg4UiHolderRunStatusReq", "SendMsg4UiHolderRunSpeedReq", "SendMsg4UiRequestThresholdReq"):
        h = re.sub(r"(?m)^ROE_S32\s+" + re.escape(func) + r"\s*\([^;]*\)\s*;\s*\r?\n", "", h)
    REQ_H.write_text(h, encoding="utf-8")
    print(f"\nrequests.c 删除 {removed} 个封装，头文件声明同步清理")
    return 0


if __name__ == "__main__":
    sys.exit(main())

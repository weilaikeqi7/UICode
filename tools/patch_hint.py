"""ui_Hint.c 里最后两个请求类型迁移 + 删除对应封装。

  TimeInfo_st                 -> UiRequestSetSystemTime      (字段同名)
  RequestCompassStartCali_st  -> UiRequestStartCompassCalibration (字段同名；
                                 注意私有结构多一个报文头，共享结构没有)
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
HINT = ROOT / "ui/product/rg26c/business/app/ui_Hint.c"
REQ = ROOT / "ui/product/rg26c/ipc/requests.c"
REQ_H = ROOT / "ui/product/rg26c/ipc/rg26c_requests.h"
Q = "global_parameters.send_msg_queue_id"

REPL = [
    ("TimeInfo_st timeInfo;", "UiRequestSetSystemTime timeInfo;"),
    ("SendMsg4UiSetSystemTimeReq(sendMsgQueId, &timeInfo)", f"UiIpcSendTimeRequest({Q}, &timeInfo)"),
    ("RequestCompassStartCali_st compassStartCali;", "UiRequestStartCompassCalibration compassStartCali;"),
    ("SendMsg4UiCompassStartCalibrationReq(sendMsgQueId, &compassStartCali)",
     f"UiIpcSendStartCompassCalibrationRequest({Q}, &compassStartCali)"),
]


def drop_func(text, name):
    m = re.search(r"ROE_S32\s*\n?\s*" + re.escape(name) + r"\s*\([^)]*\)\s*\{", text)
    if not m:
        return text, False
    start = m.start()
    brace = text.index("{", m.end() - 1)
    depth, i = 0, brace
    while i < len(text):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                break
        i += 1
    tail = text[i + 1:]
    while tail.startswith("\n"):
        tail = tail[1:]
    return text[:start] + tail, True


def main():
    text = HINT.read_text(encoding="utf-8", errors="replace")
    for old, new in REPL:
        n = text.count(old)
        text = text.replace(old, new)
        print(f"  {old[:46]:48} ({n})")
    if "ui/ipc/requests/request_sender.h" not in text:
        m = re.search(r'#include\s+"[^"]*"\s*\n', text)
        if m:
            text = (text[:m.end()]
                    + '\n#include "ui/core/types.h"\n#include "ui/ipc/requests/request_sender.h"\n'
                    + text[m.end():])
            print("  已补 include")
    HINT.write_text(text, encoding="utf-8")

    req = REQ.read_text(encoding="utf-8", errors="replace")
    for fn in ("SendMsg4UiSetSystemTimeReq", "SendMsg4UiCompassStartCalibrationReq"):
        req, ok = drop_func(req, fn)
        print(f"  requests.c {'删除' if ok else '未找到'} {fn}")
    REQ.write_text(req, encoding="utf-8")

    h = REQ_H.read_text(encoding="utf-8", errors="replace")
    h = re.sub(r"(?m)^ROE_S32\s+SendMsg4Ui(SetSystemTime|CompassStartCalibration)Req\s*\([^;]*\)\s*;\s*\r?\n", "", h)
    REQ_H.write_text(h, encoding="utf-8")
    print("  rg26c_requests.h 声明已清理")
    return 0


if __name__ == "__main__":
    sys.exit(main())

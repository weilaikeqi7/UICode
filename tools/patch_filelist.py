"""把 RequestFileList_st 换成共享的 UiRequestGetMediaFileList，调用点直接调共享 API。

字段对照：
  timeInfo.year/month/day/hour/minute/second -> 直接展平成同名顶层字段
  fileNo     -> startIndex
  fileNum    -> requestCount
  reqFileType-> requestedFileType
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
FILES = [
    ROOT / "ui/product/rg26c/business/app/ui_playlist.c",
    ROOT / "ui/product/rg26c/business/app/msgRes.c",
]
REQ = ROOT / "ui/product/rg26c/ipc/requests.c"
REQ_H = ROOT / "ui/product/rg26c/ipc/rg26c_requests.h"

QUEUE = "global_parameters.send_msg_queue_id"


def main():
    total = 0
    for path in FILES:
        text = path.read_text(encoding="utf-8", errors="replace")
        before = text

        n_type = len(re.findall(r"\bRequestFileList_st\b", text))
        text = re.sub(r"\bRequestFileList_st\b", "UiRequestGetMediaFileList", text)

        n_time = len(re.findall(r"FileList\.timeInfo\.", text))
        text = text.replace("FileList.timeInfo.", "FileList.")

        n_no = len(re.findall(r"FileList\.fileNo\b", text))
        text = re.sub(r"FileList\.fileNo\b", "FileList.startIndex", text)

        n_num = len(re.findall(r"FileList\.fileNum\b", text))
        text = re.sub(r"FileList\.fileNum\b", "FileList.requestCount", text)

        n_typef = len(re.findall(r"FileList\.reqFileType\b", text))
        text = re.sub(r"FileList\.reqFileType\b", "FileList.requestedFileType", text)

        n_call = len(re.findall(r"SendMsg4UiGainMediaListReq\(sendMsgQueId,\s*&FileList\)", text))
        text = re.sub(r"SendMsg4UiGainMediaListReq\(sendMsgQueId,\s*&FileList\)",
                      f"UiIpcSendGetMediaFileListRequest({QUEUE}, &FileList)", text)

        if text != before:
            n = n_type + n_time + n_no + n_num + n_typef + n_call
            total += n
            print(f"  {path.name}: 类型 {n_type}, timeInfo {n_time}, fileNo {n_no}, "
                  f"fileNum {n_num}, reqFileType {n_typef}, 调用 {n_call}")

            # 补 include
            if "ui/ipc/requests/request_sender.h" not in text:
                m = re.search(r'#include\s+"[^"]*"\s*\n', text)
                if m:
                    text = (text[:m.end()]
                            + '\n#include "ui/core/types.h"\n#include "ui/ipc/requests/request_sender.h"\n'
                            + text[m.end():])
                    print(f"     已补 include")
            path.write_text(text, encoding="utf-8")

    print(f"\n共替换 {total} 处")

    # 删除 requests.c 的封装
    req = REQ.read_text(encoding="utf-8", errors="replace")
    m = re.search(r"ROE_S32\s*\n?SendMsg4UiGainMediaListReq\s*\([^)]*\)\s*\{", req)
    if m:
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
        REQ.write_text(req, encoding="utf-8")
        print("  requests.c 已删除 SendMsg4UiGainMediaListReq")
    else:
        print("  !!! requests.c 未找到封装")

    h = REQ_H.read_text(encoding="utf-8", errors="replace")
    h2 = re.sub(r"(?m)^ROE_S32\s+SendMsg4UiGainMediaListReq\s*\([^;]*\)\s*;\s*\r?\n", "", h)
    REQ_H.write_text(h2, encoding="utf-8")
    print("  rg26c_requests.h 声明已清理")
    return 0


if __name__ == "__main__":
    sys.exit(main())

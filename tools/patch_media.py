"""把 play_list_display 的参数从 RG26C 私有响应结构换成共享层结构。

ResponseGainMeidaFileList_st { commonRes, totalFileSize, currentFileNum }
  -> UiResponseGetMediaFileList { header, result, totalCount, fileCount, fileData[] }
ResponseFileInfo_st { fileType, fileSize, fileDuration, fileCreateTime, nameLength, fileName }
  -> UiMediaFileInfo   { type, size, duration, createTime, nameLength, name[] }

注意共享端给的是「条目指针数组」（UiMediaFileInfo **），不是连续定长数组。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
SRC = ROOT / "ui/product/rg26c/business/app/ui_playlist.c"
HDR = ROOT / "ui/product/rg26c/business/app/ui_playlist.h"
RECV = ROOT / "ui/product/rg26c/ipc/recv.c"

FUNC = "play_list_display"
OLD_SIG = "play_list_display(ResponseGainMeidaFileList_st* fileInfo, ResponseFileInfo_st* fileList)"
NEW_SIG = "play_list_display(const UiResponseGetMediaFileList* fileInfo, const UiMediaFileInfo* const* fileList)"

FIELDS = [
    ("fileInfo->currentFileNum", "fileInfo->fileCount"),
    ("fileInfo->totalFileSize", "fileInfo->totalCount"),
    ("const ResponseFileInfo_st* info = &fileList[k];", "const UiMediaFileInfo* info = fileList[k];"),
    ("info->fileName", "info->name"),
    ("info->fileSize", "info->size"),
    ("info->fileDuration", "info->duration"),
    ("info->fileCreateTime", "info->createTime"),
]


def find_body(text, name):
    m = re.search(r"\bvoid\s*\n?\s*" + re.escape(name) + r"\s*\([^)]*\)\s*\{", text)
    if not m:
        return None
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
    return m.start(), i + 1


def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")
    span = find_body(text, FUNC)
    if span is None:
        print(f"!!! 未找到 {FUNC}")
        return 1
    s, e = span
    body = text[s:e]
    if OLD_SIG not in body:
        print("!!! 签名不符")
        return 1
    body = body.replace(OLD_SIG, NEW_SIG, 1)
    total = 0
    for old, new in FIELDS:
        n = body.count(old)
        if n:
            body = body.replace(old, new)
            total += n
            print(f"  {old:52} -> {new:44} ({n})")
    text = text[:s] + body + text[e:]
    SRC.write_text(text, encoding="utf-8")
    print(f"  ui_playlist.c 共替换 {total} 处")

    h = HDR.read_text(encoding="utf-8", errors="replace")
    old_decl = f"void {FUNC}(ResponseGainMeidaFileList_st* fileInfo, ResponseFileInfo_st* fileList);"
    new_decl = f"void {FUNC}({NEW_SIG.split('(', 1)[1]}"
    if old_decl not in h:
        print("!!! 头文件声明未找到")
        return 1
    h = h.replace(old_decl, f"void {FUNC}(const UiResponseGetMediaFileList* fileInfo,\n"
                            f"                    const UiMediaFileInfo* const* fileList);", 1)
    HDR.write_text(h, encoding="utf-8")
    print("  头文件声明已更新")

    # 从 recv.c 删掉这 4 条（媒体列表 / 删除 / 播放 / 停止）
    r = RECV.read_text(encoding="utf-8", errors="replace")
    pairs = [
        ("MSG_4_REQ_RES_GET_MEDIA_FILE_LIST", "handleGainMediaFileListResponse"),
        ("MSG_4_REQ_RES_DEL_MEDIA_FILE", "handleDeleteMediaFileResponse"),
        ("MSG_4_REQ_RES_PLAY_MEDIA_FILE", "handlePlayMediaFileResponse"),
        ("MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY", "handleExitPlayMediaFileResponse"),
    ]
    rc = rf = 0
    for msg, handler in pairs:
        new = re.sub(r"(?m)^[ \t]*case\s+" + re.escape(msg) + r"\s*:\s*return\s+" + re.escape(handler)
                     + r"\s*\(\s*msgData\s*\)\s*;\s*\r?\n", "", r)
        if new != r:
            r = new
            rc += 1
        span = find_body(r, handler)
        if span:
            fs, fe = span
            # find_body 找的是 void，这里函数是 static ROE_S32，另用一次匹配
            pass
    # 用专门的函数删除
    def drop_fn(text, handler):
        m = re.search(r"^(?:static\s+)?ROE_S32\s*\n?\s*" + re.escape(handler) + r"\s*\([^)]*\)\s*\{", text, re.M)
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
        while tail.startswith("\n") or tail.startswith("\r\n"):
            tail = tail[1:]
        return text[:start] + tail, True

    for _, handler in pairs:
        r, ok = drop_fn(r, handler)
        if ok:
            rf += 1
    RECV.write_text(r, encoding="utf-8")
    print(f"  recv.c 删 case {rc} 条, handler {rf} 个, 现在 {len(r.splitlines())} 行")
    return 0


if __name__ == "__main__":
    sys.exit(main())

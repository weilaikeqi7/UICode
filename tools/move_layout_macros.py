"""把播放列表版面常量从协议副本移到界面头文件。

这些宏（每页条数、缩略图行列数）是界面布局参数，放在
protocol/ipcMsgQue4UiTypeCommon.h 里属于放错位置；删掉协议副本里的
Response/Request 两个头之后，ui_playlist_thumb.c 就拿不到它们了。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c")
COMMON = ROOT / "protocol/ipcMsgQue4UiTypeCommon.h"
PL_HEAD = ROOT / "business/app/ui_playlist.h"

MACROS = ["UI_MEDIA_PAGE_ROWS_TABLE", "UI_MAX_MEDIA_FILE_NUM_THUMB_PAGE",
          "UI_MAX_MEDIA_FILE_NUM_PER_PAGE", "UI_MEDIA_THUMB_COLUMNS", "UI_MEDIA_THUMB_ROWS"]

NEW_BLOCK = """
/*
 * 播放列表版面常量（界面布局，与协议无关）。
 *
 * 原先定义在 protocol/ipcMsgQue4UiTypeCommon.h 里，属于放错位置：
 * 协议副本只该描述报文，版面跟着界面走。
 *
 * 注意别再定义 UI_MAX_MEDIA_FILE_NUM_ONE_PAGE —— 共享的
 * ui/ipc/protocol/protocol.h 用这个名字表示「报文单页容量」（12），
 * 同名会让取值依赖 include 顺序。所以表格页容量叫 UI_MEDIA_PAGE_ROWS_TABLE。
 */
#define UI_MEDIA_PAGE_ROWS_TABLE         10
#define UI_MAX_MEDIA_FILE_NUM_THUMB_PAGE 12
#define UI_MAX_MEDIA_FILE_NUM_PER_PAGE   12

/* 缩略图网格 4 列 x 3 行。 */
#define UI_MEDIA_THUMB_COLUMNS 4
#define UI_MEDIA_THUMB_ROWS    3
"""


def main():
    lines = COMMON.read_text(encoding="utf-8", errors="replace").split("\n")
    out = []
    removed = 0
    for ln in lines:
        if any(re.match(r"\s*#define\s+" + m + r"\b", ln) for m in MACROS):
            removed += 1
            continue
        out.append(ln)
    text = "\n".join(out)

    # 把「播放列表每页条数」那段注释也删掉（它现在描述的是已移走的宏）
    text = re.sub(r"/\*\n \* 播放列表每页条数.*?\*/\n", "", text, flags=re.S)
    # 缩略图网格那行注释
    text = re.sub(r"/\* 缩略图网格的列数/行数（4x3）。 \*/\n", "", text)

    COMMON.write_text(text, encoding="utf-8")
    print(f"  协议副本移除 {removed} 个宏定义")

    head = PL_HEAD.read_text(encoding="utf-8", errors="replace")
    anchor = '#include "ui/ipc/protocol/response_types.h"'
    if anchor not in head:
        print("!!! ui_playlist.h 锚点未找到")
        return 1
    head = head.replace(anchor, anchor + "\n" + NEW_BLOCK, 1)
    PL_HEAD.write_text(head, encoding="utf-8")
    print("  已写入 ui_playlist.h")

    left = [m for m in MACROS if re.search(r"#define\s+" + m + r"\b", COMMON.read_text(encoding="utf-8"))]
    print(f"  协议副本残留: {left if left else '无'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

"""把 set_range_data 从 RG26C 的嵌套结构改成读共享层的扁平字段。

RG26C  RangeCompletedData_st{ objNum, isGnssValid, basicData[2]{distance, gnssBasic{...}} }
共享层 UiNotificationRangeData{ targetCount, hasLocation, first*, last* }
两者载荷都是 68 字节且顺序一一对应（2 + 33 + 33）。
"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/business/app/msgNotify.c")
HDR = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/business/app/msgNotify.h")

FUNC = "set_range_data"
OLD_T = "RangeCompletedData_st*"
NEW_T = "const UiNotificationRangeData*"

# 先长后短，避免前缀互相吃掉
FIELDS = [
    ("rangeData->basicData[0].gnssBasic.gaussData.gaussY", "rangeData->firstGaussY"),
    ("rangeData->basicData[0].gnssBasic.gaussData.gaussX", "rangeData->firstGaussX"),
    ("rangeData->basicData[0].gnssBasic.longtitude", "rangeData->firstLongitude"),
    ("rangeData->basicData[0].gnssBasic.latitude", "rangeData->firstLatitude"),
    ("rangeData->basicData[0].gnssBasic.altitude", "rangeData->firstAltitude"),
    ("rangeData->basicData[0].gnssBasic.gaussCode", "rangeData->firstGaussZone"),
    ("rangeData->basicData[0].distance", "rangeData->firstDistance"),
    ("rangeData->basicData[1].gnssBasic.gaussData.gaussY", "rangeData->lastGaussY"),
    ("rangeData->basicData[1].gnssBasic.gaussData.gaussX", "rangeData->lastGaussX"),
    ("rangeData->basicData[1].gnssBasic.longtitude", "rangeData->lastLongitude"),
    ("rangeData->basicData[1].gnssBasic.latitude", "rangeData->lastLatitude"),
    ("rangeData->basicData[1].gnssBasic.altitude", "rangeData->lastAltitude"),
    ("rangeData->basicData[1].gnssBasic.gaussCode", "rangeData->lastGaussZone"),
    ("rangeData->basicData[1].distance", "rangeData->lastDistance"),
    ("rangeData->objNum", "rangeData->targetCount"),
    ("rangeData->isGnssValid", "rangeData->hasLocation"),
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

    if OLD_T not in body:
        print(f"!!! 没有 {OLD_T}")
        return 1
    body = body.replace(OLD_T, NEW_T, 1)

    total = 0
    for old_f, new_f in FIELDS:
        n = body.count(old_f)
        if n:
            body = body.replace(old_f, new_f)
            total += n
            print(f"  {old_f:52} -> {new_f:28} ({n})")

    # 检查残留
    for bad in ("basicData", "objNum", "isGnssValid", "gnssBasic"):
        if bad in body:
            print(f"!!! 残留 {bad}")

    text = text[:s] + body + text[e:]
    SRC.write_text(text, encoding="utf-8")
    print(f"\n共替换 {total} 处")

    h = HDR.read_text(encoding="utf-8", errors="replace")
    old_decl = f"void {FUNC}(RangeCompletedData_st* rangeData);"
    new_decl = f"void {FUNC}({NEW_T} rangeData);"
    if old_decl not in h:
        print(f"!!! 头文件未找到声明: {old_decl}")
        return 1
    HDR.write_text(h.replace(old_decl, new_decl), encoding="utf-8")
    print("头文件声明已更新")
    return 0


if __name__ == "__main__":
    sys.exit(main())

"""把最后 3 个 setter 换成共享层类型（依据 9341 平台协议文档）。

文档结论（第 21 轮核对）：
  设备自检信息（0x02070002）：状态 + 7 项 + reserved   = 9 字节
  外设实时信息（0x02070003）：SD比例 + 外接电源 + 电量 + SD容量(F32) = 7 字节
  卫星定位数据（0x02090200）：质量 + 卫星数 + 带号 + X(8) + Y(8) + 经度 + 纬度 + 海拔 = 31 字节

RG26C 原有副本三项都过时，这里按共享层（= 文档）改写。

  SelfTestInfo_st{isShow, testStatus[7]}          -> UiNotificationPeripheralSelfTestInfo{selfCheckState, selfItem[7], reserved}
  VccVolData_st{sdCardLeftVol, isAc, vccLevel}    -> UiNotificationPeripheralRealTimeInfo{sdPercent, externalPower, batteryPercent, sdAvailableGB}
  GnssCompletedData_st{quality, satNum, basicData.{longtitude,latitude,altitude,gaussCode,gaussData.{gaussX,gaussY}}}
      -> UiNotificationGnssData{valid, satelliteCount, gaussZone, gaussX, gaussY, longitude, latitude, altitude}
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c")
C = ROOT / "business/app/msgNotify.c"
H = ROOT / "business/app/msgNotify.h"

PATCHES = [
    ("set_self_data", "SelfTestInfo_st*", "const UiNotificationPeripheralSelfTestInfo*", [
        ("selfTestData->isShow", "selfTestData->selfCheckState"),
        ("selfTestData->testStatus[", "selfTestData->selfItem["),
    ]),
    ("set_state_data", "VccVolData_st*", "const UiNotificationPeripheralRealTimeInfo*", [
        ("vccVolData->isAc", "vccVolData->externalPower"),
        ("vccVolData->vccLevel", "vccVolData->batteryPercent"),
        ("vccVolData->sdCardLeftVol", "vccVolData->sdPercent"),
    ]),
    ("set_gnss_data", "GnssCompletedData_st*", "const UiNotificationGnssData*", [
        ("gnss_data->basicData.gaussData.gaussY", "gnss_data->gaussY"),
        ("gnss_data->basicData.gaussData.gaussX", "gnss_data->gaussX"),
        ("gnss_data->basicData.longtitude", "gnss_data->longitude"),
        ("gnss_data->basicData.latitude", "gnss_data->latitude"),
        ("gnss_data->basicData.altitude", "gnss_data->altitude"),
        ("gnss_data->basicData.gaussCode", "gnss_data->gaussZone"),
        ("gnss_data->quality", "gnss_data->valid"),
        ("gnss_data->satNum", "gnss_data->satelliteCount"),
    ]),
]


def func_span(text, name):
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
    text = C.read_text(encoding="utf-8", errors="replace")
    for name, old_t, new_t, fields in PATCHES:
        span = func_span(text, name)
        if span is None:
            print(f"  !!! 未找到 {name}")
            continue
        s, e = span
        body = text[s:e]
        if old_t not in body:
            print(f"  !!! {name} 没有类型 {old_t}")
            continue
        body = body.replace(old_t, new_t, 1)
        total = 0
        for old_f, new_f in fields:
            n = body.count(old_f)
            body = body.replace(old_f, new_f)
            total += n
        text = text[:s] + body + text[e:]
        print(f"  {name:18} -> {new_t:52} 字段 {total}")

        for bad in ("isShow", "testStatus", "isAc", "vccLevel", "sdCardLeftVol",
                    "basicData", "->quality", "->satNum"):
            if bad in body:
                print(f"      !!! 残留 {bad}")
    C.write_text(text, encoding="utf-8")

    h = H.read_text(encoding="utf-8", errors="replace")
    for name, old_t, new_t, _ in PATCHES:
        pat = re.compile(r"(void\s+" + re.escape(name) + r"\s*\()" + re.escape(old_t.rstrip("*")) + r"\s*\*")
        h, n = pat.subn(lambda m: m.group(1) + new_t, h)
        print(f"  头文件 {name}: {'已更新' if n else '未找到声明'}")
    H.write_text(h, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())

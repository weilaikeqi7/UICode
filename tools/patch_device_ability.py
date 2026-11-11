"""把 set_perpheral_data 的参数换成共享层的 UiNotificationDeviceAbility。

RG26C NotifyPeripherals_st 与共享层 UiNotificationDeviceAbility 都是 18 个 U8，
顺序一一对应，仅命名不同。函数体实际只用 3 个字段：
  fusionStatus -> mcfVideoInputCount
  gns          -> gnssCount
  holder       -> panTiltCount
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
SRC = ROOT / "ui/product/rg26c/business/app/msgNotify.c"
HDR = ROOT / "ui/product/rg26c/business/app/msgNotify.h"
SIM = ROOT / "ui/product/rg26c/simulator.c"

FUNC = "set_perpheral_data"
OLD_T = "NotifyPeripherals_st*"
NEW_T = "const UiNotificationDeviceAbility*"
FIELDS = [
    ("Peripherals->fusionStatus", "Peripherals->mcfVideoInputCount"),
    ("Peripherals->gns", "Peripherals->gnssCount"),
    ("Peripherals->holder", "Peripherals->panTiltCount"),
]


def func_span(text, name, kind="void"):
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
    span = func_span(text, FUNC)
    if span is None:
        print("!!! 未找到函数")
        return 1
    s, e = span
    body = text[s:e]
    if OLD_T not in body:
        print("!!! 类型不符")
        return 1
    body = body.replace(OLD_T, NEW_T, 1)
    for old, new in FIELDS:
        n = body.count(old)
        body = body.replace(old, new)
        print(f"  {old:32} -> {new:40} ({n})")
    text = text[:s] + body + text[e:]
    SRC.write_text(text, encoding="utf-8")
    print("  msgNotify.c 已更新")

    h = HDR.read_text(encoding="utf-8", errors="replace")
    old_decl = f"void {FUNC}(NotifyPeripherals_st* Peripherals);"
    if old_decl not in h:
        print("!!! 头文件声明未找到")
        return 1
    h = h.replace(old_decl, f"void {FUNC}({NEW_T} Peripherals);", 1)
    HDR.write_text(h, encoding="utf-8")
    print("  msgNotify.h 已更新")

    # 模拟器假数据：构造共享结构体
    sim = SIM.read_text(encoding="utf-8", errors="replace")
    old_block = re.search(r"static void rg26c_simulator_seed_peripherals\(void\)\s*\{.*?\n\}", sim, re.S)
    if not old_block:
        print("!!! 模拟器 seed 函数未找到")
        return 1
    new_block = """static void rg26c_simulator_seed_peripherals(void)
{
    UiNotificationDeviceAbility periph = {0};

    periph.header.version = UI_IPC_MESSAGE_VERSION;
    periph.cameraVideoInputCount = 1U;
    periph.lowLightVideoInputCount = 1U;
    periph.infraredVideoInputCount = 1U;
    periph.mcfVideoInputCount = 1U; /* 融合 */
    periph.mainDisplayCount = 1U;
    periph.audioInputCount = 1U;
    periph.audioOutputCount = 1U;
    periph.usbCount = 1U;
    periph.wifiCount = 1U;
    periph.compassCount = 1U;
    periph.gnssCount = 1U;
    periph.rangeFinderCount = 1U;
    periph.panTiltCount = 1U;

    set_perpheral_data(&periph);
}"""
    sim = sim[:old_block.start()] + new_block + sim[old_block.end():]
    SIM.write_text(sim, encoding="utf-8")
    print("  模拟器假数据已改用共享结构体")
    return 0


if __name__ == "__main__":
    sys.exit(main())

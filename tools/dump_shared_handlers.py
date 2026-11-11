"""列出 14 个「只更新 g_app、不发事件」的共享通知 handler 的实现体。"""

import re
import sys
from pathlib import Path

IPC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/ipc")

TARGETS = [
    "UiIpcHandleNotificationObserveMode",
    "UiIpcHandleNotificationGnssData",
    "UiIpcHandleNotificationRangeCountdown",
    "UiIpcHandleNotificationCompassCalibrationScore",
    "UiIpcHandleNotificationResourcePathInfo",
    "UiIpcHandleNotificationPanTiltHorizontalAngle",
    "UiIpcHandleNotificationPanTiltVerticalAngle",
    "UiIpcHandleNotificationPanTiltHorizontalRunningStatus",
    "UiIpcHandleNotificationPanTiltVerticalRunningStatus",
    "UiIpcHandleNotificationDeviceAbility",
    "UiIpcHandleNotificationDeviceInitConfig",
    "UiIpcHandleNotificationPeripheralBatteryInfo",
    "UiIpcHandleNotificationPanTiltOperateInfo",
    "UiIpcHandleNotificationMainDisplayStatus",
]


def bodies():
    out = {}
    for c in IPC.rglob("*.c"):
        text = c.read_text(encoding="utf-8", errors="replace")
        for name in TARGETS:
            m = re.search(r"ROE_S32\s+" + re.escape(name) + r"\s*\([^)]*\)\s*\{", text)
            if not m:
                continue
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
            out[name] = (c.name, text[start:i + 1])
    return out


def main():
    b = bodies()
    for name in TARGETS:
        if name not in b:
            print(f"### {name}  —— 未找到")
            continue
        fname, body = b[name]
        lines = [l for l in body.split("\n")]
        print(f"### {name}   [{fname}, {len(lines)} 行]")
        for l in lines:
            print(f"    {l.rstrip()}")
        print()


if __name__ == "__main__":
    sys.exit(main())

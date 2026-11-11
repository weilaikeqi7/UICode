"""从 recv.c 中删除已经迁移到共享分发的报文 case 与对应 handler 函数。"""

import re
import sys
from pathlib import Path

SRC = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/ipc/recv.c")

# (报文类型, handler 函数名)
MIGRATED = [
    ("MSG_4_NOTIFY_COMPASS_DATA", "handleCompassDataNotify"),
    ("MSG_4_NOTIFY_CAPTURE_STATUS", "handleSnapDataNotify"),
    ("MSG_4_NOTIFY_RECORD_STATUS", "handleRecordDataNotify"),
    ("MSG_4_NOTIFY_RANGE_FINDER_STATUS", "handleRangeStatusDataNotify"),
    ("MSG_4_NOTIFY_VIDEO_ZOOM_INFO", "handleCameraZoomDataNotify"),
    ("MSG_4_NOTIFY_INFRARED_BAD_PIXEL_THRESHOLD", "handleBadPointThreshold"),
    ("MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM", "handleBadPointNum"),
    ("MSG_4_NOTIFY_DIALOG_BOX_DISP", "handleDialogBoxDataNotify"),
    ("MSG_4_NOTIFY_MAIN_MENU_OPERATE", "handleMenuDataNotify"),
    ("MSG_4_NOTIFY_KEY_EVENT_INFO", "handleButtonDataNotify"),
    ("MSG_4_NOTIFY_RANGE_DATA", "handleRangeDataNotify"),
    ("MSG_4_NOTIFY_MAGNETIC_DECLINATION", "handleMagneticDeclinationData4Notify"),
    ("MSG_4_REQ_RES_GET_WIFI_INFO", "handleGainWifiInfoResponse"),
    ("MSG_4_NOTIFY_DEVICE_ABILITY", "handlePeripheralsAbility"),
    ("MSG_4_REQ_RES_RESTORE_FACTORY_SETTING", "handleResetResponse"),
    ("MSG_4_REQ_RES_FORMAT_DISK_PARTITION", "handleFormatResponse"),
    ("MSG_4_REQ_RES_WIFI_SWITCH", "handleWifiSwitchAdjustResponse"),
    ("MSG_4_REQ_RES_RANGE_FINDER_OPERATE", "handleRangeSwitchAdjustResponse"),
    ("MSG_4_REQ_RES_GET_VERSION_INFO", "handleGainVersionResponse"),
    ("MSG_4_NOTIFY_OBSERVE_MODE", "handleModeNotify"),
    ("MSG_4_NOTIFY_RANGE_COUNT_DOWN", "handleCountdownDataNotify"),
    ("MSG_4_NOTIFY_RESOURCE_PATH_INFO", "handlePathDataNotify"),
]


def remove_function(text, name):
    """删除 void/ROE_S32 形式的函数定义（含前置返回类型行）。"""
    pat = re.compile(
        r"(?m)^[ \t]*(?:static\s+)?(?:ROE_S32|void)\s*\n?[ \t]*" + re.escape(name) + r"\s*\([^)]*\)\s*\{"
    )
    m = pat.search(text)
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
    end = i + 1
    # 吃掉紧随其后的空行
    while end < len(text) and text[end] in "\r\n":
        end += 1
    return text[:start] + text[end:], True


def main():
    text = SRC.read_text(encoding="utf-8", errors="replace")
    removed_cases = removed_funcs = 0

    for msg, handler in MIGRATED:
        # 删 case 行
        new = re.sub(r"(?m)^[ \t]*case\s+" + re.escape(msg) + r"\s*:\s*return\s+" + re.escape(handler) + r"\s*\(\s*msgData\s*\)\s*;\s*\r?\n",
                     "", text)
        if new != text:
            text = new
            removed_cases += 1
        else:
            print(f"  !!! 未找到 case: {msg}")

        text, ok = remove_function(text, handler)
        if ok:
            removed_funcs += 1
        else:
            print(f"  !!! 未找到函数: {handler}")

    SRC.write_text(text, encoding="utf-8")
    print(f"删除 case {removed_cases} 条, 删除函数 {removed_funcs} 个")
    print(f"recv.c 现在 {len(text.splitlines())} 行")


if __name__ == "__main__":
    sys.exit(main())

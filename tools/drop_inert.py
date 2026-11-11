"""删除 recv.c 中 36 条「纯空转」响应/通知分发，改由共享层处理。

这些 handler 体内只有强转和 return，没有任何 set_/赋值副作用，
放着只是让产品继续接管、阻止共享层统计与 g_app 更新。
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
RECV = ROOT / "ui/product/rg26c/ipc/recv.c"
INTEROP = ROOT / "ui/product/rg26c/ipc/interop.c"

INERT = [
    ("MSG_4_NOTIFY_PANTILT_HORIZONTAL_ANGLE", "handlePantiltHorizontalAngle"),
    ("MSG_4_NOTIFY_PANTILT_VERTICAL_ANGLE", "handlePantiltVerticalAngle"),
    ("MSG_4_REQ_RES_LOG_IN_OUT", "handleRegisterResponse"),
    ("MSG_4_REQ_RES_EXIT_MENU_MODE", "handleExitMenuResponse"),
    ("MSG_4_REQ_RES_SET_SYSTEM_TIME", "handleSetSystemTimeResponse"),
    ("MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING", "handleModeAndReticleDataRes"),
    ("MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING", "handleDayNightAdjustResponse"),
    ("MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH", "handleRecognitionSwitchAdjustResponse"),
    ("MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST", "handleCameraBrightnessAdjustResponse"),
    ("MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST", "handleInfraredBrightnessAdjustResponse"),
    ("MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST", "handleCameraContrastAdjustResponse"),
    ("MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST", "handleInfraredContrastAdjustResponse"),
    ("MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH", "handleFogSwitchAdjustResponse"),
    ("MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST", "handleFogIntensityAdjustResponse"),
    ("MSG_4_REQ_RES_COMPASS_SWITCH", "handleCompassSwitchAdjustResponse"),
    ("MSG_4_REQ_RES_COMPASS_START_CALIBRATION", "handleCompassStartCalibrationResponse"),
    ("MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION", "handleCompassStopCalibrationResponse"),
    ("MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION", "handleCompassSetMagneticDeclinationResponse"),
    ("MSG_4_REQ_RES_COMPASS_SAVE_CONFIG", "handleCompassSaveConfigResponse"),
    ("MSG_4_REQ_RES_GNSS_SWITCH", "handleGnssSwitchAdjustResponse"),
    ("MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING", "handleGnssSystemAdjustResponse"),
    ("MSG_4_REQ_RES_GNSS_COORDINATE_SYSTEM_SWITCHING", "handleCoordinateSystemAdjustResponse"),
    ("MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING", "handlePseudcolorModeAdjustResponse"),
    ("MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE", "handlePlayNextPriorMediaFileResponse"),
    ("MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST", "handleRangeFrequencyAdjustResponse"),
    ("MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST", "handleRangeTimeSetAdjustResponse"),
    ("MSG_4_REQ_RES_PIP_SWITCH", "handlePipSwitchAdjustResponse"),
    ("MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH", "handleExtendDisplaySwitchAdjustResponse"),
    ("MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST", "handleOledBrightnessAdjustResponse"),
    ("MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST", "handleOledContrastAdjustResponse"),
    ("MSG_4_REQ_RES_VIDEO_ZOOM", "handleZoomAdjustResponse"),
    ("MSG_4_REQ_RES_SHUTDOWN", "handleShutdownResponse"),
    ("MSG_4_REQ_RES_EXIT_DIALOG_BOX", "handleDialogBoxExitResponse"),
    ("MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST", "handlePlayBackExitResponse"),
    ("MSG_4_REQ_RES_PANTILT_MOVING_CONTROL", "handlePantiltMoveControlResponse"),
    ("MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST", "handlePantiltSpeedControlResponse"),
]


def func_span(text, name):
    m = re.search(r"^(?:static\s+)?ROE_S32\s*\n?\s*" + re.escape(name) + r"\s*\([^)]*\)\s*\{", text, re.M)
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
    text = RECV.read_text(encoding="utf-8", errors="replace")
    removed_c = removed_f = 0

    for msg, handler in INERT:
        new = re.sub(r"(?m)^[ \t]*case\s+" + re.escape(msg) + r"\s*:\s*return\s+" + re.escape(handler)
                     + r"\s*\(\s*msgData\s*\)\s*;\s*\r?\n", "", text)
        if new != text:
            text = new
            removed_c += 1

    # 二次遍历删函数（同一函数可能被多个 case 引用，先删 case 再删函数）
    seen = set()
    for _, handler in INERT:
        if handler in seen:
            continue
        seen.add(handler)
        span = func_span(text, handler)
        if span:
            s, e = span
            tail = text[e:]
            while tail.startswith("\n") or tail.startswith("\r\n"):
                tail = tail[1:]
            text = text[:s] + tail
            removed_f += 1

    RECV.write_text(text, encoding="utf-8")
    print(f"recv.c: 删除 case {removed_c} 条, handler {removed_f} 个, 现在 {len(text.splitlines())} 行")

    # interop.c 追加让位清单
    it = INTEROP.read_text(encoding="utf-8", errors="replace")
    labels = "".join(f"    case {msg}:\n" for msg, _ in INERT)
    anchor = "    case MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO:\n        return 1;"
    if anchor not in it:
        print("!!! interop.c 锚点未找到")
        return 1
    it = it.replace(anchor, "    case MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO:\n" + labels + "        return 1;", 1)
    INTEROP.write_text(it, encoding="utf-8")
    print(f"interop.c: 追加 {len(INERT)} 条让位类型")
    return 0


if __name__ == "__main__":
    sys.exit(main())

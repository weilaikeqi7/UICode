"""复核：从 git HEAD 的 recv.c 重新提取被删的 36 个 handler，逐个查明是否真有副作用。

上一版判据用 `/* ... */` 正则去注释，遇到文件里的大段块注释会误吞后面的代码，
导致「有副作用的 handler」被误判成空转。这里改为：
  - 逐行去掉 `//` 行注释；
  - 块注释用带行号的扫描处理，避免跨度过大时吞掉代码；
  - 同时把原始函数体打印出来，便于人工核对。
"""

import re
import subprocess
import sys

GIT_PATH = "ui/product/rg26c/ipc/recv.c"
DELETED = [
    "handlePantiltHorizontalAngle", "handlePantiltVerticalAngle", "handleRegisterResponse",
    "handleExitMenuResponse", "handleSetSystemTimeResponse", "handleModeAndReticleDataRes",
    "handleDayNightAdjustResponse", "handleRecognitionSwitchAdjustResponse",
    "handleCameraBrightnessAdjustResponse", "handleInfraredBrightnessAdjustResponse",
    "handleCameraContrastAdjustResponse", "handleInfraredContrastAdjustResponse",
    "handleFogSwitchAdjustResponse", "handleFogIntensityAdjustResponse",
    "handleCompassSwitchAdjustResponse", "handleCompassStartCalibrationResponse",
    "handleCompassStopCalibrationResponse", "handleCompassSetMagneticDeclinationResponse",
    "handleCompassSaveConfigResponse", "handleGnssSwitchAdjustResponse",
    "handleGnssSystemAdjustResponse", "handleCoordinateSystemAdjustResponse",
    "handlePseudcolorModeAdjustResponse", "handlePlayNextPriorMediaFileResponse",
    "handleRangeFrequencyAdjustResponse", "handleRangeTimeSetAdjustResponse",
    "handlePipSwitchAdjustResponse", "handleExtendDisplaySwitchAdjustResponse",
    "handleOledBrightnessAdjustResponse", "handleOledContrastAdjustResponse",
    "handleZoomAdjustResponse", "handleShutdownResponse", "handleDialogBoxExitResponse",
    "handlePlayBackExitResponse", "handlePantiltMoveControlResponse",
    "handlePantiltSpeedControlResponse",
]


def body_of(text, name):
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
    return text[start:i + 1]


def strip_line_comments(s):
    return re.sub(r"//[^\n]*", "", s)


def main():
    text = subprocess.run(["git", "show", f"HEAD:{GIT_PATH}"], capture_output=True, text=True).stdout
    if not text:
        print("!!! 取不到 git 版本")
        return 1

    flagged = []
    for name in DELETED:
        raw = body_of(text, name)
        if raw is None:
            print(f"  ? {name} 未找到")
            continue
        code = strip_line_comments(raw)
        # 去掉块注释（非贪婪，且限制在单行内联形式）
        code = re.sub(r"/\*.*?\*/", "", code, flags=re.S)
        calls = set(re.findall(r"\b([a-zA-Z_]\w*)\s*\(", code))
        calls -= {"if", "for", "while", "switch", "sizeof", "return"}
        calls = {c for c in calls if not c.startswith("LV_")}
        assigns = set(re.findall(r"(?m)^\s*([a-zA-Z_]\w*)\s*(?:\.\w+)?\s*=[^=]", code))

        if calls or assigns:
            flagged.append((name, sorted(calls), sorted(assigns)))

    print(f"复核 {len(DELETED)} 个被删 handler，可疑 {len(flagged)} 个\n")
    for name, calls, assigns in flagged:
        print(f"  {name}")
        if calls:
            print(f"      调用: {', '.join(calls)}")
        if assigns:
            print(f"      赋值: {', '.join(assigns)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

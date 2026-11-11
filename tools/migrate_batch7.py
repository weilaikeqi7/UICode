"""批量完成 7 个通知的接收侧迁移：

1) msgNotify.c/.h：setter 参数换成共享层结构体，字段按语义重命名
2) 共享层 notification_system_device_handler.c：把 6 个空壳 handler 改成 emit，
   DeviceInitConfig 保留原有语言解析、末尾补 emit
3) recv.c：删掉对应的 case 与 handler

字段对照（都是同字节布局、仅命名不同）：
  CalibrationInfo_st {scores}          -> UiNotificationCompassCalibrationScore {score}
  NotifyGimbal_st {dir, status}        -> UiNotificationPanTiltOperateInfo {direction, state}
  NotifyOLedIInfo_st {status}          -> UiNotificationMainDisplayStatus {state}
  NotifyBtyInfo_st {type, No, bty}     -> UiNotificationPeripheralBatteryInfo {deviceType, deviceId, batteryPercent}
  NotifyGpsIndex_st {gps_index,...}    -> UiNotificationDeviceInitConfig {satelliteSystem,...}
  NotifyHolderRun_st {runStatus}       -> UiNotificationPanTilt{Horizontal,Vertical}RunningStatus {state}
"""

import re
import sys
from pathlib import Path

ROOT = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode")
NOTIFY_C = ROOT / "ui/product/rg26c/business/app/msgNotify.c"
NOTIFY_H = ROOT / "ui/product/rg26c/business/app/msgNotify.h"
SYS_HANDLER = ROOT / "ui/ipc/notifications/notification_system_device_handler.c"
RECV = ROOT / "ui/product/rg26c/ipc/recv.c"

# (函数, 旧类型, 新类型, [(旧字段, 新字段)])
SETTERS = [
    ("set_calibration_info", "CalibrationInfo_st*", "const UiNotificationCompassCalibrationScore*",
     [("calibrationData->scores", "calibrationData->score")]),
    ("set_gimbal_status", "NotifyGimbal_st*", "const UiNotificationPanTiltOperateInfo*",
     [("gimbal_info->dir", "gimbal_info->direction"), ("gimbal_info->status", "gimbal_info->state")]),
    ("set_oled_status", "NotifyOLedIInfo_st*", "const UiNotificationMainDisplayStatus*",
     [("oled_info->status", "oled_info->state")]),
    ("set_bty_info", "NotifyBtyInfo_st*", "const UiNotificationPeripheralBatteryInfo*",
     [("bty_info->type", "bty_info->deviceType"),
      ("bty_info->No", "bty_info->deviceId"),
      ("bty_info->bty", "bty_info->batteryPercent")]),
    ("set_gps_index", "NotifyGpsIndex_st*", "const UiNotificationDeviceInitConfig*",
     [("gpsIndex->gps_index", "gpsIndex->satelliteSystem")]),
    ("set_pantiltHorizontalRun_data", "NotifyHolderRun_st*", "const UiNotificationPanTiltHorizontalRunningStatus*",
     [("HolderRun->runStatus", "HolderRun->state")]),
    ("set_pantiltVerticalRun_data", "NotifyHolderRun_st*", "const UiNotificationPanTiltVerticalRunningStatus*",
     [("HolderRun->runStatus", "HolderRun->state")]),
]

# (共享 handler, 事件名, 载荷类型)；DeviceInitConfig 有真实逻辑，单独处理
EMITS = [
    ("UiIpcHandleNotificationCompassCalibrationScore", "UI_IPC_PRODUCT_EVENT_CALIBRATION_SCORE",
     "UiNotificationCompassCalibrationScore", False),
    ("UiIpcHandleNotificationPanTiltOperateInfo", "UI_IPC_PRODUCT_EVENT_PANTILT_OPERATE",
     "UiNotificationPanTiltOperateInfo", False),
    ("UiIpcHandleNotificationPanTiltHorizontalRunningStatus", "UI_IPC_PRODUCT_EVENT_PANTILT_H_RUNNING",
     "UiNotificationPanTiltHorizontalRunningStatus", False),
    ("UiIpcHandleNotificationPanTiltVerticalRunningStatus", "UI_IPC_PRODUCT_EVENT_PANTILT_V_RUNNING",
     "UiNotificationPanTiltVerticalRunningStatus", False),
    ("UiIpcHandleNotificationMainDisplayStatus", "UI_IPC_PRODUCT_EVENT_MAIN_DISPLAY_STATUS",
     "UiNotificationMainDisplayStatus", False),
    ("UiIpcHandleNotificationPeripheralBatteryInfo", "UI_IPC_PRODUCT_EVENT_BATTERY_INFO",
     "UiNotificationPeripheralBatteryInfo", False),
    ("UiIpcHandleNotificationDeviceInitConfig", "UI_IPC_PRODUCT_EVENT_DEVICE_INIT_CONFIG",
     "UiNotificationDeviceInitConfig", True),
]

# (报文类型, recv.c 里的 handler)
PRUNE = [
    ("MSG_4_NOTIFY_COMPASS_CALIBRATION_SCORE", "handleCalibrationDataNotify"),
    ("MSG_4_NOTIFY_PANTILT_OPERATE_INFO", "handleTerminalGimbalInformation"),
    ("MSG_4_NOTIFY_PANTILT_HORIZONTAL_RUNNING_STATUS", "handlePantiltHorizontalRun"),
    ("MSG_4_NOTIFY_PANTILT_VERTICAL_RUNNING_STATUS", "handlePantiltVerticalRun"),
    ("MSG_4_NOTIFY_MAIN_DISPLAY_STATUS", "handleOledScreenInformation"),
    ("MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO", "handleBtyInformation"),
    ("MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO", "handleGpsSystem"),
]

STUB_BODY = "    return msgData != NULL ? ROE_SUCCESS : ROE_FAILURE;\n"


def func_span(text, name):
    m = re.search(r"\b(?:\w+\s+)?\*?" + re.escape(name) + r"\s*\([^)]*\)\s*\{", text)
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


def patch_setters():
    text = NOTIFY_C.read_text(encoding="utf-8", errors="replace")
    hdr = NOTIFY_H.read_text(encoding="utf-8", errors="replace")

    for name, old_t, new_t, fields in SETTERS:
        span = func_span(text, name)
        if span is None:
            print(f"  !!! msgNotify.c 未找到 {name}")
            continue
        s, e = span
        body = text[s:e]
        if old_t not in body:
            print(f"  !!! {name} 无类型 {old_t}")
            continue
        body = body.replace(old_t, new_t, 1)
        n_total = 0
        for old_f, new_f in fields:
            n = body.count(old_f)
            body = body.replace(old_f, new_f)
            n_total += n
        text = text[:s] + body + text[e:]
        print(f"  {name:32} {old_t:22} -> {new_t:48} 字段 {n_total} 处")

        old_decl = f"void {name}({old_t}"
        if old_decl in hdr:
            hdr = hdr.replace(old_decl, f"void {name}({new_t}", 1)
        else:
            print(f"  !!! 头文件未找到 {name} 的声明")

    NOTIFY_C.write_text(text, encoding="utf-8")
    NOTIFY_H.write_text(hdr, encoding="utf-8")


def patch_handlers():
    text = SYS_HANDLER.read_text(encoding="utf-8", errors="replace")
    for name, event, payload, append_only in EMITS:
        span = func_span(text, name)
        if span is None:
            print(f"  !!! handler 未找到 {name}")
            continue
        s, e = span
        body = text[s:e]

        if append_only:
            anchor = "    return ROE_SUCCESS;\n}"
            if anchor not in body:
                print(f"  !!! {name} 结构不符，跳过")
                continue
            emit = (f"    ui_ipc_product_port_emit({event},\n"
                    f"                             (const {payload} *)msgData);\n")
            body = body.replace(anchor, emit + anchor, 1)
        else:
            if STUB_BODY not in body:
                print(f"  !!! {name} 不是空壳，跳过")
                continue
            new_body = ("{\n"
                        "    if(msgData == NULL) return ROE_FAILURE;\n"
                        f"    ui_ipc_product_port_emit({event},\n"
                        f"                             (const {payload} *)msgData);\n"
                        "    return ROE_SUCCESS;\n"
                        "}")
            # 用新函数体替换整个 span 的 { ... }
            brace = text.index("{", s)
            body = new_body
            e = brace + 1
            depth, i = 0, brace
            while i < len(text):
                if text[i] == "{":
                    depth += 1
                elif text[i] == "}":
                    depth -= 1
                    if depth == 0:
                        break
                i += 1
            text = text[:s] + text[s:brace] + body + text[i + 1:]
            print(f"  handler {name:52} 已补 emit")
            continue

        text = text[:s] + body + text[e:]
        print(f"  handler {name:52} 已补 emit")

    SYS_HANDLER.write_text(text, encoding="utf-8")


def prune():
    text = RECV.read_text(encoding="utf-8", errors="replace")
    rc = rf = 0
    for msg, handler in PRUNE:
        new = re.sub(r"(?m)^[ \t]*case\s+" + re.escape(msg) + r"\s*:\s*return\s+" + re.escape(handler)
                     + r"\s*\(\s*msgData\s*\)\s*;\s*\r?\n", "", text)
        if new != text:
            text = new
            rc += 1
        span = func_span(text, handler)
        if span:
            s, e = span
            # 连同前面的返回类型行一起删
            line_start = text.rfind("\n", 0, s)
            head = text[:line_start + 1]
            tail = text[e:]
            while tail.startswith("\n") or tail.startswith("\r\n"):
                tail = tail[1:]
            text = head + tail
            rf += 1
    RECV.write_text(text, encoding="utf-8")
    print(f"  recv.c 删 case {rc} 条, handler {rf} 个, 现在 {len(text.splitlines())} 行")


def main():
    print("=== 1) setter 改造 ===")
    patch_setters()
    print("\n=== 2) 共享层补 emit ===")
    patch_handlers()
    print("\n=== 3) 裁剪 recv.c ===")
    prune()
    return 0


if __name__ == "__main__":
    sys.exit(main())

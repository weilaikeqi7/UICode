"""10 hud：26 条通知逐条注入验证，核对 STATE_DUMP、HUD 文本更新与界面空间几何。"""

import geo
import link

NAME = "10 hud"
ARGS = []


def run(env):
    # ---- 1. 设备能力：全量外设 ----
    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "lowLightVideoInputCount": 1, "infraredVideoInputCount": 1,
        "mcfVideoInputCount": 1, "mainDisplayCount": 1, "wifiCount": 1,
        "compassCount": 1, "gnssCount": 1, "rangeFinderCount": 1, "panTiltCount": 1,
    })
    state = env.state()
    env.check("ability hot icons", state.get("top_icon_count", 0) == 12, state)

    # ---- 2. 初始化配置：切换语言（含阿语 RTL 再切回中文）----
    env.notify("UiNotificationDeviceInitConfig", {
        "satelliteSystem": 1, "language": 3, "hotTrackSwitch": 1, "targetRecognitionSwitch": 1,
    }, label="init config RTL(3)")
    env.audit("hud_rtl")
    env.notify("UiNotificationDeviceInitConfig", {
        "satelliteSystem": 1, "language": 0, "hotTrackSwitch": 1, "targetRecognitionSwitch": 1,
    }, label="init config ZH(0)")

    # ---- 3. 资源路径：4 段字符串 ----
    accepted, detail = env.sim.push_ipc(
        link.find_msg("MSG_4_NOTIFY_RESOURCE_PATH_INFO", exact=True),
        b"",
        ["ui/products/rg26c", "mock_thumbs", "reticle", "ui/products/rg26c/lang"],
    )
    env.check("resource paths", accepted, detail or "accepted")
    if accepted:
        env.model.covered_notify.add("MSG_4_NOTIFY_RESOURCE_PATH_INFO")
    env.state_is("lang_pack_count", 4, label="resource paths loaded 4 lang packs")

    # ---- 4. 罗盘 / 磁偏角 / 校准得分 / GNSS / 外设实时 / 外接电池 ----
    env.notify("UiNotificationCompassData", {"yaw": 45.0, "pitch": 3.25, "roll": 12.5})
    env.notify("UiNotificationInitialMagneticDeclination", {"magneticDeclination": 2.5})
    env.notify("UiNotificationCompassCalibrationScore", {"score": 255, "totalPoints": 100, "calibratedPoints": 40})
    env.notify("UiNotificationGnssData", {
        "valid": 1, "satelliteCount": 12, "gaussZone": 20, "gaussX": 4418000.5, "gaussY": 448000.25,
        "longitude": 116.39, "latitude": 39.9, "altitude": 55.5,
    })
    env.notify("UiNotificationPeripheralRealTimeInfo", {
        "sdPercent": 66, "externalPower": 1, "batteryPercent": 88, "sdAvailableGB": 42.0,
    })
    env.notify("UiNotificationPeripheralBatteryInfo", {
        "deviceType": 1, "deviceId": 0, "batteryPercent": 55,
    })

    # ---- 5. 拍摄 / 录像 / 变倍 / 观察模式 / 主显示 OLED ----
    env.notify("UiNotificationCaptureStatus", {"action": 1})
    env.notify("UiNotificationRecordStatus", {"countUpTime": 65})
    env.notify("UiNotificationVideoZoomInfo", {"zoomValue": 4.5, "precision": 1})
    env.notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
    env.notify("UiNotificationMainDisplayStatus", {"state": 1})

    # ---- 6. 坏点 / 伪彩 / 测距 / 云台 ----
    env.notify("UiNotificationInfraredBadPixelThreshold", {"minValue": 0, "maxValue": 1000, "defaultValue": 120})
    env.notify("UiNotificationInfraredBadPixelCount", {"badPixelCount": 12})
    env.notify("UiNotificationInfraredPseudoColorMode", {"mode": 2})
    env.notify("UiNotificationRangeFinderStatus", {"state": 1})
    env.notify("UiNotificationRangeData", {
        "targetCount": 2, "hasLocation": 1,
        "firstDistance": 123.4, "firstLongitude": 116.40, "firstLatitude": 39.91, "firstAltitude": 60.0,
        "firstGaussZone": 20, "firstGaussX": 4418100.0, "firstGaussY": 448100.0,
        "lastDistance": 456.8, "lastLongitude": 116.41, "lastLatitude": 39.92, "lastAltitude": 75.0,
        "lastGaussZone": 20, "lastGaussX": 4418400.0, "lastGaussY": 448400.0,
    })
    env.notify("UiNotificationRangeCountdown", {"countDown": 65})
    env.notify("UiNotificationPanTiltHorizontalRunningStatus", {"state": 1})
    env.notify("UiNotificationPanTiltVerticalRunningStatus", {"state": 0})
    env.notify("UiNotificationPanTiltOperateInfo", {"direction": 0, "state": 1})

    # ---- 7. 菜单遥控与按键事件 ----
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="menu open")
    env.state_is("top_menu_open", 1, label="menu opened by notify")
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1}, label="menu close")
    env.state_is("top_menu_open", 0, label="menu closed by notify")
    env.press_key(4, in_menu=0, label="non-menu key")

    # ---- 8. 全局弹窗（关机确认 + 测距轻提示 + 主控撤销）----
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0}, label="shutdown dialog show")
    env.state_is("dialog_mask", 2, label="shutdown dialog bit set")
    env.audit("hud_shutdown_dialog")
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 0}, label="range tip show")
    env.state_is("dialog_mask", 6, label="range tip bit set")
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1}, label="dialog dismiss")
    env.state_is("dialog_mask", 0, label="dialog mask cleared")
    env.model.drain_and_handle(settle=0.2)

    # ---- 9. 自检通知（selfCheckState=0 不会切走主屏或自动退出）----
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 0, "selfItem": [1, 1, 1, 1, 1, 1, 1], "reserved": 0,
    })

    # ---- 10. 核对 HUD 控件文本是否真实刷新 + 几何体检 ----
    # 先取消校准弹窗（如果前面校准通知没有弹出 window_box，此时主屏就是纯粹全点亮 HUD）
    audit = env.audit("hud_all_lit")
    nodes = audit["nodes"]
    vis_texts = [n.text for n in nodes if not n.hidden and n.text]
    env.check("HUD zoom updated", any("X4.5" in t for t in vis_texts), vis_texts[:12])
    env.check("HUD yaw updated", any("45.00" in t for t in vis_texts), vis_texts[:12])
    env.check("HUD roll updated", any("R 12.50" in t for t in vis_texts), vis_texts[:12])
    env.check("HUD sat count updated", "12" in vis_texts, vis_texts[:15])
    env.check("HUD range first updated", any("123.4m" in t for t in vis_texts), vis_texts[:20])
    env.check("HUD range last updated", any("456.8m" in t for t in vis_texts), vis_texts[:20])
    env.check("HUD record timer updated", "00:01:05" in vis_texts, vis_texts[:20])

    errors = env.sim.errors()
    env.check("no [Error] logs", not errors, errors[:2])

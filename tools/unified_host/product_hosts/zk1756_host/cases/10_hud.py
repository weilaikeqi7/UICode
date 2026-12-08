"""10 hud：ZK1756 状态栏/姿态/测距/伪彩/自检/关机确认弹窗全链路验证。"""

NAME = "10 hud"
ARGS = []


def _texts(dump):
    out = []

    def walk(nodes):
        for n in nodes:
            txt = n.get("text")
            if txt and not n.get("hidden"):
                out.append(txt)
            walk(n.get("kids", []))

    for r in dump.get("roots", []):
        walk(r.get("nodes", []))
    return out


def run(env):
    env.model.auto_reply = True
    env.model.drain_and_handle(settle=0.15)
    env.model.send_resource_paths()

    # 1. 状态栏与姿态、测距、伪彩、拍照/录像叠加通知
    env.notify("UiNotificationPeripheralRealTimeInfo", {
        "sdPercent": 42, "externalPower": 1, "batteryPercent": 88, "sdAvailableGB": 32.5,
    })
    env.notify("UiNotificationVideoZoomInfo", {"zoomValue": 4.5, "precision": 1})
    env.notify("UiNotificationInfraredPseudoColorMode", {"mode": 2})
    env.notify("UiNotificationCompassData", {"yaw": 45.0, "pitch": 3.5, "roll": -6.2})
    env.notify("UiNotificationRangeFinderStatus", {"state": 1})
    env.notify("UiNotificationRangeData", {"firstDistance": 256.4, "lastDistance": 512.8})
    env.notify("UiNotificationCaptureStatus", {"action": 1})
    env.notify("UiNotificationRecordStatus", {"countUpTime": 65})
    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1})
    env.audit("hud_all_lit")

    texts = _texts(env.sim.geo())
    env.check("HUD SD updated", any("32.5" in t for t in texts), texts[:12])
    env.check("HUD zoom updated", any("4.5" in t for t in texts), texts[:12])

    # 2. 其余 7 条订阅通知与无 UI 绑定响应逐条补齐覆盖
    env.model.send_reticle_update(())
    env.notify("UiNotificationVideoOutputFreezing", {"state": 1})
    env.notify("UiNotificationVideoOutputFreezing", {"state": 0})
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 0, "selfItem": [1, 1, 1, 1, 1, 1, 1], "reserved": 0,
    })
    env.notify("UiNotificationInfraredBadPixelThreshold", {
        "minValue": 0, "maxValue": 1000, "defaultValue": 120,
    })
    env.notify("UiNotificationInfraredBadPixelCount", {"badPixelCount": 3})
    env.notify("UiNotificationInfraredHotPixelRepairCorrection", {"value": 12})
    env.notify("UiNotificationInitialMagneticDeclination", {"magneticDeclination": 2.5})
    env.model.send_response_struct(
        "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA",
        "UiResponseWeaponSetReticleBrightness",
        {"result": 0},
    )

    # 3. 关机弹窗显示 -> 主控撤销；再弹出 -> 切焦点到 OK 确认关机 (MSG_4_REQ_RES_SHUTDOWN)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0}, label="shutdown dialog show")
    env.state_is("popup_depth", 1, label="power_off dialog pushed")
    env.audit("hud_poweroff_dialog")

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1}, label="dialog dismiss")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent EXIT_DIALOG_BOX", "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)
    env.state_is("popup_depth", 0, label="popup_depth cleared")

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0}, label="shutdown dialog show for OK")
    env.state_is("popup_depth", 1, label="power_off dialog pushed again")
    env.press_key(0, label="focus power_off OK")
    env.press_key(4, label="confirm power_off OK")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent SHUTDOWN", "MSG_4_REQ_RES_SHUTDOWN" in msgs, msgs)
    env.state_is("popup_depth", 0, label="popup_depth cleared after shutdown OK")

    errors = env.sim.errors()
    env.check("no [Error] logs", not errors, errors[:2])

"""10 hud_visibility：所有实况 HUD 显隐规则、ROE_S8 -1 不变哨兵与 Roll 菜单避让。"""

NAME = "10_hud_visibility"
ARGS = []


def run(env):
    # 1. ROE_S8 -1 无变化哨兵验证 (DeviceStatus & OsdShowSwitch)
    env.notify("UiNotificationDeviceStatus", {"wifi": 1, "bluetooth": 0, "sle": 0})
    env.notify("UiNotificationDeviceStatus", {"wifi": -1, "bluetooth": -1, "sle": -1})
    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 0})
    env.state_is("osd_all", 1, "osd_all=1")
    env.state_is("osd_datetime", 0, "osd_datetime=0")
    env.notify("UiNotificationOsdShowSwitch", {"all": -1, "datetime": -1})
    env.state_is("osd_all", 1, "osd_all=-1 preserves 1")
    env.state_is("osd_datetime", 0, "osd_datetime=-1 preserves 0")
    env.notify("UiNotificationOsdShowSwitch", {"all": 0, "datetime": 1})
    env.state_is("osd_all", 0, "osd_all=0 hides OSD")
    env.state_is("osd_datetime", 1, "osd_datetime=1 restores")
    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1})

    # 2. 测距 + 倒计时 + 录像 + 快照 + 冻结 + 低电警报
    env.notify("UiNotificationRangeFinderStatus", {"state": 1})
    env.notify("UiNotificationRangeData", {"targetCount": 2, "firstDistance": 1000.0, "lastDistance": 1240.0})
    env.notify("UiNotificationRangeCountdown", {"countDown": 58})
    env.notify("UiNotificationRecordStatus", {"countUpTime": 83})
    env.notify("UiNotificationCaptureStatus", {"action": 1})
    env.notify("UiNotificationVideoOutputFreezing", {"state": 1})
    env.notify("UiNotificationPeripheralRealTimeInfo", {
        "sdPercent": 62, "externalPower": 0, "batteryPercent": 8, "sdAvailableGB": 30.1,
    })
    st = env.state()
    env.check("lrf active + countdown 58", st["lrf_targets"] == 2 and st["lrf_countdown"] == 58, st)
    env.check("rec=1 cap=1 freeze=1 low_bat=1",
              st["rec_visible"] == 1 and st["capture_active"] == 1 and st["freeze"] == 1 and st["low_bat_visible"] == 1,
              st)

    # 关闭录制/拍照/外电恢复
    env.notify("UiNotificationRecordStatus", {"countUpTime": -1})
    env.notify("UiNotificationCaptureStatus", {"action": 0})
    env.notify("UiNotificationVideoOutputFreezing", {"state": 0})
    env.notify("UiNotificationRangeCountdown", {"countDown": 0})
    env.notify("UiNotificationPeripheralRealTimeInfo", {
        "sdPercent": 62, "externalPower": 0, "batteryPercent": 86, "sdAvailableGB": 30.1,
    })
    st2 = env.state()
    env.check("rec=0 cap=0 freeze=0 cd=0 low_bat=0",
              st2["rec_visible"] == 0 and st2["capture_active"] == 0 and st2["freeze"] == 0
              and st2["lrf_countdown"] == 0 and st2["low_bat_visible"] == 0, st2)

    # 3. 实况下 RollScale_L 可见 -> 打开 L1 菜单后必须强制隐藏 -> 关闭菜单后恢复
    env.state_is("roll_hidden", 0, "RollScale_L visible in LIVE")
    env.open_menu()
    env.state_is("drawer_visible", 1, "Drawer visible in L1")
    env.state_is("roll_hidden", 1, "RollScale_L hidden when Drawer opens")
    env.esc()
    env.state_is("page", 0, "Returned to LIVE")
    env.state_is("roll_hidden", 0, "RollScale_L restored in LIVE")

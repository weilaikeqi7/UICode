"""20 menu_and_ability：L1 10项抽屉、DeviceAbility 硬件裁剪、15色伪彩、NUC、罗盘24点校准。"""

NAME = "20_menu_and_ability"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True

    # 1. 打开 L1，默认 BS7535 全能力 10 项
    env.open_menu()
    env.state_is("drawer_rows", 10, "Full BS7535 L1 has 10 rows")

    # 2. 发送裁减版 DeviceAbility (无 LRF, 无罗盘) -> L1 裁剪为 8 项
    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
        "mainDisplayCount": 1, "extendedDisplayCount": 1, "audioInputCount": 1,
        "wifiCount": 0, "bleCount": 0, "sleCount": 0, "compassCount": 0, "rangeFinderCount": 0,
    })
    env.state_is("drawer_rows", 8, "Pruned L1 drops LRF and Compass -> 8 rows")

    # 恢复全能力
    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
        "mainDisplayCount": 1, "extendedDisplayCount": 1, "audioInputCount": 1,
        "wifiCount": 1, "bleCount": 1, "sleCount": 1, "compassCount": 1, "rangeFinderCount": 1,
    })
    env.state_is("drawer_rows", 10, "Restored L1 back to 10 rows")

    # 3. 进 02 红外伪彩 (row 1): LOCK 步进验证 15 种伪彩 (含 >= 8 的新模式)
    env.press_key(DOWN)
    env.press_key(ENTER)  # 进入 BS_PAGE_PSEUDO (3)
    env.state_is("page", 3, "Opened PseudoColor page A15")
    env.state_is("drawer_rows", 15, "A15 lists all 15 pseudo colors")
    env.press_key(ENTER)  # 进入 LOCK
    env.state_is("lock_edit", 1, "PseudoColor entered LOCK mode")
    env.press_key(DOWN)   # 0 - 1 wrap -> 14 (自定义)
    env.state_is("pseudo_color", 14, "Wrapped to pseudo_color=14 (no <8 cap)")
    handled = env.drain(0.3)
    pc_msgs = [h["fields"]["mode"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING"]
    env.check("sent pseudo_color 14 over IPC", 14 in pc_msgs, pc_msgs)
    env.press_key(ENTER)  # 退出 LOCK
    env.esc()             # 回 L1

    # 4. 进 07 罗盘姿态 (row 6) -> 24点校准 (A17)
    for _ in range(6):
        env.press_key(DOWN)
    env.press_key(ENTER)  # A10 Compass
    for _ in range(4):
        env.press_key(DOWN)
    env.press_key(ENTER)  # 开始校准 -> A17 (page=13, aux_card=2)
    env.state_is("aux_card", 2, "CalibCard visible (aux=2)")
    env.state_is("roll_hidden", 1, "Roll hidden during compass cal")
    env.state_is("pitch_hidden", 1, "Pitch hidden during compass cal")
    env.notify("UiNotificationCompassCalibrationScore", {"score": 92, "totalPoints": 24, "calibratedPoints": 24})
    env.press_key(ENTER)  # 弹 SaveCalModal
    env.state_is("popup_depth", 1, "SaveCalModal pushed")
    env.press_key(DOWN)   # focus confirm
    env.press_key(ENTER)  # 保存并结束校准
    handled = env.drain(0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent STOP_CALIBRATION", "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION" in msgs, msgs)
    env.force_close_menu()

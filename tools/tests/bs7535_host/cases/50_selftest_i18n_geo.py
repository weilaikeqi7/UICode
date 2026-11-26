"""50 selftest_i18n_geo：6项自检、全局弹窗 EXIT_DIALOG_BOX 与 中/英/俄 三语零溢出体检。"""

import _kit

NAME = "50_selftest_i18n_geo"
ARGS = []

DOWN = 1
ENTER = 4


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True

    # 1. 6项自检 (索引 0..5) 失败确认 + 恢复主屏
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 1, 2, 1, 1, 2], "reserved": 0,
    })
    env.state_is("self_test_active", 1, "SelfTest shows failure screen")
    env.state_is("popup_depth", 1, "SelfTest confirm pushed popup")
    _kit.audit_geo_clean(env, "selftest_6items")
    env.press_key(ENTER)
    env.state_is("self_test_active", 0, "SelfTest dismissed cleanly")

    # 2. 关机对话框 (dialogType=2) 与主控撤销 (dialogType=0, option=0)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})
    env.state_is("popup_depth", 1, "PowerOff modal pushed")
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 0})
    handled = env.drain(0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("dismiss sent EXIT_DIALOG_BOX", "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)
    env.state_is("popup_depth", 0, "Dialog stack empty")

    # 3. 三语 (zh=0 / en=1 / ru=2) 切换并抽样 L1 + A03 几何零溢出体检
    env.open_menu()
    for lang_id, tag in ((0, "zh"), (1, "en"), (2, "ru")):
        env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": lang_id})
        env.state_is("lang_id", lang_id, "switched lang_id=%d" % lang_id)
        _kit.audit_geo_clean(env, "l1_%s" % tag)
    env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": 0})
    env.force_close_menu()

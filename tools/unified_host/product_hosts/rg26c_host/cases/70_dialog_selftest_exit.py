"""70 dialog_selftest_exit：RG26C 自检超时退出、外置弹窗(type=1/2/4,opt=0/1)与菜单逐级/强退回归。"""

import time

import geo

NAME = "70 dialog_selftest_exit"
VARIANTS = [{"suffix": "", "args": ["-p", "1"]}]

UP = 0
DOWN = 1
ENTER = 4


def _screen_kind(env):
    dump = env.sim.geo()
    res = geo.audit_geometry(dump, canvas_w=env.canvas_w, canvas_h=env.canvas_h,
                             fb_w=env.fb_w, fb_h=env.fb_h)
    return res["screen_kind"], dump


def _visible_texts(dump):
    _, flat, _ = geo.load(dump)
    return [n.text for n in flat if not n.hidden and n.cls == "label" and n.text]


def _take_reqs(env, settle=0.25):
    handled = env.model.drain_and_handle(settle=settle)
    if handled:
        env.sim.ping()
    return [h["msg_name"] for h in handled], handled


def _switch_lang(env, lang_id):
    env.notify("UiNotificationDeviceInitConfig", {
        "satelliteSystem": 0, "targetRecognitionSwitch": 0, "language": lang_id,
    })


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.result_code = 0
    env.model.reset_media_library()
    env.model.drain_and_handle(settle=0.2)

    # 1. 开机进自检屏(in-progress)：收到 DIALOG_BOX_DISP(0,1) 立即退回主屏并回发 EXIT_DIALOG_BOX
    env.state_is("dialog_mask", 1, label="boot selftest sets RG_DLG_LAYER_SELFTEST")
    sk, _ = _screen_kind(env)
    env.check("boot selftest screen visible", sk == "self_test", sk)

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    env.state_is("dialog_mask", 0, label="DIALOG_BOX_DISP(0,1) clears selftest mask")
    sk, _ = _screen_kind(env)
    env.check("DIALOG_BOX_DISP(0,1) exits in-progress selftest to osd", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("in-progress selftest dismiss sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 2. 边界 [2,2,2,1,0,0,0] sum==7 但非全正常：切到自检屏并亮确认按钮，不可误判 1s 通过
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [2, 2, 2, 1, 0, 0, 0], "reserved": 0,
    })
    env.state_is("dialog_mask", 1, label="boundary [2,2,2,1,0,0,0] keeps selftest active")
    env.state_is("focused", 1, label="boundary abnormal focuses confirm_box")
    sk, _ = _screen_kind(env)
    env.check("boundary abnormal shows self_test screen", sk == "self_test", sk)
    env.press_key(ENTER)
    env.state_is("dialog_mask", 0, label="ENTER clears boundary selftest")
    sk, _ = _screen_kind(env)
    env.check("ENTER returns from boundary selftest to osd", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("boundary selftest confirm sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 3. 复现 60s 超时双通知：先 MAIN_MENU_OPERATE(0,1)，再 DIALOG_BOX_DISP(0,1)
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 2, 1, 2, 2, 2], "reserved": 0,
    })
    env.state_is("dialog_mask", 1, label="abnormal selftest mask=1")
    env.state_is("focused", 1, label="abnormal selftest focused")

    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    env.state_is("dialog_mask", 1, label="MAIN_MENU_OPERATE(0,1) preserves selftest mask")
    env.state_is("focused", 1, label="MAIN_MENU_OPERATE(0,1) preserves selftest confirm focus")
    sk, _ = _screen_kind(env)
    env.check("MAIN_MENU_OPERATE(0,1) keeps self_test visible", sk == "self_test", sk)

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    env.state_is("dialog_mask", 0, label="60s DIALOG_BOX_DISP(0,1) clears selftest mask")
    sk, _ = _screen_kind(env)
    env.check("60s DIALOG_BOX_DISP(0,1) restores osd", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("60s DIALOG_BOX_DISP(0,1) sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    env.state_is("top_menu_open", 1, label="menu opens normally after 60s timeout")
    before = env.state().get("hot_index")
    env.press_key(DOWN)
    after = env.state().get("hot_index")
    env.check("keys still move focus after 60s timeout", before != after, "%s -> %s" % (before, after))
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    _take_reqs(env)

    # 4. 仅收 MAIN_MENU_OPERATE(0,1) 后按 ENTER 仍可手动退自检
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 2, 1, 2, 2, 2], "reserved": 0,
    })
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    env.press_key(ENTER)
    env.state_is("dialog_mask", 0, label="ENTER still exits selftest after menu close notify")
    sk, _ = _screen_kind(env)
    env.check("osd restored after manual selftest exit", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("manual selftest exit sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 5. dialogType=1 (正在关机)：按键无法关闭、多语无溢出、option=0 可撤销
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 1, "option": 0})
    env.state_is("dialog_mask", 8, label="dialogType=1 sets RG_DLG_LAYER_SHUTTING_DOWN")
    env.state_is("focused", 0, label="shutting down clears focus")
    env.press_key(ENTER)
    env.state_is("dialog_mask", 8, label="shutting down ignores ENTER")
    for lang_id, tag in ((0, "zh"), (1, "en"), (2, "ru"), (3, "ar")):
        _switch_lang(env, lang_id)
        res = env.audit("dlg1_" + tag, fail_on_warn=False)
        env.check("dlg1_%s no overflow" % tag,
                  len(res["parent_overflow"]) == 0 and len(res["out_of_bounds"]) == 0,
                  res["parent_overflow"] + res["out_of_bounds"])
    _switch_lang(env, 0)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 0})
    env.state_is("dialog_mask", 0, label="dialogType=0,opt=0 clears shutting down")
    msgs, _ = _take_reqs(env)
    env.check("shutting down opt=0 sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 6. 关机确认(type=2) + 测距提示(type=4) 叠加后用 option=0 逐层撤销
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 0})
    env.state_is("dialog_mask", 6, label="layered dialog_mask=6")
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 0})
    env.state_is("dialog_mask", 2, label="opt=0 pops top range tip leaving shutdown")
    env.state_is("focused", 1, label="shutdown buttons regain focus")
    msgs, _ = _take_reqs(env)
    env.check("partial pop does not send EXIT_DIALOG_BOX yet",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" not in msgs, msgs)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 0})
    env.state_is("dialog_mask", 0, label="second opt=0 clears dialog_mask")
    msgs, _ = _take_reqs(env)
    env.check("final opt=0 sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 6b. 反向叠加 4 -> 2（后弹先响应）：ENTER 取消关机留 RANGE_TIP，MAIN_MENU_OPERATE(1) 受阻塞，再 ENTER 退测距提示
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 0})
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})
    env.state_is("dialog_mask", 6, label="reverse layered dialog_mask=6")
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    env.state_is("top_menu_open", 0, label="menu_open blocked while global dialog active")
    env.press_key(ENTER)  # shutdown 默认焦点在 Cancel -> 关闭 shutdown，恢复 RANGE_TIP 焦点
    env.state_is("dialog_mask", 4, label="ENTER dismisses top shutdown leaving RANGE_TIP")
    msgs, _ = _take_reqs(env)
    env.check("partial dismiss after 4->2 does not send EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" not in msgs, msgs)
    env.press_key(ENTER)  # 关闭 RANGE_TIP
    env.state_is("dialog_mask", 0, label="second ENTER dismisses RANGE_TIP")
    msgs, _ = _take_reqs(env)
    env.check("final ENTER after 4->2 sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 6c. 后台非自检屏收到全通过自检通知，不强切屏且不误发 EXIT_DIALOG_BOX
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 1, 1, 1, 1, 1], "reserved": 0,
    })
    time.sleep(1.25)
    env.sim.ping()
    sk, _ = _screen_kind(env)
    env.check("background all-pass keeps osd screen", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("background all-pass sends no EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" not in msgs, msgs)

    # 6d. DeviceInitConfig 允许动态 language>=4 通过校验（产品层安全回退）
    env.notify("UiNotificationDeviceInitConfig", {
        "satelliteSystem": 0, "targetRecognitionSwitch": 0, "language": 4,
    })
    _switch_lang(env, 0)

    # 7. 菜单逐级退出 MAIN_MENU_OPERATE(0,0) 与回放强退 MAIN_MENU_OPERATE(0,1)
    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "lowLightVideoInputCount": 1,
        "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
        "mainDisplayCount": 1, "wifiCount": 1,
        "compassCount": 1, "gnssCount": 1, "rangeFinderCount": 1, "panTiltCount": 1,
    })
    env.notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
    env.model.send_resource_paths("ui/products/rg26c", "mock_thumbs")

    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    env.state_is("top_menu_open", 1, label="open L1")
    env.press_key(ENTER)  # L1 -> L2
    env.check("entered L2", env.state().get("menu_state", 0) != 0, env.state())
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 0})
    env.state_is("menu_state", 0, label="MAIN_MENU_OPERATE(0,0) returns L2->L1")
    env.state_is("top_menu_open", 1, label="still on L1 after first back")
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 0})
    env.state_is("top_menu_open", 0, label="second MAIN_MENU_OPERATE(0,0) closes L1")
    msgs, _ = _take_reqs(env)
    env.check("L1 back sends EXIT_MENU_MODE", "MSG_4_REQ_RES_EXIT_MENU_MODE" in msgs, msgs)

    # 进入回放列表 -> 视频播放 -> 强退 MAIN_MENU_OPERATE(0,1)
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    for _ in range(7):
        env.press_key(DOWN)
    env.press_key(ENTER)
    _take_reqs(env, settle=0.45)
    env.state_is("in_playback_list", 1, label="entered playback list")
    for _ in range(9):
        env.press_key(DOWN)
    env.press_key(ENTER)  # play mock_01.mp4
    _take_reqs(env, settle=0.35)
    env.state_is("in_video_play", 1, label="entered video play")

    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    msgs, _ = _take_reqs(env, settle=0.35)
    env.state_is("in_video_play", 0, label="force close exits video play")
    env.state_is("in_playback_list", 0, label="force close exits playback list")
    env.state_is("top_menu_open", 0, label="force close clears menu")
    sk, _ = _screen_kind(env)
    env.check("force close from video play restores osd", sk == "osd", sk)
    for req_name in (
        "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY",
        "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST",
        "MSG_4_REQ_RES_EXIT_MENU_MODE",
    ):
        env.check("force close sent " + req_name, req_name in msgs, msgs)

    errors = env.sim.errors()
    env.check("no [Error] logs", not errors, errors[:2])

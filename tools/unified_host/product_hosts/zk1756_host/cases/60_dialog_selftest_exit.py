"""60 dialog_selftest_exit：ZK1756 自检退出/60s 超时、type=1/4 外置弹窗与回放/菜单退出全路径。"""

import time

import geo

NAME = "60_dialog_selftest_exit"
VARIANTS = [{"suffix": "", "args": ["-p", "1"]}]

UP = 0     # ZK1756: UP(0) 向下 (+1)
DOWN = 1   # DOWN(1) 向上 (-1)
ENTER = 4

SELFTEST_VISIBLE_NAMES = ["Infrared", "Memory Card", "WIFI", "Range Finder", "Electronic Compass"]
SELFTEST_HIDDEN_NAMES = ["Visible Light", "Satellite Positioning"]


def _screen_kind(env):
    dump = env.sim.geo()
    res = geo.audit_geometry(dump, canvas_w=env.canvas_w, canvas_h=env.canvas_h,
                             fb_w=env.fb_w, fb_h=env.fb_h)
    return res["screen_kind"], dump


def _visible_texts(dump):
    _, flat, _ = geo.load(dump)
    return [n.text for n in flat if not n.hidden and n.cls == "label" and n.text]


def _selftest_rows(dump):
    """返回自检面板各行 (名称标签文本, 状态标签文本)，按路径顺序。"""
    _, flat, _ = geo.load(dump)
    rows = {}
    for n in flat:
        parts = n.path.split("/")
        if len(parts) == 5 and parts[:3] == ["screen", "0", "1"] and n.cls == "label":
            rows.setdefault(parts[3], {})[parts[4]] = n.text
    out = []
    for key in sorted(rows, key=lambda s: int(s)):
        item = rows[key]
        out.append((item.get("1", ""), item.get("2", "")))
    return out


def _take_reqs(env, settle=0.25):
    handled = env.model.drain_and_handle(settle=settle)
    if handled:
        env.sim.ping()
    return [h["msg_name"] for h in handled], handled


def _switch_lang(env, lang_id):
    env.notify("UiNotificationDeviceInitConfig", {"language": lang_id})


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.result_code = 0
    env.model.reset_media_library()
    env.model.drain_and_handle(settle=0.2)
    env.model.send_resource_paths()

    # 1. 开机自检未入栈(popup_depth=0)时收 DIALOG_BOX_DISP(0,1) 退回 OSD 且回发 EXIT_DIALOG_BOX
    sk, _ = _screen_kind(env)
    env.check("boot selftest screen active", sk == "self_test", sk)
    env.state_is("popup_depth", 0, label="boot selftest popup_depth=0")

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    sk, _ = _screen_kind(env)
    env.check("unpushed selftest returns to osd", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("unpushed selftest dismiss sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 2. 失败态入栈后直接切全通过 -> 必须摘除 self_test.popup 并在 1s 后自动退出切回主屏
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 2, 1, 1, 1, 1], "reserved": 0,
    })
    env.state_is("popup_depth", 1, label="fail before pass pushes selftest popup")
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 1, 1, 1, 1, 1], "reserved": 0,
    })
    env.state_is("popup_depth", 0, label="fail->pass transition detaches selftest popup")
    time.sleep(1.25)
    env.sim.ping()
    sk, _ = _screen_kind(env)
    env.check("all-pass selftest returns to osd", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("all-pass auto exit sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 3. 自检页只展示 5 项（红外/存储卡/WIFI/测距/罗盘），可见光与卫星定位不显示；
    #    边界 [2,2,2,1,0,0,0] 非全正常：判异常入栈并停留自检屏
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [2, 2, 2, 1, 0, 0, 0], "reserved": 0,
    })
    env.state_is("popup_depth", 1, label="boundary [2,2,2,1,0,0,0] pushes popup")
    sk, dump = _screen_kind(env)
    env.check("boundary abnormal shows self_test screen", sk == "self_test", sk)
    rows = _selftest_rows(dump)
    env.check("selftest shows exactly 5 items in order",
              [r[0] for r in rows] == SELFTEST_VISIBLE_NAMES, rows)
    env.check("selftest maps states of protocol items 1..5",
              [r[1] for r in rows] == ["Abnormal", "Abnormal", "Normal",
                                       "Self-check in progress", "Self-check in progress"], rows)
    visible = _visible_texts(dump)
    env.check("selftest hides removed items",
              not any(name in visible for name in SELFTEST_HIDDEN_NAMES), visible)

    # 3a. 语言切到中文：重译后仍是 5 行且不出现被移除项
    _switch_lang(env, 0)
    env.audit("selftest_zh", fail_on_warn=True)
    _, zh_dump = _screen_kind(env)
    zh_rows = _selftest_rows(zh_dump)
    zh_visible = _visible_texts(zh_dump)
    env.check("selftest zh keeps 5 rows", len(zh_rows) == 5, zh_rows)
    env.check("selftest zh hides removed items",
              not any(name in zh_visible for name in SELFTEST_HIDDEN_NAMES), zh_visible)
    _switch_lang(env, 1)

    # 3b. 仅隐藏项卫星定位异常：展示 5 项全通过 -> 不弹 Confirm，1s 后自动退回首屏
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 1, 1, 1, 1, 2], "reserved": 0,
    })
    env.state_is("popup_depth", 0, label="hidden satellite fail detaches selftest popup")
    time.sleep(1.25)
    env.sim.ping()
    sk, _ = _screen_kind(env)
    env.check("hidden satellite fail treated as all-pass", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("hidden satellite fail auto exit sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 3c. 仅隐藏项可见光异常：同样不弹 Confirm、不切自检屏
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [2, 1, 1, 1, 1, 1, 1], "reserved": 0,
    })
    env.state_is("popup_depth", 0, label="hidden visible-light fail does not push popup")
    sk, _ = _screen_kind(env)
    env.check("hidden visible-light fail stays on osd", sk == "osd", sk)

    # 3d. 重新下发边界异常，验证 Confirm 按键退出路径不变
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [2, 2, 2, 1, 0, 0, 0], "reserved": 0,
    })
    env.state_is("popup_depth", 1, label="boundary selftest re-pushed")
    env.press_key(ENTER)
    env.state_is("popup_depth", 0, label="boundary selftest dismissed by ENTER")
    sk, _ = _screen_kind(env)
    env.check("boundary selftest restores osd", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("boundary selftest sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 4. 60s 双通知超时：先 MAIN_MENU_OPERATE(0,1)，再 DIALOG_BOX_DISP(0,1)
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 2, 1, 2, 2, 2], "reserved": 0,
    })
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    env.state_is("popup_depth", 1, label="menu close preserves selftest popup")
    sk, _ = _screen_kind(env)
    env.check("menu close keeps self_test screen", sk == "self_test", sk)

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    env.state_is("popup_depth", 0, label="DIALOG_BOX_DISP(0,1) pops selftest")
    sk, _ = _screen_kind(env)
    env.check("60s timeout restores osd", sk == "osd", sk)
    msgs, _ = _take_reqs(env)
    env.check("60s timeout sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 菜单可正常打开并按键移动；随后再次进自检确认 confirm 弹栈不会把整张 screen 隐藏
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    env.state_is("top_menu_open", 1, label="menu opens after 60s timeout")
    env.press_key(UP)
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    _take_reqs(env)

    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 2, 1, 2, 2, 2], "reserved": 0,
    })
    sk, dump = _screen_kind(env)
    env.check("selftest re-entry screen visible",
              sk == "self_test" and [r[0] for r in _selftest_rows(dump)] == SELFTEST_VISIBLE_NAMES,
              _selftest_rows(dump))
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    env.press_key(ENTER)
    env.state_is("popup_depth", 0, label="selftest confirm works after menu close")
    sk, _ = _screen_kind(env)
    env.check("selftest confirm restores osd", sk == "osd", sk)
    _take_reqs(env)

    # 5. dialogType=1 (正在关机)：无按钮红框、按键不关、三语无溢出、option=0 撤销
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 1, "option": 0})
    env.state_is("popup_depth", 1, label="shutting down pushed")
    env.press_key(ENTER)
    env.press_esc()
    env.state_is("popup_depth", 1, label="shutting down ignores ENTER and ESC")
    for lang_id, tag in ((0, "zh"), (1, "en"), (2, "ru")):
        _switch_lang(env, lang_id)
        env.audit("dlg1_" + tag, fail_on_warn=True)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 0})
    env.state_is("popup_depth", 0, label="dlg1 dismissed by option=0")
    msgs, _ = _take_reqs(env)
    env.check("dlg1 dismiss sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    # 6. dialogType=4 (测距机未打开)：三语零溢出、仅单确认按钮、ENTER/ESC 均可退出并回发 EXIT_DIALOG_BOX
    for lang_id, tag in ((0, "zh"), (1, "en"), (2, "ru")):
        _switch_lang(env, lang_id)
        env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 0})
        env.state_is("popup_depth", 1, label="lrf tip pushed (%s)" % tag)
        env.audit("dlg4_" + tag, fail_on_warn=True)
        _, dump = _screen_kind(env)
        texts = _visible_texts(dump)
        cancel_words = {"Cancel", "取消", "Отмена"}
        env.check("dlg4_%s hides cancel button" % tag, not (cancel_words & set(texts)), texts)
        if lang_id != 2:
            env.press_key(ENTER)
        else:
            env.press_esc()
        env.state_is("popup_depth", 0, label="dlg4 dismissed (%s)" % tag)
        msgs, _ = _take_reqs(env)
        env.check("dlg4_%s sends EXIT_DIALOG_BOX" % tag,
                  "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs and "MSG_4_REQ_RES_SHUTDOWN" not in msgs,
                  msgs)
    _switch_lang(env, 1)

    # 7. 回放列表与视频播放态响应 MAIN_MENU_OPERATE(0,0)/(0,1) 与主动退出协议一致性
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)  # 进入回放列表
    _take_reqs(env, settle=0.45)
    env.state_is("in_playback_page", 1, label="entered playback list")

    # 7a. 回放页后台收到自检全通过：不可强切回主屏或误发 EXIT_DIALOG_BOX
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 1, 1, 1, 1, 1], "reserved": 0,
    })
    time.sleep(1.25)
    env.sim.ping()
    env.state_is("in_playback_page", 1, label="background all-pass keeps playback state")
    sk, _ = _screen_kind(env)
    env.check("background all-pass keeps playback screen", sk == "playback", sk)
    msgs, _ = _take_reqs(env)
    env.check("background all-pass from playback sends no EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" not in msgs, msgs)

    # 7b. 删除二次确认弹窗三语换行零溢出，且延迟列表响应不可抢走 Cancel 焦点
    env.press_key(DOWN)
    env.press_key(ENTER)  # Delete Mode
    env.press_key(UP)
    env.press_key(ENTER)  # 打开 delete_dialog（默认聚焦 Cancel）
    env.state_is("pb_delete_confirm_open", 1, label="delete_dialog open for async guard check")
    for lang_id, tag in ((0, "zh"), (2, "ru"), (1, "en")):
        _switch_lang(env, lang_id)
        env.audit("pb_del_" + tag, fail_on_warn=True)
    import link as _zk_link
    mid_list, raw_list = _zk_link.encode_rsp_media_list(
        0, len(env.model.media_library), env.model.media_library[:12])
    env.model.send_raw_response("MSG_4_REQ_RES_GET_MEDIA_FILE_LIST", mid_list, raw_list, {})
    env.sim.ping()
    env.press_key(ENTER)  # 若焦点没被列表回包抢走，此处应取消弹窗且不发删除请求
    env.state_is("pb_delete_confirm_open", 0, label="delete_dialog cancel works after delayed list rsp")
    msgs, _ = _take_reqs(env)
    env.check("delayed list rsp did not hijack focus to delete file",
              "MSG_4_REQ_RES_DEL_MEDIA_FILE" not in msgs, msgs)

    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 0})  # ESC -> L1
    env.state_is("in_playback_page", 0, label="MAIN_MENU_OPERATE(0,0) leaves playback list")
    env.state_is("top_menu_open", 1, label="returned to L1 menu")
    msgs, _ = _take_reqs(env)
    env.check("playback ESC sent EXIT_PLAYBACK_MEDIA_LIST",
              "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST" in msgs, msgs)

    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 0})  # ESC -> 关菜单
    env.state_is("top_menu_open", 0, label="L1 ESC closes top menu")
    msgs, _ = _take_reqs(env)
    env.check("L1 ESC sent EXIT_MENU_MODE", "MSG_4_REQ_RES_EXIT_MENU_MODE" in msgs, msgs)

    # 再进回放 -> 进全屏视频播放 -> MAIN_MENU_OPERATE(0,1) 强退全部
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)
    _take_reqs(env, settle=0.45)
    env.press_key(ENTER)  # play mock_01.mp4
    _take_reqs(env, settle=0.35)
    env.state_is("in_video_play", 1, label="entered fullscreen video play")

    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    msgs, _ = _take_reqs(env, settle=0.35)
    env.state_is("in_video_play", 0, label="force close exits video play")
    env.state_is("in_playback_page", 0, label="force close exits playback list")
    env.state_is("top_menu_open", 0, label="force close closes top menu")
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

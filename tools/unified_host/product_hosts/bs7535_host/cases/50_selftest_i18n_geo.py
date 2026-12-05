"""50 selftest_i18n_geo：6项自检、系统设置 saveFlag、只读版本自检页与三语零溢出体检。"""

import time

import _kit
import geo

NAME = "50_selftest_i18n_geo"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4


def _screen_kind(dump):
    return geo.audit_geometry(dump, canvas_w=1280, canvas_h=1024, fb_w=1280, fb_h=1024)["screen_kind"]


def _visible_texts(env):
    return [n.get("text", "") for _, n, _, _, _ in _kit.walk_geo_nodes(env.geo())
            if not n.get("hidden") and n.get("cls") == "label" and n.get("text")]


def _requests(handled, msg_name):
    return [h["fields"] for h in handled if h["msg_name"] == msg_name]


def _value_after(texts, label):
    index = texts.index(label)
    return texts[index + 1] if index + 1 < len(texts) else None


def _switch_language(env, lang_id):
    env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": lang_id})


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True

    # 0. 逐步自检流程 (selfCheckState=0) -> OSD 开关不可抢占自检屏 -> 6/6 全通过后自动进主屏。
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 0, "selfItem": [1, 1, 0, 0, 0, 0, 0], "reserved": 0,
    })
    env.state_is("self_test_active", 1, "SelfTest shows progress screen")
    env.state_is("popup_depth", 0, "SelfTest progress has no confirm popup")
    dump_prog = _kit.audit_geo_clean(env, "selftest_progress")
    env.check("selftest_progress_screen", _screen_kind(dump_prog) == "self_test", _screen_kind(dump_prog))
    selftest_frame = env.sim.frame(960, 768)
    selftest_corner = _kit.ppm_pixel(selftest_frame, 15, 15)
    env.check("selftest screen leaves video visible outside card",
              max(abs(a - b) for a, b in zip(selftest_corner, (0x1C, 0x2A, 0x25))) <= 2,
              {"actual": selftest_corner, "expected": (0x1C, 0x2A, 0x25)})

    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1})
    env.state_is("self_test_active", 1, "OSD switch does not exit active self-test")
    kind_after_osd = _screen_kind(env.geo())
    env.check("selftest_stays_on_screen", kind_after_osd == "self_test", kind_after_osd)

    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 1, 1, 1, 1, 0], "reserved": 0,
    })
    env.state_is("self_test_active", 1, "SelfTest holds briefly after 6/6 pass")
    time.sleep(1.25)
    env.sim.ping()
    env.state_is("self_test_active", 0, "SelfTest auto-enters main screen after 1s")
    kind_after_pass = _screen_kind(env.geo())
    env.check("selftest_auto_enter_osd", kind_after_pass == "osd", kind_after_pass)
    pass_handled = env.drain(0.25)
    pass_msgs = [h["msg_name"] for h in pass_handled]
    env.check("SelfTest auto-pass sends EXIT_DIALOG_BOX to release firmware window",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in pass_msgs, pass_msgs)

    # 0b. 边界保护: 3 项异常求和虽为 6，但并非全正常，必须弹出确认而非误判通过。
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [2, 2, 2, 0, 0, 0, 0], "reserved": 0,
    })
    env.state_is("self_test_active", 1, "SelfTest [2,2,2,0,0,0] treated as abnormal")
    env.state_is("popup_depth", 1, "SelfTest [2,2,2,0,0,0] pushes confirm popup")
    env.press_key(ENTER)
    env.state_is("self_test_active", 0, "SelfTest abnormal dismissed cleanly")
    abnormal_handled = env.drain(0.25)
    abnormal_msgs = [h["msg_name"] for h in abnormal_handled]
    env.check("SelfTest abnormal confirm sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in abnormal_msgs, abnormal_msgs)

    # 1. 6项自检失败确认 + 恢复主屏。
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 1, 2, 1, 1, 2], "reserved": 0,
    })
    env.state_is("self_test_active", 1, "SelfTest shows failure screen")
    env.state_is("popup_depth", 1, "SelfTest confirm pushed popup")
    _kit.audit_geo_clean(env, "selftest_6items")
    env.press_key(ENTER)
    env.state_is("self_test_active", 0, "SelfTest dismissed cleanly")

    # 1b. 复现真机 60s 无操作超时双通知序列：先 MAIN_MENU_OPERATE(0,1)，再 DIALOG_BOX_DISP(0,1)。
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 2, 1, 2, 2, 2], "reserved": 0,
    })
    env.state_is("self_test_active", 1, "SelfTest abnormal opens for 60s timeout check")
    env.state_is("popup_depth", 1, "SelfTest abnormal keeps popup depth 1")
    env.check("SelfTest abnormal renders self_test screen",
              _screen_kind(env.geo()) == "self_test", _screen_kind(env.geo()))

    env.force_close_menu()
    env.state_is("self_test_active", 1, "MAIN_MENU_OPERATE(0,1) does not leave orphaned self_test screen")
    env.state_is("popup_depth", 1, "MAIN_MENU_OPERATE(0,1) preserves external self_test popup")
    env.check("SelfTest screen remains intact after MAIN_MENU_OPERATE(0,1)",
              _screen_kind(env.geo()) == "self_test", _screen_kind(env.geo()))

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    env.state_is("self_test_active", 0, "DIALOG_BOX_DISP(0,1) dismisses self_test screen")
    env.state_is("popup_depth", 0, "DIALOG_BOX_DISP(0,1) clears popup stack")
    env.check("DIALOG_BOX_DISP(0,1) restores main osd screen",
              _screen_kind(env.geo()) == "osd", _screen_kind(env.geo()))
    timeout_msgs = [h["msg_name"] for h in env.drain(0.25)]
    env.check("DIALOG_BOX_DISP(0,1) sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in timeout_msgs, timeout_msgs)

    env.open_menu()
    env.state_is("page", 1, "Menu opens normally after 60s self_test timeout")
    env.check("Menu renders drawer after 60s self_test timeout",
              _screen_kind(env.geo()) == "drawer", _screen_kind(env.geo()))
    env.press_key(DOWN)
    env.state_is("focus_row", 1, "Keys navigate drawer after 60s self_test timeout")
    env.force_close_menu()
    env.state_is("page", 0, "Menu closes back to live osd")
    env.check("Screen returns to osd after force close",
              _screen_kind(env.geo()) == "osd", _screen_kind(env.geo()))

    # 1c. 仅收到 MAIN_MENU_OPERATE(0,1) 时，自检确认按钮仍保活，按 ENTER 可正常退出自检。
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1, 1, 2, 1, 2, 2, 2], "reserved": 0,
    })
    env.force_close_menu()
    env.press_key(ENTER)
    env.state_is("self_test_active", 0, "Confirm key still dismisses self_test after force_close_menu")
    env.state_is("popup_depth", 0, "Popup stack empty after ENTER on self_test")
    env.check("Screen restores osd after ENTER on self_test",
              _screen_kind(env.geo()) == "osd", _screen_kind(env.geo()))
    env.drain(0.2)

    # 1d. 自检进行中 (selfCheckState=0, popup_depth=0) 收到 DIALOG_BOX_DISP(0,1) 同样退回主屏。
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 0, "selfItem": [1, 1, 0, 0, 0, 0, 0], "reserved": 0,
    })
    env.state_is("self_test_active", 1, "In-progress self_test opens")
    env.state_is("popup_depth", 0, "In-progress self_test has popup_depth=0")
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    env.state_is("self_test_active", 0, "DIALOG_BOX_DISP(0,1) dismisses in-progress self_test")
    env.check("In-progress self_test returns to osd",
              _screen_kind(env.geo()) == "osd", _screen_kind(env.geo()))
    prog_exit_msgs = [h["msg_name"] for h in env.drain(0.25)]
    env.check("In-progress self_test dismissal sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in prog_exit_msgs, prog_exit_msgs)

    # 2. 关机对话框与主控撤销；透明 backdrop 不得压暗视频，卡片按 82% alpha 合成。
    before_modal = env.sim.frame(960, 768)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})
    env.state_is("popup_depth", 1, "PowerOff modal pushed")
    with_modal = env.sim.frame(960, 768)
    modal_outside_before = _kit.ppm_pixel(before_modal, 15, 15)
    modal_outside_after = _kit.ppm_pixel(with_modal, 15, 15)
    env.check("modal backdrop leaves video undimmed",
              max(abs(a - b) for a, b in zip(modal_outside_after, modal_outside_before)) <= 2,
              {"before": modal_outside_before, "after": modal_outside_after})
    modal_bg_before = _kit.ppm_pixel(before_modal, 315, 300)
    modal_bg_after = _kit.ppm_pixel(with_modal, 315, 300)
    expected_modal_bg = _kit.blend_rgb((0x0C, 0x1C, 0x15), modal_bg_before, 209)
    env.check("modal card blends 82% over video",
              max(abs(a - b) for a, b in zip(modal_bg_after, expected_modal_bg)) <= 3,
              {"actual": modal_bg_after, "expected": expected_modal_bg})
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 0})
    handled = env.drain(0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("dismiss sent EXIT_DIALOG_BOX", "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)
    env.state_is("popup_depth", 0, "Dialog stack empty")

    # 2b. 主控下发关机弹窗后，由用户按取消关闭，同样必须回发 EXIT_DIALOG_BOX。
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})
    env.state_is("active_modal", 1, "PowerOff modal active")
    env.press_key(ENTER)  # 默认焦点在取消
    user_cancel_msgs = [h["msg_name"] for h in env.drain(0.3)]
    env.check("PowerOff user cancel sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in user_cancel_msgs, user_cancel_msgs)
    env.state_is("popup_depth", 0, "PowerOff modal closed on user cancel")

    # 2c. dialogType=4 (测距机未打开) 与 dialogType=1 (正在关机) 外置弹窗及三语零溢出体检。
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 0})
    env.state_is("popup_depth", 1, "LRF-not-open modal pushed")
    env.state_is("active_modal", 14, "LRF-not-open sets BS_MODAL_LRF_NOT_OPEN")
    lrf_zh = _visible_texts(env)
    env.check("LRF-not-open zh copy and single Confirm button",
              "测距机未打开，请先开启测距机电源！" in lrf_zh and "确认" in lrf_zh and "取消" not in lrf_zh,
              lrf_zh)
    _kit.audit_geo_clean(env, "dlg_lrf_not_open_zh")

    env.force_close_menu()
    env.state_is("popup_depth", 1, "MAIN_MENU_OPERATE(0,1) preserves LRF-not-open modal")
    env.state_is("active_modal", 14, "LRF-not-open active_modal intact after force_close")

    env.press_key(ENTER)
    env.state_is("popup_depth", 0, "LRF-not-open closes on ENTER")
    env.state_is("active_modal", 0, "LRF-not-open clears active_modal on ENTER")
    lrf_enter_msgs = [h["msg_name"] for h in env.drain(0.25)]
    env.check("LRF-not-open ENTER sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in lrf_enter_msgs, lrf_enter_msgs)

    _switch_language(env, 1)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 0})
    lrf_en = _visible_texts(env)
    env.check("LRF-not-open en copy visible",
              "Rangefinder is off. Please turn it on first!" in lrf_en and "Confirm" in lrf_en,
              lrf_en)
    _kit.audit_geo_clean(env, "dlg_lrf_not_open_en")
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    env.state_is("popup_depth", 0, "LRF-not-open dismissed by host dialogType=0")
    lrf_host_msgs = [h["msg_name"] for h in env.drain(0.25)]
    env.check("LRF-not-open host dismiss sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in lrf_host_msgs, lrf_host_msgs)

    _switch_language(env, 2)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 4, "option": 0})
    lrf_ru = _visible_texts(env)
    env.check("LRF-not-open ru copy visible",
              "Дальномер выключен. Сначала включите его!" in lrf_ru and "Подтв." in lrf_ru,
              lrf_ru)
    _kit.audit_geo_clean(env, "dlg_lrf_not_open_ru")
    env.esc()
    env.state_is("popup_depth", 0, "LRF-not-open closes on ESC")
    lrf_esc_msgs = [h["msg_name"] for h in env.drain(0.25)]
    env.check("LRF-not-open ESC sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in lrf_esc_msgs, lrf_esc_msgs)
    _switch_language(env, 0)

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 1, "option": 0})
    env.state_is("popup_depth", 1, "Shutting-down modal pushed")
    env.state_is("active_modal", 13, "Shutting-down sets BS_MODAL_SHUTTING_DOWN")
    shut_zh = _visible_texts(env)
    env.check("Shutting-down zh copy without buttons",
              "正在关机，请稍候..." in shut_zh and "确认" not in shut_zh and "取消" not in shut_zh,
              shut_zh)
    _kit.audit_geo_clean(env, "dlg_shutting_down_zh")
    env.press_key(ENTER)
    env.esc()
    env.state_is("popup_depth", 1, "Shutting-down modal ignores ENTER/ESC")
    env.state_is("active_modal", 13, "Shutting-down stays active after ENTER/ESC")
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    env.state_is("popup_depth", 0, "Shutting-down dismissed by dialogType=0")
    env.state_is("active_modal", 0, "Shutting-down clears active_modal")
    shut_msgs = [h["msg_name"] for h in env.drain(0.25)]
    env.check("Shutting-down dismiss sends EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in shut_msgs, shut_msgs)

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})
    pow_texts = _visible_texts(env)
    env.check("PowerOff modal restores both Confirm and Cancel buttons",
              "确认" in pow_texts and "取消" in pow_texts, pow_texts)
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 0})
    env.drain(0.25)
    env.state_is("popup_depth", 0, "Restored PowerOff modal closed cleanly")

    # 3. 三语切换并抽样 L1 几何零溢出体检。
    env.open_menu()
    for lang_id, tag in ((0, "zh"), (1, "en"), (2, "ru")):
        _switch_language(env, lang_id)
        env.state_is("lang_id", lang_id, "switched lang_id=%d" % lang_id)
        _kit.audit_geo_clean(env, "l1_%s" % tag)
    _switch_language(env, 0)

    # 4. NUC 辅助卡：坏点数量/阈值随语言切换；旧热像素维护行已移除。
    for _ in range(2):
        env.press_key(DOWN)
    env.press_key(ENTER)  # L1 -> 红外图像
    env.notify("UiNotificationInfraredBadPixelCount", {"badPixelCount": 5})
    for _ in range(5):
        env.press_key(DOWN)
    env.press_key(ENTER)  # 红外图像 -> NUC
    env.state_is("aux_card", 1, "NUC status card visible")
    nuc_expected = {
        0: ("坏点数量：5", "去坏点阈值: 120 (0..1000)"),
        1: ("Bad Pixels: 5", "BP Threshold: 120 (0..1000)"),
        2: ("Битые пиксели: 5", "Порог пикс.: 120 (0..1000)"),
    }
    for lang_id, expected in nuc_expected.items():
        _switch_language(env, lang_id)
        texts = _visible_texts(env)
        env.check("NUC card i18n lang=%d" % lang_id,
                  all(text in texts for text in expected),
                  {"expected": expected, "texts": texts[-12:]})
        env.check("NUC card has no legacy hot-pixel correction lang=%d" % lang_id,
                  not any(("热像素校正" in text or "Hot Pixel Correction" in text or "Корр. горячих" in text)
                          for text in texts), texts[-12:])

    # 5. 系统设置 -> 日期时间：普通编辑 saveFlag=0，明确保存 saveFlag=1，含电量显示。
    _switch_language(env, 0)
    env.force_close_menu()
    env.open_menu()
    for _ in range(6):
        env.press_key(DOWN)
    env.press_key(ENTER)  # L1 -> 系统设置
    env.state_is("page", 16, "Opened System settings")
    env.press_key(DOWN)
    env.press_key(ENTER)  # 日期与时间
    env.state_is("page", 18, "Opened Date & Time page")
    env.state_is("drawer_rows", 11, "Date & Time has eleven rows including battery display")
    env.check("Date & Time includes battery display mode",
              "电量显示" in _visible_texts(env), _visible_texts(env))

    for _ in range(8):
        env.press_key(DOWN)  # row 8: 距离单位
    env.press_key(ENTER)
    env.press_key(UP)
    env.press_key(ENTER)
    common_preview = env.drain(0.3)
    unit_reqs = _requests(common_preview, "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG")
    env.check("common preview uses explicit saveFlag=0",
              len(unit_reqs) == 1 and unit_reqs[0].get("saveFlag") == 0
              and unit_reqs[0].get("distanceUnit") == 1, unit_reqs)

    env.press_key(DOWN)  # row 9: 电量显示
    env.press_key(ENTER)
    env.press_key(UP)
    env.press_key(ENTER)
    battery_preview = env.drain(0.3)
    battery_reqs = _requests(battery_preview, "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG")
    env.check("battery display preview uses saveFlag=0",
              len(battery_reqs) == 1 and battery_reqs[0].get("saveFlag") == 0
              and battery_reqs[0].get("batteryLevel") == 0, battery_reqs)

    env.press_key(DOWN)  # row 10: 保存系统设置
    env.press_key(ENTER)
    common_save = env.drain(0.35)
    saved_common = _requests(common_save, "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG")
    saved_time = _requests(common_save, "MSG_4_REQ_RES_SET_SYSTEM_TIME")
    env.check("explicit system save uses saveFlag=1",
              len(saved_common) == 1 and saved_common[0].get("saveFlag") == 1
              and saved_common[0].get("distanceUnit") == 1
              and saved_common[0].get("batteryLevel") == 0, saved_common)
    env.check("system save also writes date/time", len(saved_time) == 1, saved_time)
    env.check("host tracks battery_display_mode separately from battery_percent",
              env.model.state["battery_display_mode"] == 0 and env.model.state["battery_percent"] == 86,
              env.model.state)

    # 6. 无线页仅保留无线开关（移除重复自检入口）与设备信息卡三语本地化；
    #    版本与自检页仅保留系统设置单入口且只读无 LOCK。
    env.esc()  # 日期时间 -> 系统设置
    env.notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [0, 1, 2, 1, 2, 0, 0], "reserved": 0,
    })
    env.state_is("self_test_active", 1, "Mixed 0/1/2 self-test states open result screen")
    env.state_is("popup_depth", 1, "Mixed self-test states require confirmation")
    env.press_key(ENTER)
    env.state_is("self_test_active", 0, "Mixed self-test states dismissed")
    env.force_close_menu()
    env.open_menu()
    for _ in range(6):
        env.press_key(DOWN)
    env.press_key(ENTER)  # 系统设置
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)  # 无线与设备信息
    env.state_is("page", 19, "Opened Wireless & Info page")
    env.state_is("aux_card", 3, "Device info card visible")
    env.state_is("drawer_rows", 3, "Wireless page has only Wi-Fi/BT/SLE rows (no duplicate self-test entry)")
    env.drain(0.4)
    info_expected = {
        0: ("软件版本：BS7535_V01.01_HOST", "热点名称：BS7535_AP_HOST",
            "连接密码：12345678", "视频地址：rtsp://192.168.1.1/live"),
        1: ("Firmware: BS7535_V01.01_HOST", "SSID: BS7535_AP_HOST",
            "Password: 12345678", "RTSP URL: rtsp://192.168.1.1/live"),
        2: ("Прошивка: BS7535_V01.01_HOST", "Имя сети: BS7535_AP_HOST",
            "Пароль: 12345678", "URL видео: rtsp://192.168.1.1/live"),
    }
    for lang_id, expected in info_expected.items():
        _switch_language(env, lang_id)
        texts = _visible_texts(env)
        env.check("Device info i18n lang=%d" % lang_id,
                  all(text in texts for text in expected),
                  {"expected": expected, "texts": texts[-12:]})
        env.check("Wireless page omits duplicate self-test entry lang=%d" % lang_id,
                  not any(dup in texts for dup in ("开机自检结果", "Self-Test Results", "Результаты теста")),
                  texts[-12:])

    _switch_language(env, 0)
    env.esc()  # 无线与设备信息 -> 系统设置（焦点恢复在 row 2）
    env.state_is("page", 16, "Returned from Wireless to System settings")
    for _ in range(4):
        env.press_key(DOWN)  # row 2 -> row 6: 版本与自检
    env.press_key(ENTER)
    env.state_is("page", 17, "System settings cmd6 opened read-only Version & Self-Test page")
    env.state_is("aux_card", 0, "System Info page has no auxiliary editor card")
    env.state_is("drawer_rows", 8, "Version & Self-Test has model/version/six result rows")
    info_open = env.drain(0.4)
    request_names = [h["msg_name"] for h in info_open]
    env.check("System Info requests version and Wi-Fi info",
              "MSG_4_REQ_RES_GET_VERSION_INFO" in request_names
              and "MSG_4_REQ_RES_GET_WIFI_INFO" in request_names, request_names)

    system_info_expected = {
        0: {
            "labels": ("产品型号", "软件版本", "可见光光学模组", "红外热成像模组", "存储卡 (SD)",
                       "无线通信模组", "激光测距仪", "电子罗盘传感器"),
            "results": {"可见光光学模组": "检测中", "红外热成像模组": "通过", "存储卡 (SD)": "失败",
                        "无线通信模组": "通过", "激光测距仪": "失败", "电子罗盘传感器": "检测中"},
        },
        1: {
            "labels": ("Product Model", "Software Version", "Visible Camera", "Thermal Module", "SD Storage",
                       "Wi-Fi Module", "Laser Rangefinder", "E-Compass"),
            "results": {"Visible Camera": "Testing", "Thermal Module": "PASS", "SD Storage": "FAIL",
                        "Wi-Fi Module": "PASS", "Laser Rangefinder": "FAIL", "E-Compass": "Testing"},
        },
        2: {
            "labels": ("Модель", "Версия ПО", "Камера видим.", "Тепловизор", "Карта SD",
                       "Модуль Wi-Fi", "Дальномер", "Компас"),
            "results": {"Камера видим.": "Тест", "Тепловизор": "ОК", "Карта SD": "ОШИБ",
                        "Модуль Wi-Fi": "ОК", "Дальномер": "ОШИБ", "Компас": "Тест"},
        },
    }
    for lang_id, expected in system_info_expected.items():
        _switch_language(env, lang_id)
        texts = _visible_texts(env)
        env.check("System Info i18n lang=%d" % lang_id,
                  all(text in texts for text in expected["labels"]),
                  {"expected": expected["labels"], "texts": texts[-16:]})
        actual_results = {label: _value_after(texts, label) for label in expected["results"]}
        env.check("System Info maps self-test 0/1/2 to testing/pass/fail lang=%d" % lang_id,
                  actual_results == expected["results"],
                  {"expected": expected["results"], "actual": actual_results, "texts": texts[-16:]})
        _kit.audit_geo_clean(env, "sysinfo_lang_%d" % lang_id)

    tx_before = len(env.model.tx_history)
    env.press_key(ENTER)  # row 0: 产品型号（只读）
    env.state_is("lock_edit", 0, "System Info row 0 ENTER does not enter LOCK")
    env.state_is("page", 17, "System Info row 0 ENTER stays on page 17")
    env.press_key(DOWN)
    env.press_key(ENTER)  # row 1: 软件版本（只读）
    env.state_is("lock_edit", 0, "System Info row 1 ENTER does not enter LOCK")
    env.state_is("page", 17, "System Info row 1 ENTER stays on page 17")
    env.press_key(0)  # UP
    env.press_key(DOWN)
    env.drain(0.2)
    env.check("System Info page is read-only",
              len(env.model.tx_history) == tx_before, env.model.tx_history[tx_before:])
    env.force_close_menu()

    # 6b. 07 系统设置首行「语言」标签必须随语言包切换。
    # 根因：i18n.c 解析外部 txt 时把 "language" 当保留元数据键跳过，只有内置
    # 底包里存在该语言（仅 zh/en 有内置包）时该键才碰巧可用。俄语无内置包，
    # 键缺失 -> 三级回退落到源语言中文底包 -> 切俄文后仍显示「系统语言」；
    # 英文因有内置包而正常，形成「切英语没问题、切俄语出错」的不对称现象。
    env.open_menu()
    for _ in range(6):
        env.press_key(DOWN)
    env.press_key(ENTER)  # L1 -> 系统设置
    env.state_is("page", 16, "Opened System settings for language row check")
    language_expected = {0: "系统语言", 1: "Language", 2: "Язык"}
    for lang_id, expected_label in language_expected.items():
        _switch_language(env, lang_id)
        env.drain(0.15)
        texts = _visible_texts(env)
        env.check("System settings language row label i18n lang=%d" % lang_id,
                  expected_label in texts, {"expected": expected_label, "texts": texts[-16:]})
    _switch_language(env, 0)
    env.drain(0.15)
    texts = _visible_texts(env)
    env.check("System settings language row falls back to Chinese",
              "系统语言" in texts, texts[-16:])
    env.force_close_menu()

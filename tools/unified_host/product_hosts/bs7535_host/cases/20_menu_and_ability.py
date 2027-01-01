"""20 menu_and_ability：L1 稳定路由、15色伪彩、红外/NUC/坏点、罗盘、测距与显示。"""

import _kit
import geo

NAME = "20_menu_and_ability"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4

L1_ZH = [
    "01 观察模式", "02 可见光图像", "03 红外图像", "04 罗盘姿态", "05 拍照与录像",
    "06 分划板", "07 系统设置", "08 红外伪彩", "09 媒体回放", "10 激光测距", "11 显示设置",
]


def _visible_texts(env):
    return [n.get("text", "") for _, n, _, _, _ in _kit.walk_geo_nodes(env.geo())
            if not n.get("hidden") and n.get("cls") == "label" and n.get("text")]


def _l1_labels(env):
    return [text for text in _visible_texts(env)
            if len(text) >= 4 and text[:2].isdigit() and text[2:3] == " "]


def _ability(compass=1, range_finder=1):
    return {
        "cameraVideoInputCount": 1, "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
        "mainDisplayCount": 1, "extendedDisplayCount": 1, "audioInputCount": 1,
        "wifiCount": 1, "bleCount": 1, "sleCount": 1,
        "compassCount": compass, "rangeFinderCount": range_finder,
    }


def _open_l1_row(env, row):
    env.force_close_menu()
    env.open_menu()
    for _ in range(row):
        env.press_key(DOWN)
    env.press_key(ENTER)


def _requests(handled, msg_name):
    return [h["fields"] for h in handled if h["msg_name"] == msg_name]


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True

    # 0. 验证 3.1.4 / 3.1.3 菜单操作与按键协议语义:
    #    1 0 显示菜单 -> keyEvent=0 的 0/1/4 映射 UP/DOWN/ENTER -> 0 0 作为 KEY_ESC -> 0 1 退出整个菜单。
    env.open_menu()
    env.state_is("drawer_visible", 1, "MainMenuOperate(1,0) opens L1 menu")
    env.state_is("focus_row", 0, "L1 opens at focus_row 0")
    env.notify("UiNotificationKeyEventInfo", {"inMenu": 1, "keyCode": DOWN, "keyEvent": 0})
    env.drain(0.07)
    env.sim.ping()
    env.state_is("focus_row", 1, "KeyEventInfo(inMenu=1, keyCode=1, keyEvent=0) maps DOWN")
    env.notify("UiNotificationKeyEventInfo", {"inMenu": 1, "keyCode": UP, "keyEvent": 0})
    env.drain(0.07)
    env.sim.ping()
    env.state_is("focus_row", 0, "KeyEventInfo(inMenu=1, keyCode=0, keyEvent=0) maps UP")
    env.notify("UiNotificationKeyEventInfo", {"inMenu": 1, "keyCode": ENTER, "keyEvent": 0})
    env.drain(0.07)
    env.sim.ping()
    env.state_is("page", 2, "KeyEventInfo(inMenu=1, keyCode=4, keyEvent=0) maps ENTER to L2")
    env.esc()
    env.state_is("page", 1, "MainMenuOperate(0,0) acts as KEY_ESC returning to L1")
    env.notify("UiNotificationKeyEventInfo", {"inMenu": 1, "keyCode": ENTER, "keyEvent": 0})
    env.drain(0.07)
    env.sim.ping()
    env.state_is("page", 2, "Re-entered L2 before force close")
    env.force_close_menu()
    env.state_is("page", 0, "MainMenuOperate(0,1) exits entire menu to LIVE")
    env.state_is("drawer_visible", 0, "MainMenuOperate(0,1) hides drawer")
    exit_menu_reqs = _requests(env.drain(0.25), "MSG_4_REQ_RES_EXIT_MENU_MODE")
    env.check("force_close(0,1) proactively sends EXIT_MENU_MODE to release host-side menu lock",
              len(exit_menu_reqs) >= 1)

    # 1. L1 顺序固定为 观察/可见光/红外/罗盘/拍照与录像/分划板/系统/伪彩/回放/测距/显示（11 项）。
    env.open_menu()
    env.state_is("drawer_rows", 11, "Full BS7535 L1 has 11 rows")
    env.check("L1 labels follow stable design order", _l1_labels(env) == L1_ZH, _l1_labels(env))

    # 2. 能力裁剪只移除行，不重排稳定 cmd_id：裁剪后（去罗盘/测距）第 5/6 行仍分别路由到分划板/系统。
    env.notify("UiNotificationDeviceAbility", _ability(compass=0, range_finder=0))
    pruned = [label for label in L1_ZH if not label.startswith(("04 ", "10 "))]
    env.state_is("drawer_rows", 9, "Pruned L1 drops Compass and LRF -> 9 rows")
    env.check("Pruned L1 preserves relative order", _l1_labels(env) == pruned, _l1_labels(env))
    _open_l1_row(env, 3)
    env.state_is("page", 23, "Pruned row 4 (Capture & Record) routes by cmd_id=10")
    _open_l1_row(env, 4)
    env.drain(0.35)  # 进分划页先发 5.1.6 查询，等响应到达才开页
    env.state_is("page", 9, "Pruned row 5 still routes by cmd_id=4 to Reticle")
    _open_l1_row(env, 5)
    env.state_is("page", 16, "Pruned row 6 still routes by cmd_id=5 to System")

    env.notify("UiNotificationDeviceAbility", _ability())
    env.force_close_menu()
    env.open_menu()
    env.state_is("drawer_rows", 11, "Restored L1 back to 11 rows")

    # 3. 伪彩只有一行 LOCK；M 确认预览值，ESC 取消并恢复快照。
    _open_l1_row(env, 7)
    env.state_is("page", 3, "Opened PseudoColor page A15")
    env.state_is("drawer_rows", 1, "A15 has exactly one pseudo-color row")
    pseudo_texts = _visible_texts(env)
    env.check("A15 shows one pseudo mode row", pseudo_texts.count("伪彩模式") == 1, pseudo_texts)
    env.press_key(ENTER)
    env.state_is("lock_edit", 1, "PseudoColor entered LOCK mode")
    env.check("A15 LOCK tag visible", "L2 · LOCK" in _visible_texts(env), _visible_texts(env))
    env.press_key(DOWN)   # 0 - 1 wrap -> 14
    env.state_is("pseudo_color", 14, "Wrapped to pseudo_color=14 (no <8 cap)")
    env.check("PseudoColor 14 shows Fusion 2", "融合2" in _visible_texts(env), _visible_texts(env))
    handled = env.drain(0.3)
    pc_msgs = [f["mode"] for f in _requests(handled, "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING")]
    env.check("sent pseudo_color 14 over IPC", 14 in pc_msgs, pc_msgs)
    env.press_key(ENTER)
    env.state_is("lock_edit", 0, "PseudoColor confirms on single ENTER")
    env.state_is("pseudo_color", 14, "PseudoColor ENTER keeps previewed value")
    confirmed = env.drain(0.25)
    confirm_msgs = [f["mode"] for f in _requests(confirmed, "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING")]
    env.check("PseudoColor ENTER does not overwrite preview with focused row", confirm_msgs == [], confirm_msgs)

    env.press_key(ENTER)
    env.press_key(UP)     # 14 + 1 wrap -> 0
    env.state_is("pseudo_color", 0, "PseudoColor preview wraps back to 0")
    env.esc()
    env.state_is("lock_edit", 0, "PseudoColor ESC exits LOCK")
    env.state_is("pseudo_color", 14, "PseudoColor ESC restores pre-edit snapshot")
    cancelled = env.drain(0.25)
    cancel_msgs = [f["mode"] for f in _requests(cancelled, "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING")]
    env.check("PseudoColor ESC resends restored value",
              len(cancel_msgs) > 0 and cancel_msgs[-1] == 14, cancel_msgs)

    # 4. 红外增强 UI 默认 5、步进 1、范围 0..10，协议 strength = UI*10；旧 scenario/defocus 页面不存在。
    _open_l1_row(env, 2)
    env.state_is("page", 6, "Opened Infrared ISP page A09")
    env.state_is("drawer_rows", 6, "IR ISP exposes brightness/contrast/enhance/hot-track/bad-pixel/NUC")
    ir_texts = _visible_texts(env)
    expected_ir_rows = ["亮度", "对比度", "图像增强", "热点追踪", "手动去坏点", "NUC 校正"]
    env.check("IR ISP row set matches current source", all(text in ir_texts for text in expected_ir_rows), ir_texts)
    env.check("IR ISP has no legacy scenario/defocus rows",
              not any(("场景" in text or "虚焦" in text or "Defocus" in text or "Scenario" in text)
                      for text in ir_texts), ir_texts)
    for _ in range(2):
        env.press_key(DOWN)  # row 2: 图像增强
    env.press_key(ENTER)
    env.press_key(UP)       # UI 5 -> 6，协议 60
    env.press_key(ENTER)
    first_enhance = env.drain(0.3)
    first_vals = [f["strength"] for f in _requests(first_enhance, "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST")]
    env.check("IR enhance defaults to UI 5 and steps by 1 (wire x10)", first_vals == [60], first_vals)

    env.press_key(ENTER)
    for _ in range(8):
        env.press_key(DOWN)  # UI 6 -> 0，额外两步验证下边界
    env.press_key(ENTER)
    low_enhance = env.drain(0.35)
    low_vals = [f["strength"] for f in _requests(low_enhance, "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST")]
    env.check("IR enhance clamps at UI 0 / wire 0", low_vals == [50, 40, 30, 20, 10, 0, 0, 0], low_vals)
    env.check("IR enhance shows UI 0 at lower bound", "0" in _visible_texts(env), _visible_texts(env))

    env.press_key(ENTER)
    for _ in range(12):
        env.press_key(UP)    # UI 0 -> 10，额外两步验证上边界
    env.press_key(ENTER)
    high_enhance = env.drain(0.35)
    high_vals = [f["strength"] for f in _requests(high_enhance, "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST")]
    env.check("IR enhance clamps at UI 10 / wire 100",
              high_vals == [10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 100, 100], high_vals)

    # 5. 手动去坏点页为专用精简界面：只显示底栏红外校准菜单（8 项），
    #    顶栏/底栏旧状态/姿态标尺/分划叠加全部隐藏；验证三语无裁切无重叠、
    #    开关/阈值/移动/清空确认弹框，以及退出后按 OSD 规则恢复。
    for _ in range(2):
        env.press_key(DOWN)  # row 4: 手动去坏点
    env.press_key(ENTER)
    env.state_is("page", 8, "Opened dedicated Bad Pixel page")
    env.state_is("drawer_visible", 0, "Bad Pixel page hides the drawer")
    env.state_is("roll_hidden", 1, "Bad Pixel page hides RollScale (dedicated IR menu only)")
    env.state_is("pitch_hidden", 1, "Bad Pixel page hides PitchScale (dedicated IR menu only)")
    env.state_is("top_bar_hidden", 1, "Bad Pixel page hides the entire TopBar")
    env.state_is("bot_bar_hidden", 0, "Bad Pixel page keeps BottomBar for its dedicated menu")
    env.state_is("aux_card", 0, "Bad Pixel page shows no auxiliary card")
    env.state_is("reticle_overlay_hidden", 1, "Bad Pixel page hides reticle BMP overlay")
    env.state_is("main_active", 1, "Bad Pixel page stays on main screen while OSD is on")
    env.state_is("bp_bar", 1, "Bad Pixel page shows bottom bar controls")
    env.state_is("focus_row", 0, "Bad Pixel focus starts on item 0")
    bp_texts = _visible_texts(env)
    bp_zh_labels = (
        "去坏点功能", "光标居中", "去坏点阈值", "水平移动",
        "垂直移动", "去除坏点", "撤销坏点操作", "清空坏点表",
    )
    env.check("Bad Pixel bottom bar shows all 8 controls",
              all(text in bp_texts for text in bp_zh_labels), bp_texts)
    env.check("Bad Pixel hides existing bottom bar summary, clock and battery",
              not any("G1/S1" in t for t in bp_texts)
              and not any("-" in t and ":" in t for t in bp_texts)
              and not any("%" in t for t in bp_texts), bp_texts)
    bp_geo = env.geo()
    bp_visible_nodes = [(root, n.get("cls"), n.get("text"), n.get("x"), n.get("y"))
                        for root, n, _, _, _ in _kit.walk_geo_nodes(bp_geo)
                        if not n.get("hidden")]
    bp_leaked_nodes = [v for v in bp_visible_nodes
                       if v[0] != "screen" or v[4] is None or v[4] < 960]
    env.check("Bad Pixel page renders only the bottom IR calibration menu",
              len(bp_visible_nodes) > 0 and not bp_leaked_nodes, bp_leaked_nodes[:10])

    bp_i18n_cases = (
        (0, bp_zh_labels, "bp_bar_zh"),
        (1, ("Bad Pixel Mode", "Center Cursor", "BP Threshold", "Move Horizontal",
             "Move Vertical", "Remove Pixel", "Undo Bad Pixel", "Clear Bad Pixels"), "bp_bar_en"),
        (2, ("Корр. пикселей", "Центр курсора", "Порог пикс.", "Гориз. сдвиг",
             "Верт. сдвиг", "Удалить пиксель", "Отменить", "Очист. битые"), "bp_bar_ru"),
    )
    for lang_id, expected_labels, tag in bp_i18n_cases:
        env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": lang_id})
        env.drain(0.15)
        bp_dump = _kit.audit_geo_clean(env, tag)
        bp_nodes = [n for n in geo.audit_geometry(bp_dump, 1280, 1024, 1280, 1024)["nodes"]
                    if n.root_name == "screen" and not n.hidden and n.y >= 960]
        item_boxes = []
        layout_bad = []
        for lbl_text in expected_labels:
            lbl = next((n for n in bp_nodes if n.cls == "label" and n.text == lbl_text), None)
            if lbl is None or lbl.parent is None:
                layout_bad.append(("missing", lbl_text))
                continue
            pill = lbl.parent
            item_boxes.append((pill.x, pill.right, pill.y, pill.bottom, lbl_text))
            if lbl.x < pill.x or lbl.right > pill.right or lbl.y < pill.y or lbl.bottom > pill.bottom:
                layout_bad.append(("clipped_lbl", lbl_text, (lbl.x, lbl.right, lbl.y, lbl.bottom),
                                   (pill.x, pill.right, pill.y, pill.bottom)))
            for sib in bp_nodes:
                if sib.parent is pill and sib is not lbl:
                    if sib.x < pill.x or sib.right > pill.right or sib.y < pill.y or sib.bottom > pill.bottom:
                        layout_bad.append(("clipped_child", lbl_text, sib.cls, sib.text))
        item_boxes.sort(key=lambda b: b[0])
        for idx_b in range(len(item_boxes) - 1):
            if item_boxes[idx_b][1] > item_boxes[idx_b + 1][0]:
                layout_bad.append(("overlap", item_boxes[idx_b][4], item_boxes[idx_b + 1][4]))
        env.check("Bad Pixel 8-item bottom bar layout clean (%s)" % tag,
                  len(item_boxes) == 8 and not layout_bad
                  and item_boxes[0][0] >= 0 and item_boxes[-1][1] <= 1280,
                  {"count": len(item_boxes), "bad": layout_bad, "boxes": item_boxes})
    env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": 0})
    env.drain(0.15)

    # 5a. 开启去坏点功能 (item 0)
    env.press_key(ENTER)
    bp_on = env.drain(0.25)
    bp_fields = _requests(bp_on, "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL")
    env.check("Bad Pixel enable sends functionOperation=1",
              any(f.get("operationType") == 1 and f.get("functionOperation") == 1 for f in bp_fields), bp_fields)

    # 5b. 阈值 LOCK 步进 (item 2: 按主控通知 [min, max] 原值步进 1，同 zk1756)
    env.press_key(DOWN)   # item 1: 光标居中
    env.press_key(DOWN)   # item 2: 去坏点阈值
    env.state_is("focus_row", 2, "Bad Pixel focus moved to threshold")
    env.press_key(ENTER)  # LOCK
    env.state_is("lock_edit", 1, "Bad Pixel threshold entered LOCK")
    env.press_key(UP)     # 120 -> 121
    env.press_key(DOWN)   # 121 -> 120
    env.press_key(ENTER)  # UNLOCK
    env.state_is("lock_edit", 0, "Bad Pixel threshold exited LOCK")
    thr_fields = _requests(env.drain(0.3), "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD")
    thr_vals = [f.get("threshold") for f in thr_fields]
    env.check("Bad Pixel threshold steps raw value by 1 (120->121->120)",
              thr_vals == [121, 120], thr_fields)

    env.notify("UiNotificationInfraredBadPixelThreshold", {"minValue": 0, "maxValue": 10, "defaultValue": 1})
    env.drain(0.15)
    env.press_key(ENTER)  # LOCK
    env.press_key(DOWN)   # 1 -> 0
    env.press_key(DOWN)   # 0 -> 0 (clamp)
    env.press_key(ENTER)  # UNLOCK
    bp_low = [f.get("threshold") for f in _requests(env.drain(0.3), "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD")]
    env.check("Bad Pixel threshold clamps at min=0 without underflow", bp_low == [0, 0], bp_low)
    env.check("Bad Pixel threshold displays 0 at min=0", "0" in _visible_texts(env), _visible_texts(env))

    env.notify("UiNotificationInfraredBadPixelThreshold", {"minValue": 20, "maxValue": 32, "defaultValue": 31})
    env.drain(0.15)
    env.press_key(ENTER)  # LOCK
    env.press_key(UP)     # 31 -> 32
    env.press_key(UP)     # 32 -> 32 (clamp)
    env.press_key(ENTER)  # UNLOCK
    bp_high = [f.get("threshold") for f in _requests(env.drain(0.3), "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD")]
    env.check("Bad Pixel threshold clamps at max=32", bp_high == [32, 32], bp_high)

    env.notify("UiNotificationInfraredBadPixelThreshold", {"minValue": 0, "maxValue": 1000, "defaultValue": 120})
    env.drain(0.15)

    # 5c. 水平移动 LOCK (item 3: UP -> 右=4, DOWN -> 左=3)
    env.press_key(DOWN)   # item 3: 水平移动
    env.press_key(ENTER)
    env.press_key(UP)
    env.press_key(DOWN)
    env.press_key(ENTER)
    mvx_fields = _requests(env.drain(0.25), "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL")
    mvx_dirs = [f.get("cursorOperation") for f in mvx_fields if f.get("operationType") == 2]
    env.check("Bad Pixel Move X sends right(4) then left(3)", mvx_dirs == [4, 3], mvx_fields)

    # 5d. 清空坏点表弹窗 (item 7) -> ESC 取消后焦点仍停在底栏 item 7
    for _ in range(4):
        env.press_key(DOWN)  # item 3 -> 7: 清空坏点表
    env.state_is("focus_row", 7, "Bad Pixel focus moved to Clear BP Table")
    env.press_key(ENTER)
    env.state_is("popup_depth", 1, "Clear Bad Pixel modal opened")
    env.esc()
    env.state_is("popup_depth", 0, "Clear Bad Pixel modal cancelled")
    env.state_is("bp_bar", 1, "Bad Pixel bottom bar stays active after modal cancel")

    # 5e. OSD 规则与退出恢复：
    #     - 总开关 all=0 时切到 OSD-Off 透明屏，坏点菜单也不显示；all=1 回到当前坏点页只显示校准菜单。
    #     - 日期时间开关 datetime 为 ROE_S8：-1 不变、0 隐藏、1 显示；坏点页内始终不显示日期时间，
    #       退出后严格按当前开关恢复，不得把 0 误恢复成显示。
    env.notify("UiNotificationOsdShowSwitch", {"all": 0, "datetime": -1})
    env.sim.ping()
    env.state_is("osd_all", 0, "OsdShowSwitch all=0 turns OSD off on Bad Pixel page")
    env.state_is("osd_off_active", 1, "OSD off loads the minimal transparent screen")
    env.state_is("main_active", 0, "Main screen is inactive while OSD is off")
    env.check("OSD off hides even the dedicated Bad Pixel menu", _visible_texts(env) == [], _visible_texts(env))
    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": -1})
    env.sim.ping()
    env.state_is("osd_all", 1, "OsdShowSwitch all=1 restores OSD")
    env.state_is("main_active", 1, "OSD on returns to the main screen")
    env.state_is("osd_off_active", 0, "OSD-Off transparent screen is left")
    env.state_is("page", 8, "OSD toggle preserves Bad Pixel page")
    env.state_is("top_bar_hidden", 1, "TopBar stays hidden on Bad Pixel after OSD on")
    env.state_is("roll_hidden", 1, "RollScale stays hidden on Bad Pixel after OSD on")
    env.state_is("pitch_hidden", 1, "PitchScale stays hidden on Bad Pixel after OSD on")
    bp_after_osd = _visible_texts(env)
    env.check("OSD on on Bad Pixel shows only calibration menu again",
              all(text in bp_after_osd for text in bp_zh_labels)
              and not any("-" in t and ":" in t for t in bp_after_osd)
              and not any("%" in t for t in bp_after_osd), bp_after_osd)

    env.notify("UiNotificationOsdShowSwitch", {"all": -1, "datetime": 0})
    env.sim.ping()
    env.state_is("osd_all", 1, "OsdShowSwitch all=-1 keeps OSD on")
    env.state_is("osd_datetime", 0, "OsdShowSwitch datetime=0 hides datetime")
    env.check("Bad Pixel still shows only calibration menu with datetime off",
              not any("-" in t and ":" in t for t in _visible_texts(env)), _visible_texts(env))

    # 让 OSD 总开关在坏点页内关闭后再 ESC 退出：退出时不得把 OSD 重新点亮。
    env.notify("UiNotificationOsdShowSwitch", {"all": 0, "datetime": -1})
    env.sim.ping()
    env.esc()
    bp_off = env.drain(0.25)
    bp_fields = _requests(bp_off, "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL")
    env.check("Leaving Bad Pixel page disables manual mode",
              any(f.get("operationType") == 1 and f.get("functionOperation") == 0 for f in bp_fields), bp_fields)
    env.state_is("page", 6, "ESC from Bad Pixel returned to IR ISP")
    env.state_is("drawer_visible", 1, "ESC from Bad Pixel restored drawer")
    env.state_is("bp_bar", 0, "ESC from Bad Pixel hid bad-pixel bottom bar")
    env.state_is("focus_row", 4, "ESC from Bad Pixel restored parent focus row 4")
    env.state_is("osd_off_active", 1, "OSD stays off after leaving Bad Pixel while all=0")
    env.check("Leaving Bad Pixel with OSD off keeps only transparent screen",
              _visible_texts(env) == [], _visible_texts(env))

    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": -1})
    env.sim.ping()
    env.state_is("osd_all", 1, "OsdShowSwitch all=1 after exit restores IR ISP UI")
    env.state_is("main_active", 1, "Main screen active again after exit + OSD on")
    env.state_is("drawer_visible", 1, "IR ISP drawer restored with OSD on")
    env.state_is("bp_bar", 0, "Bad Pixel bottom bar remains hidden after exit")
    env.state_is("top_bar_hidden", 0, "TopBar restored on IR ISP per OSD rules")
    env.state_is("bot_bar_hidden", 0, "BottomBar restored on IR ISP per OSD rules")
    env.state_is("roll_hidden", 1, "RollScale stays hidden on IR ISP because drawer is open")
    env.state_is("pitch_hidden", 0, "PitchScale restored on IR ISP when tilt switch is on")
    env.state_is("osd_datetime", 0, "datetime=0 state preserved across exit")
    restored_texts = _visible_texts(env)
    env.check("ESC from Bad Pixel restores summary and battery per OSD rules",
              any("G1/S1" in t for t in restored_texts)
              and any("%" in t for t in restored_texts), restored_texts)
    env.check("datetime=0 keeps clock hidden after leaving Bad Pixel",
              not any("-" in t and ":" in t for t in restored_texts), restored_texts)

    env.notify("UiNotificationOsdShowSwitch", {"all": -1, "datetime": 1})
    env.sim.ping()
    env.state_is("osd_datetime", 1, "OsdShowSwitch datetime=1 re-enables datetime")
    restored_clock = _visible_texts(env)
    env.check("ESC from Bad Pixel restores clock when datetime=1",
              any("-" in t and ":" in t for t in restored_clock), restored_clock)
    top_visible = [n for root, n, _, _, _ in _kit.walk_geo_nodes(env.geo())
                   if root == "screen" and not n.get("hidden") and n.get("y", 1024) < 64]
    env.check("ESC from Bad Pixel restores TopBar visible content", len(top_visible) > 0,
              [n.get("text") for n in top_visible])

    # 退出到 LIVE 后，横滚/俯仰与实况底栏按当前 OSD 规则完整恢复。
    env.force_close_menu()
    env.state_is("page", 0, "Closed IR menu back to LIVE after Bad Pixel flow")
    env.state_is("top_bar_hidden", 0, "TopBar visible in LIVE")
    env.state_is("bot_bar_hidden", 0, "BottomBar visible in LIVE")
    env.state_is("roll_hidden", 0, "RollScale restored in LIVE after leaving Bad Pixel")
    env.state_is("pitch_hidden", 0, "PitchScale restored in LIVE after leaving Bad Pixel")
    live_texts = _visible_texts(env)
    env.check("LIVE HUD summary, clock and battery restored after Bad Pixel flow",
              any("G1/S1" in t for t in live_texts)
              and any("-" in t and ":" in t for t in live_texts)
              and any("%" in t for t in live_texts), live_texts)
    # 回到红外 ISP 并定位 row 4，保持后续 NUC 用例的前置状态。
    _open_l1_row(env, 2)
    env.state_is("page", 6, "Re-opened IR ISP page after LIVE restore check")
    for _ in range(4):
        env.press_key(DOWN)
    env.state_is("focus_row", 4, "IR ISP focus positioned at row 4 for NUC flow")

    # 6. NUC 仅 0/1/3，执行请求携带当前模式。
    # 返回焦点恢复：上一步从「手动去坏点」(row 4) 进入坏点页，ESC 返回红外 ISP
    # 后焦点停在 row 4（而非旧行为的 row 0），故只需 DOWN 一次到 row 5 NUC 校正。
    for _ in range(1):
        env.press_key(DOWN)  # row 4 -> row 5: NUC 校正
    env.press_key(ENTER)
    env.state_is("page", 7, "Opened NUC page")
    env.state_is("aux_card", 1, "NUC status card visible")
    env.state_is("drawer_rows", 2, "NUC page has mode and run rows")
    nuc_modes = []
    for expected_label in ("渐晕校正", "快门校正", "背景校正"):
        env.press_key(ENTER)  # LOCK
        env.press_key(UP)
        env.press_key(ENTER)  # 确认模式
        env.check("NUC mode label %s" % expected_label,
                  expected_label in _visible_texts(env), _visible_texts(env))
        env.press_key(DOWN)
        env.press_key(ENTER)  # 立即执行
        nuc_run = env.drain(0.25)
        vals = [f["operationType"] for f in _requests(nuc_run, "MSG_4_REQ_RES_INFRARED_SD_NUC")]
        env.check("NUC run sends selected mode", len(vals) == 1, vals)
        if vals:
            nuc_modes.append(vals[0])
        env.press_key(UP)
    env.check("NUC mode cycle is exactly 0/1/3", nuc_modes == [3, 0, 1], nuc_modes)

    # 7. 系统信息为只读页：产品型号/版本/六项自检，不产生修改请求。
    _open_l1_row(env, 6)
    env.state_is("page", 16, "Opened System page")
    for _ in range(6):
        env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("page", 17, "Opened read-only System Info page")
    env.state_is("drawer_rows", 8, "System Info has model/version/six self-test rows")
    info_open = env.drain(0.4)
    info_texts = _visible_texts(env)
    env.check("System Info shows product/version and six self-test items",
              all(text in info_texts for text in (
                  "产品型号", "BS7535", "软件版本", "可见光光学模组", "红外热成像模组", "存储卡 (SD)",
                  "无线通信模组", "激光测距仪", "电子罗盘传感器")), info_texts)
    env.check("System Info requests controller version",
              any(h["msg_name"] == "MSG_4_REQ_RES_GET_VERSION_INFO" for h in info_open),
              [h["msg_name"] for h in info_open])
    tx_before = len(env.model.tx_history)
    env.press_key(ENTER)  # row 0: 产品型号（只读）
    env.state_is("lock_edit", 0, "System Info row 0 ENTER does not enter LOCK")
    env.state_is("page", 17, "System Info row 0 ENTER stays on System Info page")
    env.press_key(DOWN)
    env.press_key(DOWN)   # row 2: 自检项（只读）
    env.press_key(ENTER)
    env.state_is("lock_edit", 0, "System Info self-test row ENTER does not enter LOCK")
    env.state_is("page", 17, "System Info self-test row ENTER stays on System Info page")
    env.press_key(UP)
    env.press_key(DOWN)
    env.drain(0.2)
    env.check("System Info navigation sends no IPC requests",
              len(env.model.tx_history) == tx_before, env.model.tx_history[tx_before:])

    # 8. 罗盘磁偏角 0.01° 步进与 24 点校准保存/放弃流程。
    _open_l1_row(env, 3)
    env.state_is("page", 13, "Opened Compass page")
    env.press_key(DOWN)  # row 1: 磁偏角补偿

    env.notify("UiNotificationInitialMagneticDeclination", {"magneticDeclination": 179.99})
    env.press_key(ENTER)
    env.state_is("lock_edit", 1, "Declination entered LOCK mode")
    env.press_key(UP)
    env.press_key(UP)
    env.press_key(ENTER)
    env.state_is("lock_edit", 0, "Declination commits on single ENTER")
    h_dec1 = env.drain(0.25)
    vals1 = [f["declination"] for f in _requests(h_dec1, "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION")]
    env.check("declination +180 clamp", len(vals1) == 1 and abs(vals1[0] - 180.0) < 1e-4, vals1)

    env.notify("UiNotificationInitialMagneticDeclination", {"magneticDeclination": -179.99})
    env.press_key(ENTER)
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(UP)
    env.press_key(ENTER)
    h_dec2 = env.drain(0.25)
    vals2 = [f["declination"] for f in _requests(h_dec2, "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION")]
    env.check("declination -180 clamp & step 0.01", len(vals2) == 1 and abs(vals2[0] - (-179.99)) < 1e-4, vals2)

    env.notify("UiNotificationInitialMagneticDeclination", {"magneticDeclination": 0.0})
    env.press_key(ENTER)
    env.press_key(DOWN)
    env.press_key(UP)
    env.press_key(UP)
    env.press_key(ENTER)
    h_dec3 = env.drain(0.25)
    vals3 = [f["declination"] for f in _requests(h_dec3, "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION")]
    env.check("declination zero crossing 0.01", len(vals3) == 1 and abs(vals3[0] - 0.01) < 1e-4, vals3)

    env.press_key(DOWN)  # row 2: 开始校准
    env.press_key(ENTER)
    env.state_is("page", 14, "Opened Compass Calibration page")
    env.state_is("aux_card", 2, "CalibCard visible (aux=2)")
    env.state_is("popup_depth", 0, "Calib collecting starts without modal")
    env.state_is("roll_hidden", 1, "Roll hidden during compass cal")
    env.state_is("pitch_hidden", 1, "Pitch hidden during compass cal")

    env.notify("UiNotificationCompassCalibrationScore", {"score": 255, "totalPoints": 24, "calibratedPoints": 19})
    env.state_is("popup_depth", 0, "Collecting 19/24 stays on CalibCard")
    cal_texts_zh = _visible_texts(env)
    env.check("CalibCard shows Chinese planar calibration copy",
              "电子罗盘 · 平面校准 (采集中)" in cal_texts_zh
              and "2. 水平面内匀速旋转一周（俯仰±10°内）" in cal_texts_zh,
              cal_texts_zh)
    cal_note_zh = [t for t in cal_texts_zh if "360°" in t]
    env.check("calNote renders multi-line without literal backslash-n",
              len(cal_note_zh) == 1 and "\n" in cal_note_zh[0] and "\\n" not in cal_note_zh[0],
              cal_note_zh)
    _kit.audit_geo_clean(env, "calib_collecting")

    for lang_id, expected_step2 in (
        (1, "2. Rotate 360° level smoothly (pitch ±10°)"),
        (2, "2. Поворот 360° в горизонте (±10°)"),
        (0, "2. 水平面内匀速旋转一周（俯仰±10°内）"),
    ):
        env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": lang_id})
        env.drain(0.1)
        lang_texts = _visible_texts(env)
        env.check("CalibCard step2 i18n lang=%d" % lang_id,
                  expected_step2 in lang_texts, lang_texts)
        _kit.audit_geo_clean(env, "calib_collecting_lang_%d" % lang_id)

    env.notify("UiNotificationCompassCalibrationScore", {"score": 92, "totalPoints": 24, "calibratedPoints": 24})
    env.state_is("popup_depth", 1, "SaveCalModal auto-opens side-by-side at 24/24")
    _kit.audit_geo_clean(env, "calib_save_modal")
    env.press_key(ENTER)
    env.state_is("popup_depth", 0, "SaveCalModal closed after confirm")
    env.state_is("page", 13, "Save exit from compass cal returns to 04 Compass")
    env.state_is("focus_row", 2, "Save exit from compass cal restores focus to row 2")
    handled = env.drain(0.35)
    stop_msgs = [f["saveFlag"] for f in _requests(handled, "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION")]
    env.check("sent STOP_CALIBRATION saveFlag=1", 1 in stop_msgs, stop_msgs)

    # 低分 (<10) 自动默认聚焦 [放弃] (saveFlag=0)；焦点已恢复在 row 2，直接 ENTER 重进。
    env.press_key(ENTER)
    env.state_is("page", 14, "Re-entered CalibCard for low-score check")
    env.notify("UiNotificationCompassCalibrationScore", {"score": 5, "totalPoints": 24, "calibratedPoints": 24})
    env.state_is("popup_depth", 1, "Low score opens SaveCalModal")
    _kit.audit_geo_clean(env, "calib_low_score_modal")
    env.press_key(ENTER)
    env.state_is("page", 13, "Discard exit from compass cal returns to 04 Compass")
    env.state_is("focus_row", 2, "Discard exit from compass cal restores focus to row 2")
    handled2 = env.drain(0.35)
    stop_msgs2 = [f["saveFlag"] for f in _requests(handled2, "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION")]
    env.check("low score defaults to discard saveFlag=0", 0 in stop_msgs2, stop_msgs2)

    # 采集中按 ESC 中途取消，同样回到 04 罗盘并恢复焦点至 row 2。
    env.press_key(ENTER)
    env.state_is("page", 14, "Entered CalibCard for mid-collection ESC check")
    env.esc()
    env.state_is("page", 13, "ESC cancel from compass cal returns to 04 Compass")
    env.state_is("focus_row", 2, "ESC cancel from compass cal restores focus to row 2")
    handled3 = env.drain(0.35)
    stop_msgs3 = [f["saveFlag"] for f in _requests(handled3, "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION")]
    env.check("ESC cancel sends STOP_CALIBRATION saveFlag=0", 0 in stop_msgs3, stop_msgs3)

    # 9. 测距仅电源/频率/时长，时长协议值为分钟。
    _open_l1_row(env, 9)
    env.state_is("page", 12, "Opened LRF page")
    env.state_is("drawer_rows", 3, "LRF has only power/frequency/duration rows")
    lrf_texts = _visible_texts(env)
    env.check("LRF labels and minute unit visible",
              all(text in lrf_texts for text in ("测距机电源", "测距频率", "持续时长（分钟）")), lrf_texts)
    env.press_key(ENTER)  # 电源
    env.press_key(DOWN)
    env.press_key(ENTER)  # 频率 LOCK
    env.press_key(UP)
    env.press_key(ENTER)
    env.press_key(DOWN)
    env.press_key(ENTER)  # 时长 LOCK
    env.press_key(UP)     # 10 -> 30 分钟
    env.press_key(ENTER)
    lrf_reqs = env.drain(0.35)
    power = _requests(lrf_reqs, "MSG_4_REQ_RES_RANGE_FINDER_OPERATE")
    freq = _requests(lrf_reqs, "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST")
    duration = _requests(lrf_reqs, "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST")
    env.check("LRF power request sent", any(f.get("sw") == 1 for f in power), power)
    env.check("LRF frequency request sent", any(f.get("freq") == 1 for f in freq), freq)
    env.check("LRF duration request uses minutes", any(f.get("duration") == 30 for f in duration), duration)

    # 10. 媒体配置：拍照/录像已移到一级菜单「05 拍照与录像」（见 10b），本页只剩
    #     后坐力预录 / 麦克风录音 / 保存媒体设置 三项，不再发拍照、录像请求。
    _open_l1_row(env, 6)
    env.state_is("page", 16, "Opened System page")
    for _ in range(3):
        env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("page", 20, "Opened Media Config page")
    env.state_is("drawer_rows", 3, "Media Config has only RAV/mic/save rows")
    media_texts = _visible_texts(env)
    expected_media_rows = ["后坐力预录 (RAV)", "麦克风录音", "保存媒体设置"]
    env.check("Media Config row set matches current source",
              all(t in media_texts for t in expected_media_rows), media_texts)
    env.check("Media Config no longer holds Capture/Record rows",
              not any(t in ("拍照", "录像") for t in media_texts), media_texts)
    env.check("Media Config drops burst/max-record/RAV-duration rows",
              not any(("连拍" in t or "单段最长" in t or "预录时长" in t) for t in media_texts), media_texts)

    tx_before = len(env.model.tx_history)
    # row 0: 后坐力预录开关 -> SET_USER_MEDIA_CONFIG recoilPreRecordSwitch
    env.press_key(ENTER)
    rav = _requests(env.drain(0.35), "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG")
    env.check("RAV switch request sent", len(rav) >= 1 and "recoilPreRecordSwitch" in rav[0], rav)
    # row 1: 麦克风录音开关 -> SET_USER_MEDIA_CONFIG micSwitch
    env.press_key(DOWN)
    env.press_key(ENTER)
    mic = _requests(env.drain(0.35), "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG")
    env.check("Mic switch request sent", len(mic) >= 1 and "micSwitch" in mic[0], mic)
    # row 2: 保存 -> SET_USER_MEDIA_CONFIG saveFlag=1
    env.press_key(DOWN)
    env.press_key(ENTER)
    save = _requests(env.drain(0.35), "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG")
    env.check("Save media request uses saveFlag=1", len(save) >= 1 and save[-1].get("saveFlag") == 1, save)
    media_reqs = [h["msg_name"] for h in env.model.tx_history[tx_before:]]
    env.check("Media Config sends no capture/record request",
              not any(n.endswith(("CAPTURE_MEDIA_FILE", "RECORD_MEDIA_FILE")) for n in media_reqs), media_reqs)
    env.state_is("rec_visible", 0, "Media Config leaves recording state untouched")

    # 10b. 05 拍照与录像（L1 第 5 行，cmd_id=10）：进入后隐藏抽屉，拍照/录像显示在底栏；
    # 录像带开关；主机替身回复请求并按协议通知驱动图标显隐；ESC 返回恢复菜单与焦点。
    def _tick(sec):
        """驱动主机周期模拟（GUI 中由 300ms 定时器调用 tick_simulations）。"""
        import time as _time
        end = _time.monotonic() + sec
        while _time.monotonic() < end:
            env.model.poll_and_handle()
            env.model.tick_simulations()
            _time.sleep(0.05)
        return env.model.drain_and_handle(settle=0.05)

    _open_l1_row(env, 4)
    env.state_is("page", 23, "L1 row 5 opened Capture & Record page")
    env.state_is("drawer_visible", 0, "Capture page hides the drawer")
    env.state_is("roll_hidden", 0, "Capture page keeps RollScale visible without drawer")
    env.state_is("pitch_hidden", 0, "Capture page keeps PitchScale visible")
    env.state_is("capture_bar", 1, "Capture page shows the bottom bar items")
    env.state_is("capture_focus", 0, "Focus starts on Capture item")
    cap_texts = _visible_texts(env)
    env.check("Capture page bottom bar shows Capture and Record only",
              "拍照" in cap_texts and "录像" in cap_texts, cap_texts)
    env.check("Capture page keeps bottom-left status summary visible",
              any("G1/S1" in t and "30.1G" in t for t in cap_texts), cap_texts)
    env.check("Capture page shows no drawer L1 rows", _l1_labels(env) == [], _l1_labels(env))
    env.notify("UiNotificationVideoZoomInfo", {"zoomValue": 8.0, "precision": 1})
    for lang_id, mode, cap_txt, rec_txt, pcol_txt, tag in (
        (0, 0, "拍照", "录像", "白热", "capture_zh"),
        (1, 3, "Capture", "Record", "Red Hot", "capture_en"),
        (2, 2, "Съёмка", "Запись", "Горяч. зел.", "capture_ru"),
    ):
        env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": lang_id})
        env.notify("UiNotificationInfraredPseudoColorMode", {"mode": mode})
        env.drain(0.15)
        cap_dump = _kit.audit_geo_clean(env, tag)
        cap_nodes = [n for n in geo.audit_geometry(cap_dump, 1280, 1024, 1280, 1024)["nodes"]
                     if n.root_name == "screen" and not n.hidden and n.y >= 960]
        summary_lbl = next((n for n in cap_nodes if n.cls == "label" and "G1/S1" in (n.text or "")), None)
        cap_lbl = next((n for n in cap_nodes if n.cls == "label" and n.text == cap_txt), None)
        rec_lbl = next((n for n in cap_nodes if n.cls == "label" and n.text == rec_txt), None)
        rec_item = rec_lbl.parent if rec_lbl else None
        rec_sw = next((n for n in cap_nodes
                       if rec_item is not None and n.parent is rec_item and n.w == 58 and n.h == 28), None)
        dt_lbl = next((n for n in cap_nodes if n.cls == "label" and "-" in (n.text or "") and ":" in (n.text or "")), None)
        cap_box = cap_lbl.parent.parent if (cap_lbl and cap_lbl.parent and cap_lbl.parent.parent) else None
        env.check("Capture page bottom bar layout (%s)" % tag,
                  summary_lbl is not None and pcol_txt in (summary_lbl.text or "")
                  and cap_box is not None and cap_lbl is not None and rec_lbl is not None
                  and rec_sw is not None and dt_lbl is not None
                  and summary_lbl.right <= cap_box.x
                  and abs((cap_box.x + cap_box.w / 2.0) - 640.0) <= 2.0
                  and rec_lbl.right <= rec_sw.x
                  and cap_box.right <= dt_lbl.x,
                  {
                      "summary": None if summary_lbl is None else (summary_lbl.text, summary_lbl.x, summary_lbl.right),
                      "cap_box": None if cap_box is None else (cap_box.x, cap_box.right, cap_box.w),
                      "rec_lbl": None if rec_lbl is None else (rec_lbl.x, rec_lbl.right),
                      "rec_sw": None if rec_sw is None else (rec_sw.x, rec_sw.right),
                      "dt": None if dt_lbl is None else (dt_lbl.x, dt_lbl.right),
                  })
    env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": 0})
    env.notify("UiNotificationInfraredPseudoColorMode", {"mode": 0})
    env.notify("UiNotificationVideoZoomInfo", {"zoomValue": 1.0, "precision": 1})
    env.drain(0.15)

    # 拍照：请求 0x03060000 -> 主机回复 -> 通知 action=1 显示相机图标 -> 0.8s 后 action=0 隐藏。
    env.press_key(ENTER)
    _tick(0.2)
    cap_reqs = [h["fields"] for h in env.model.tx_history
                if h["msg_name"] == "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE"]
    env.check("Capture request sent from bottom bar", len(cap_reqs) >= 1, cap_reqs)
    env.check("Host replied to capture request",
              any("CAPTURE_MEDIA_FILE" in r for r in env.model.covered_responses), sorted(env.model.covered_responses))
    env.state_is("capture_active", 1, "Capture start notification shows capture state")
    env.state_is("camera_icon_hidden", 0, "Capture start notification shows camera icon")
    _tick(1.0)
    env.state_is("capture_active", 0, "Capture end notification clears capture state")
    env.state_is("camera_icon_hidden", 1, "Capture end notification hides camera icon")

    # 录像：DOWN 切到录像项，ENTER 开启 -> recordSwitch=1，通知 countUpTime>=0 开关点亮并计时。
    env.press_key(DOWN)
    env.state_is("capture_focus", 1, "DOWN moves focus to Record item")
    env.press_key(UP)
    env.state_is("capture_focus", 0, "UP moves focus back to Capture item")
    rec_before = len([h for h in env.model.tx_history
                      if h["msg_name"] == "MSG_4_REQ_RES_RECORD_MEDIA_FILE"])
    env.press_key(DOWN)
    env.press_key(ENTER)
    _tick(0.2)
    rec_on = [h["fields"] for h in env.model.tx_history
              if h["msg_name"] == "MSG_4_REQ_RES_RECORD_MEDIA_FILE"]
    env.check("Record on request sent from bottom bar with switch=1",
              len(rec_on) == rec_before + 1 and rec_on[-1].get("recordSwitch") == 1, rec_on)
    env.state_is("rec_visible", 1, "Record start notification shows recording")
    _tick(2.3)
    st_rec = env.state()
    env.check("Record timer advances from host notifications",
              st_rec.get("record_sec", -1) >= 2, st_rec.get("record_sec"))
    # 再按 ENTER 关闭 -> recordSwitch=0，通知 countUpTime<0 隐藏。
    env.press_key(ENTER)
    _tick(0.2)
    rec_all = [h["fields"] for h in env.model.tx_history
               if h["msg_name"] == "MSG_4_REQ_RES_RECORD_MEDIA_FILE"]
    env.check("Record off request sent with switch=0",
              rec_all and rec_all[-1].get("recordSwitch") == 0, rec_all)
    env.state_is("rec_visible", 0, "Record stop notification hides recording")
    env.state_is("record_sec", -1, "Record stop uses countUpTime=-1")

    # ESC：返回主菜单，抽屉恢复，焦点仍停在「05 拍照与录像」行。
    env.esc()
    env.state_is("page", 1, "ESC returns to L1 menu")
    env.state_is("drawer_visible", 1, "ESC restores the drawer")
    env.state_is("capture_bar", 0, "ESC hides the capture bottom bar")
    env.state_is("focus_row", 4, "ESC restores focus to the Capture & Record row")
    env.check("L1 labels intact after return", _l1_labels(env) == L1_ZH, _l1_labels(env))

    # 11. 显示页包含姿态刻度开关，并实际控制实况姿态标尺显隐。
    _open_l1_row(env, 10)
    env.state_is("page", 15, "Opened Display page")
    env.state_is("drawer_rows", 9, "Display page has nine current rows")
    env.check("Display page includes attitude scale switch",
              "姿态标尺显示" in _visible_texts(env), _visible_texts(env))
    for _ in range(8):
        env.press_key(DOWN)
    env.press_key(ENTER)
    env.force_close_menu()
    env.state_is("roll_hidden", 1, "Attitude scale off hides RollScale in LIVE")
    env.state_is("pitch_hidden", 1, "Attitude scale off hides PitchScale in LIVE")

    # 11b. OSD 姿态标尺开关关闭时，切到坏点校准页再退出，标尺仍按开关保持隐藏（不会被误恢复）。
    _open_l1_row(env, 2)
    for _ in range(4):
        env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("page", 8, "Opened Bad Pixel page with attitude scale switch off")
    env.state_is("roll_hidden", 1, "Bad Pixel hides RollScale when tilt switch off")
    env.state_is("pitch_hidden", 1, "Bad Pixel hides PitchScale when tilt switch off")
    env.esc()
    env.state_is("page", 6, "Returned to IR ISP with attitude scale switch off")
    env.state_is("roll_hidden", 1, "RollScale stays hidden in IR ISP (drawer + tilt off)")
    env.state_is("pitch_hidden", 1, "PitchScale stays hidden after exit because tilt switch is off")
    env.force_close_menu()
    env.state_is("page", 0, "Back to LIVE with attitude scale switch off")
    env.state_is("roll_hidden", 1, "LIVE keeps RollScale hidden while tilt switch off")
    env.state_is("pitch_hidden", 1, "LIVE keeps PitchScale hidden while tilt switch off")

    # 12. 验证剩余全部 0..10 -> 0..100 参数的上下边界与 UI "0" 显示。
    def _check_0_10_row(default_ui, msg_name, field_name, label):
        env.press_key(ENTER)
        for _ in range(default_ui + 1):
            env.press_key(DOWN)
        env.press_key(ENTER)
        low_vals = [f.get(field_name) for f in _requests(env.drain(0.35), msg_name)]
        expected_low = [v * 10 for v in range(default_ui - 1, -1, -1)] + [0]
        env.check("%s clamps at UI 0 / wire 0" % label, low_vals == expected_low, low_vals)
        env.check("%s displays UI 0" % label, "0" in _visible_texts(env), _visible_texts(env))

        env.press_key(ENTER)
        for _ in range(11):
            env.press_key(UP)
        env.press_key(ENTER)
        high_vals = [f.get(field_name) for f in _requests(env.drain(0.35), msg_name)]
        expected_high = [10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 100]
        env.check("%s clamps at UI 10 / wire 100" % label, high_vals == expected_high, high_vals)

    # 12a. 02 可见光图像 (5 项) + 曝光设置 (3 项增益)
    _open_l1_row(env, 1)
    env.state_is("page", 4, "Opened Visible ISP page A08")
    _check_0_10_row(5, "MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST", "brightness", "vis_brightness")
    env.press_key(DOWN)   # row 1: 对比度
    _check_0_10_row(5, "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST", "contrast", "vis_contrast")
    env.press_key(DOWN)   # row 2: 透雾开关 (toggle)
    env.press_key(DOWN)   # row 3: 透雾强度
    _check_0_10_row(4, "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST", "intensity", "fog_intensity")
    env.press_key(DOWN)   # row 4: 图像增强（默认自动）
    env.state_is("drawer_rows", 8, "Vis ISP starts with 8 rows when image enhance is auto")
    env.check("Vis image enhance defaults to '自动'", "自动" in _visible_texts(env), _visible_texts(env))
    env.press_key(ENTER)  # LOCK 图像增强
    env.press_key(UP)     # 自动 -> 手动
    env.press_key(ENTER)  # UNLOCK
    enh_man_reqs = _requests(env.drain(0.25), "MSG_4_REQ_RES_CAMERA_IMAGE_ENHANCE_ADJUST")
    env.check("Switching image enhance to manual sends enhanceType=0 strength=50",
              enh_man_reqs and enh_man_reqs[-1] == {"enhanceType": 0, "strength": 50}, enh_man_reqs)
    env.state_is("drawer_rows", 9, "Manual image enhance expands strength sub-row (9 rows)")
    env.press_key(DOWN)   # row 5: 增强强度 (默认 5 -> 50)
    _check_0_10_row(5, "MSG_4_REQ_RES_CAMERA_IMAGE_ENHANCE_ADJUST", "strength", "vis_enhance_strength")
    env.press_key(UP)     # row 4: 图像增强
    env.press_key(ENTER)
    env.press_key(DOWN)   # 手动 -> 自动
    env.press_key(ENTER)
    enh_auto_reqs = _requests(env.drain(0.25), "MSG_4_REQ_RES_CAMERA_IMAGE_ENHANCE_ADJUST")
    env.check("Switching image enhance back to auto sends enhanceType=1 and collapses sub-row",
              enh_auto_reqs and enh_auto_reqs[-1].get("enhanceType") == 1, enh_auto_reqs)
    env.state_is("drawer_rows", 8, "Auto image enhance collapses strength sub-row (8 rows)")
    env.press_key(DOWN)   # row 5: 饱和度
    _check_0_10_row(5, "MSG_4_REQ_RES_CAMERA_SATURATION_ADJUST", "saturation", "vis_saturation")
    env.press_key(DOWN)   # row 6: 色调
    _check_0_10_row(5, "MSG_4_REQ_RES_CAMERA_HUE_ADJUST", "hue", "vis_hue")
    env.press_key(DOWN)   # row 7: 曝光设置
    env.press_key(ENTER)
    env.state_is("page", 5, "Opened Visible Exposure page A25")
    env.drain(0.2)

    def _check_0_100_gain_step(field_name, label):
        # 先丢弃上一步关闭单项自动时发出的曝光请求（值即默认 20），只统计本次步进的请求
        env.drain(0.3)
        env.press_key(ENTER)  # LOCK (默认 20)
        env.press_key(UP)     # 20 -> 21
        env.press_key(DOWN)   # 21 -> 20
        env.press_key(ENTER)  # UNLOCK
        step_vals = [f.get(field_name) for f in _requests(env.drain(0.3), "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")]
        env.check("%s defaults to 20 and steps 1:1 by 1 (20->21->20)" % label, step_vals == [21, 20], step_vals)

    env.press_key(ENTER)  # row 0: 自动曝光 -> 关（4 项初始自动）
    env.drain(0.2)
    env.press_key(DOWN)   # row 1: 自动曝光时间
    env.press_key(DOWN)   # row 2: 自动 ISP 增益
    env.press_key(ENTER)  # 关 -> 展开 row 3: ISP 数字增益
    env.press_key(DOWN)   # row 3: ISP 数字增益
    _check_0_100_gain_step("manualIspDigitalGain", "isp_dgain")
    env.press_key(DOWN)   # row 4: 自动 Sensor 数增
    env.press_key(ENTER)  # 关 -> 展开 row 5: Sensor 数字增益
    env.press_key(DOWN)   # row 5: Sensor 数字增益
    _check_0_100_gain_step("manualSensorDigitalGain", "sensor_dgain")
    env.press_key(DOWN)   # row 6: 自动 Sensor 模增
    env.press_key(ENTER)  # 关 -> 展开 row 7: Sensor 模拟增益
    env.press_key(DOWN)   # row 7: Sensor 模拟增益
    _check_0_100_gain_step("manualSensorAnalogGain", "sensor_again")

    # 校验 3 项增益 0..100 边界钳位（1->0->0 与 99->100->100，UI 直接显示 0 / 100）
    env.model.state.update({
        "ae_auto": 0, "exposure_time_type": 1,
        "isp_dgain_type": 0, "sensor_dgain_type": 0, "sensor_again_type": 0,
        "isp_dgain": 1, "sensor_dgain": 1, "sensor_again": 1,
    })
    env.esc()
    env.press_key(ENTER)
    env.drain(0.25)
    env.press_key(DOWN)  # row 1: 自动曝光时间
    for field_name, label in (
        ("manualIspDigitalGain", "isp_dgain"),
        ("manualSensorDigitalGain", "sensor_dgain"),
        ("manualSensorAnalogGain", "sensor_again"),
    ):
        env.press_key(DOWN)  # 自动开关
        env.press_key(DOWN)  # 数值子行 (当前 1)
        env.press_key(ENTER)
        env.press_key(DOWN)  # 1 -> 0
        env.press_key(DOWN)  # 0 -> 0
        env.press_key(ENTER)
        low_vals = [f.get(field_name) for f in _requests(env.drain(0.25), "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")]
        env.check("%s clamps at min=0 and displays '0'" % label,
                  low_vals == [0, 0] and "0" in _visible_texts(env), low_vals)

    env.model.state.update({
        "ae_auto": 0, "exposure_time_type": 1,
        "isp_dgain_type": 0, "sensor_dgain_type": 0, "sensor_again_type": 0,
        "isp_dgain": 99, "sensor_dgain": 99, "sensor_again": 99,
    })
    env.esc()
    env.press_key(ENTER)
    env.drain(0.25)
    env.press_key(DOWN)  # row 1: 自动曝光时间
    for field_name, label in (
        ("manualIspDigitalGain", "isp_dgain"),
        ("manualSensorDigitalGain", "sensor_dgain"),
        ("manualSensorAnalogGain", "sensor_again"),
    ):
        env.press_key(DOWN)  # 自动开关
        env.press_key(DOWN)  # 数值子行 (当前 99)
        env.press_key(ENTER)
        env.press_key(UP)    # 99 -> 100
        env.press_key(UP)    # 100 -> 100
        env.press_key(ENTER)
        high_vals = [f.get(field_name) for f in _requests(env.drain(0.25), "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")]
        env.check("%s clamps at max=100 and displays '100'" % label,
                  high_vals == [100, 100] and "100" in _visible_texts(env), high_vals)

    # 12b. 03 红外图像 (亮度、对比度)
    _open_l1_row(env, 2)
    env.state_is("page", 6, "Re-opened Infrared ISP page A09")
    _check_0_10_row(5, "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST", "brightness", "ir_brightness")
    env.press_key(DOWN)   # row 1: 对比度
    _check_0_10_row(5, "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST", "contrast", "ir_contrast")

    # 12c. 11 显示设置 (主显示亮度、对比度)
    _open_l1_row(env, 10)
    env.state_is("page", 15, "Re-opened Display page A14")
    env.press_key(DOWN)   # row 1: 扩展显示开关
    env.press_key(DOWN)   # row 2: 主显示亮度
    _check_0_10_row(5, "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST", "brightness", "main_brightness")
    env.press_key(DOWN)   # row 3: 主显示对比度
    _check_0_10_row(5, "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST", "contrast", "main_contrast")
    env.force_close_menu()

    # 12d. 7.2.10 可见光曝光信息获取 (0x03040109)、进页不重发 7.2.1、0 无效、总自动/手动单项自动、1/5/50ms 步进
    env.model.state.update({
        "ae_auto": 1,
        "exposure_time_type": 1,
        "isp_dgain_type": 1,
        "sensor_dgain_type": 1,
        "sensor_again_type": 1,
        "exposure_us": 7000,
        "min_exposure_us": 100,
        "max_exposure_us": 33000,
        "exp_info_min_us": 2000,
        "exp_info_max_us": 250000,
        "isp_dgain": 40,
        "sensor_dgain": 60,
        "sensor_again": 80,
    })
    _open_l1_row(env, 1)
    env.state_is("page", 4, "Opened Visible ISP page for 7.2.10 test")
    for _ in range(7):
        env.press_key(DOWN)  # row 7: 曝光与增益
    env.press_key(ENTER)
    env.state_is("page", 5, "Entered Visible Exposure page A25 (total auto)")
    exp_enter = env.drain(0.3)
    env.check("Entering VisExp requests ONLY GET_CAMERA_EXPOSURE_INFO (not GET_VIDEO_INPUT_CAMERA_PARA)",
              any(h["msg_name"] == "MSG_4_REQ_RES_GET_CAMERA_EXPOSURE_INFO" for h in exp_enter)
              and not any(h["msg_name"] == "MSG_4_REQ_RES_GET_VIDEO_INPUT_CAMERA_PARA" for h in exp_enter),
              [h["msg_name"] for h in exp_enter])
    env.state_is("ae_auto", 1, "Synced ae_auto=1 from GET_CAMERA_EXPOSURE_INFO")
    env.state_is("drawer_rows", 5, "Total auto mode renders 5 read-only/toggle rows")
    env.state_is("min_exposure_us", 2000, "Synced min_exposure_us=2000 from 7.2.10")
    env.state_is("max_exposure_us", 250000, "Synced max_exposure_us=250000 from 7.2.10")
    auto_texts = _visible_texts(env)
    env.check("Total auto hides numeric values and shows '自动'",
              "自动" in auto_texts and "7 ms" not in auto_texts, auto_texts)

    # Row 0: 自动曝光 开 -> 关，下方 4 项初始均为自动 (5 行)，且 7.2.9 发送 0xFFFFFFFF / 0xFF
    env.press_key(ENTER)
    t_man = _requests(env.drain(0.25), "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")
    env.check("AE ON->OFF initializes all 4 sub-items auto in 7.2.9",
              t_man and t_man[-1]["exposureType"] == 0
              and t_man[-1]["exposureTimeUs"] == 0xFFFFFFFF
              and t_man[-1]["manualIspDigitalGain"] == 0xFF
              and t_man[-1]["manualSensorDigitalGain"] == 0xFF
              and t_man[-1]["manualSensorAnalogGain"] == 0xFF, t_man)
    env.state_is("drawer_rows", 5, "AE manual with 4 sub-autos keeps 5 rows")
    env.press_key(DOWN)   # row 1: 自动曝光时间
    env.press_key(ENTER)  # 关 -> 展开曝光时间行，7.2.9 仅曝光时间发实值，3 增益发 0xFF
    t_sub = _requests(env.drain(0.25), "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")
    env.check("Disabling exp_time_auto sends exposureTimeUs=7000 while gains stay 0xFF",
              t_sub and t_sub[-1]["exposureType"] == 0
              and t_sub[-1]["exposureTimeUs"] == 7000
              and t_sub[-1]["manualIspDigitalGain"] == 0xFF
              and t_sub[-1]["manualSensorDigitalGain"] == 0xFF
              and t_sub[-1]["manualSensorAnalogGain"] == 0xFF, t_sub)
    env.state_is("drawer_rows", 6, "Expanded exposure time adds numeric row (6 rows)")
    env.press_key(DOWN)   # row 2: 曝光时间 (7 ms)
    env.check("Manual exposure time displays integer '7 ms'",
              "7 ms" in _visible_texts(env), _visible_texts(env))

    # 锁定曝光时间 (row 2): 1/5/50ms 递增 7->8->9->10->15->...->95->100->150->200->250->250
    env.press_key(ENTER)
    env.state_is("lock_edit", 1, "Exposure time entered LOCK")
    inc_expected_ms = (
        [8, 9, 10] + list(range(15, 101, 5)) + [150, 200, 250, 250]
    )
    inc_got_us = []
    inc_got_texts = []
    for exp_ms in inc_expected_ms:
        env.press_key(UP)
        h_step = env.drain(0.2)
        reqs = _requests(h_step, "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")
        if reqs:
            inc_got_us.append(reqs[-1].get("exposureTimeUs"))
        vis = _visible_texts(env)
        inc_got_texts.append(("%d ms" % exp_ms) in vis)
    env.check("Exposure segmented step-up [1ms/5ms/50ms] and max clamp (250000us)",
              inc_got_us == [v * 1000 for v in inc_expected_ms] and all(inc_got_texts),
              {"us": inc_got_us, "texts_ok": inc_got_texts})

    # 递减 250 -> 200 -> 150 -> 100 -> 95 -> ... -> 10 -> 9 -> ... -> 2 -> 2
    dec_expected_ms = (
        [200, 150, 100] + list(range(95, 9, -5)) + [9, 8, 7, 6, 5, 4, 3, 2, 2]
    )
    dec_got_us = []
    dec_got_texts = []
    for exp_ms in dec_expected_ms:
        env.press_key(DOWN)
        h_step = env.drain(0.2)
        reqs = _requests(h_step, "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")
        if reqs:
            dec_got_us.append(reqs[-1].get("exposureTimeUs"))
        vis = _visible_texts(env)
        dec_got_texts.append(("%d ms" % exp_ms) in vis)
    env.check("Exposure segmented step-down [50ms/5ms/1ms] with 100/10 stops and min clamp (2000us)",
              dec_got_us == [v * 1000 for v in dec_expected_ms] and all(dec_got_texts),
              {"us": dec_got_us, "texts_ok": dec_got_texts})
    env.press_key(ENTER)
    env.state_is("lock_edit", 0, "Exposure time exited LOCK")

    # 7.2.10 返回 min=0 max=0（无效）应保留当前 [2000..250000]；全手动 4 项展开共 9 行
    env.model.state.update({
        "ae_auto": 0,
        "exposure_time_type": 0,
        "isp_dgain_type": 0,
        "sensor_dgain_type": 0,
        "sensor_again_type": 0,
        "exposure_us": 15000,
        "exp_info_min_us": 0,
        "exp_info_max_us": 0,
        "isp_dgain": 30,
        "sensor_dgain": 50,
        "sensor_again": 70,
    })
    env.esc()
    env.state_is("page", 4, "ESC back to Vis ISP")
    env.press_key(ENTER)
    env.drain(0.3)
    env.state_is("page", 5, "Re-entered VisExp page (all manual)")
    env.state_is("drawer_rows", 9, "All-4-manual mode expands to 9 rows")
    env.state_is("min_exposure_us", 2000, "7.2.10 min=0 preserved min_exposure_us=2000")
    env.state_is("max_exposure_us", 250000, "7.2.10 max=0 preserved max_exposure_us=250000")

    # 亚毫秒下限 (100us -> 0 ms) 与非整五上限 (33000us -> 33 ms)
    env.model.state.update({
        "ae_auto": 0,
        "exposure_time_type": 0,
        "isp_dgain_type": 1,
        "sensor_dgain_type": 1,
        "sensor_again_type": 1,
        "exposure_us": 2000,
        "exp_info_min_us": 100,
        "exp_info_max_us": 33000,
        "isp_dgain": 20,
        "sensor_dgain": 20,
        "sensor_again": 20,
    })
    env.esc()
    env.press_key(ENTER)
    env.drain(0.3)
    env.state_is("page", 5, "Re-entered VisExp page (sub-ms)")
    env.state_is("exposure_us", 2000, "Synced 2000us")
    env.press_key(DOWN)  # row 1: 自动曝光时间
    env.press_key(DOWN)  # row 2: 曝光时间
    env.press_key(ENTER)
    sub_down_us = []
    for _ in range(3):  # 2000 -> 1000 -> 100 -> 100
        env.press_key(DOWN)
        reqs = _requests(env.drain(0.2), "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")
        if reqs:
            sub_down_us.append(reqs[-1].get("exposureTimeUs"))
    env.check("Sub-ms min clamp 2000 -> 1000 -> 100 -> 100 and displays '0 ms'",
              sub_down_us == [1000, 100, 100] and "0 ms" in _visible_texts(env),
              {"us": sub_down_us, "texts": _visible_texts(env)})
    sub_up_us = []
    for _ in range(15):  # 0->1..10(10步), 10->15->20->25->30->33(5步)
        env.press_key(UP)
        reqs = _requests(env.drain(0.2), "MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST")
        if reqs:
            sub_up_us.append(reqs[-1].get("exposureTimeUs"))
    env.check("Step up from 100us reaches 1000us then 30000us -> 33000us (5ms band)",
              sub_up_us[0] == 1000 and sub_up_us[-2:] == [30000, 33000] and "33 ms" in _visible_texts(env),
              {"us": sub_up_us, "texts": _visible_texts(env)})
    env.press_key(ENTER)
    env.state_is("lock_edit", 0, "Sub-ms exposure test exited LOCK")
    env.force_close_menu()

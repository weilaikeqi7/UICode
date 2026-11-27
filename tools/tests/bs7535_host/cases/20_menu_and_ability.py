"""20 menu_and_ability：L1 稳定路由、15色伪彩、红外/NUC/坏点、罗盘、测距与显示。"""

import _kit

NAME = "20_menu_and_ability"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4

L1_ZH = [
    "01 观察模式", "02 可见光图像", "03 红外图像", "04 罗盘姿态", "05 分划板",
    "06 系统设置", "07 红外伪彩", "08 媒体回放", "09 激光测距", "10 显示设置",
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

    # 1. L1 顺序固定为 观察/可见光/红外/罗盘/分划板/系统/伪彩/回放/测距/显示。
    env.open_menu()
    env.state_is("drawer_rows", 10, "Full BS7535 L1 has 10 rows")
    env.check("L1 labels follow stable design order", _l1_labels(env) == L1_ZH, _l1_labels(env))

    # 2. 能力裁剪只移除行，不重排稳定 cmd_id：裁剪后第 4/5 行仍分别路由到分划板/系统。
    env.notify("UiNotificationDeviceAbility", _ability(compass=0, range_finder=0))
    pruned = [label for label in L1_ZH if not label.startswith(("04 ", "09 "))]
    env.state_is("drawer_rows", 8, "Pruned L1 drops Compass and LRF -> 8 rows")
    env.check("Pruned L1 preserves relative order", _l1_labels(env) == pruned, _l1_labels(env))
    _open_l1_row(env, 3)
    env.state_is("page", 9, "Pruned row 4 still routes by cmd_id=4 to Reticle")
    _open_l1_row(env, 4)
    env.state_is("page", 16, "Pruned row 5 still routes by cmd_id=5 to System")

    env.notify("UiNotificationDeviceAbility", _ability())
    env.force_close_menu()
    env.open_menu()
    env.state_is("drawer_rows", 10, "Restored L1 back to 10 rows")

    # 3. 伪彩只有一行 LOCK；M 确认预览值，ESC 取消并恢复快照。
    _open_l1_row(env, 6)
    env.state_is("page", 3, "Opened PseudoColor page A15")
    env.state_is("drawer_rows", 1, "A15 has exactly one pseudo-color row")
    pseudo_texts = _visible_texts(env)
    env.check("A15 shows one pseudo mode row", pseudo_texts.count("伪彩模式") == 1, pseudo_texts)
    env.press_key(ENTER)
    env.state_is("lock_edit", 1, "PseudoColor entered LOCK mode")
    env.check("A15 LOCK tag visible", "L2 · LOCK" in _visible_texts(env), _visible_texts(env))
    env.press_key(DOWN)   # 0 - 1 wrap -> 14
    env.state_is("pseudo_color", 14, "Wrapped to pseudo_color=14 (no <8 cap)")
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

    # 4. 红外增强默认 50、步进 10、范围 0..100；旧 scenario/defocus 页面不存在。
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
    env.press_key(UP)       # 默认 50 + 10
    env.press_key(ENTER)
    first_enhance = env.drain(0.3)
    first_vals = [f["strength"] for f in _requests(first_enhance, "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST")]
    env.check("IR enhance defaults to 50 and steps by 10", first_vals == [60], first_vals)

    env.press_key(ENTER)
    for _ in range(7):
        env.press_key(DOWN)  # 60 -> 0，额外一步验证下边界
    env.press_key(ENTER)
    low_enhance = env.drain(0.3)
    low_vals = [f["strength"] for f in _requests(low_enhance, "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST")]
    env.check("IR enhance clamps at 0", low_vals == [50, 40, 30, 20, 10, 0, 0], low_vals)

    env.press_key(ENTER)
    for _ in range(11):
        env.press_key(UP)    # 0 -> 100，额外一步验证上边界
    env.press_key(ENTER)
    high_enhance = env.drain(0.3)
    high_vals = [f["strength"] for f in _requests(high_enhance, "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST")]
    env.check("IR enhance clamps at 100", high_vals == [10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 100], high_vals)

    # 5. 新增手动去坏点页，并验证功能开关与页面清理请求。
    for _ in range(2):
        env.press_key(DOWN)  # row 4: 手动去坏点
    env.press_key(ENTER)
    env.state_is("page", 8, "Opened dedicated Bad Pixel page")
    env.state_is("drawer_rows", 8, "Bad Pixel page has eight current controls")
    bp_texts = _visible_texts(env)
    env.check("Bad Pixel page title and actions visible",
              all(text in bp_texts for text in ("手动去坏点", "去坏点功能", "去除坏点", "清空坏点表")), bp_texts)
    env.press_key(ENTER)  # 打开去坏点功能
    bp_on = env.drain(0.25)
    bp_fields = _requests(bp_on, "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL")
    env.check("Bad Pixel enable sends functionOperation=1",
              any(f.get("operationType") == 1 and f.get("functionOperation") == 1 for f in bp_fields), bp_fields)
    env.esc()             # 返回红外 ISP，同时关闭去坏点功能
    bp_off = env.drain(0.25)
    bp_fields = _requests(bp_off, "MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL")
    env.check("Leaving Bad Pixel page disables manual mode",
              any(f.get("operationType") == 1 and f.get("functionOperation") == 0 for f in bp_fields), bp_fields)

    # 6. NUC 仅 0/1/3，执行请求携带当前模式。
    for _ in range(5):
        env.press_key(DOWN)  # row 5: NUC 校正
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
    _open_l1_row(env, 5)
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
    _kit.audit_geo_clean(env, "calib_collecting")

    env.notify("UiNotificationCompassCalibrationScore", {"score": 92, "totalPoints": 24, "calibratedPoints": 24})
    env.state_is("popup_depth", 1, "SaveCalModal auto-opens side-by-side at 24/24")
    _kit.audit_geo_clean(env, "calib_save_modal")
    env.press_key(ENTER)
    env.state_is("popup_depth", 0, "SaveCalModal closed after confirm")
    handled = env.drain(0.35)
    stop_msgs = [f["saveFlag"] for f in _requests(handled, "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION")]
    env.check("sent STOP_CALIBRATION saveFlag=1", 1 in stop_msgs, stop_msgs)

    # 低分 (<10) 自动默认聚焦 [放弃] (saveFlag=0)。
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("page", 14, "Re-entered CalibCard for low-score check")
    env.notify("UiNotificationCompassCalibrationScore", {"score": 5, "totalPoints": 24, "calibratedPoints": 24})
    env.state_is("popup_depth", 1, "Low score opens SaveCalModal")
    _kit.audit_geo_clean(env, "calib_low_score_modal")
    env.press_key(ENTER)
    handled2 = env.drain(0.35)
    stop_msgs2 = [f["saveFlag"] for f in _requests(handled2, "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION")]
    env.check("low score defaults to discard saveFlag=0", 0 in stop_msgs2, stop_msgs2)

    # 9. 测距仅电源/频率/时长，时长协议值为分钟。
    _open_l1_row(env, 8)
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

    # 10. 媒体配置 LOCK 取消必须完整恢复 16 位时长（300s 不能被截断为 44s）。
    _open_l1_row(env, 5)
    env.state_is("page", 16, "Opened System page")
    for _ in range(3):
        env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("page", 20, "Opened Media Config page")
    env.state_is("drawer_rows", 6, "Media Config has six rows")
    env.press_key(DOWN)  # row 1: 单段最长录像
    env.press_key(ENTER)
    env.state_is("lock_edit", 1, "Max record duration entered LOCK mode")
    env.press_key(UP)     # 300 -> 600 秒
    env.esc()             # 取消编辑，恢复 300 秒
    env.state_is("lock_edit", 0, "Max record duration LOCK cancelled")
    media_cancel = env.drain(0.35)
    media_vals = [f.get("maxRecordDuration") for f in _requests(media_cancel, "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG")]
    env.check("Media LOCK cancel restores full 300s value", media_vals[-1:] == [300], media_vals)

    # 11. 显示页包含姿态刻度开关，并实际控制实况姿态标尺显隐。
    _open_l1_row(env, 9)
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

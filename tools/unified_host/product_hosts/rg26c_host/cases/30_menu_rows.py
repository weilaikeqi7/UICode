"""30 menu_rows：10 个功能域逐域逐行全遍历 + 主控弹窗闭环 + 逐页几何审计。

验证：
  - 全部 10 个子菜单（IMAGE_MODE 4 / VISIBLE_PAR 5 / INFRARED_PAR 4 / GNSS 3 /
    COMPASS 6 / SETTINGS 8 / PSEUDOCOLOR 2 / RANGEFINDER 4 / DISPLAY 6 / PANTILT 7）
    每一行按 ENTER / 调值都能产生合法结局（发出指定请求 / 打开 L3 面板或弹窗），无死行；
  - 坏点 L3 面板、罗盘校准 ASK->RUN->END、恢复出厂/格式化 ASK->RUN->END、
    日期编辑器、WiFi/版本信息弹窗、伪彩失败回滚均完整走通；
  - 关键子菜单与弹窗展开态均通过 geo.audit_geometry() 校验。
"""

import os
import shutil
import tempfile

import geo
import link

NAME = "30 menu_rows"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4


def _visible_texts(env):
    dump = env.sim.geo()
    _, flat, _ = geo.load(dump)
    return [n.text for n in flat if not n.hidden and n.cls == "label" and n.text]


def _take_reqs(env, settle=0.25):
    handled = env.model.drain_and_handle(settle=settle)
    if handled:
        env.sim.ping()
    return [h["msg_name"] for h in handled], handled


def _step_rows(env, count):
    for _ in range(count):
        env.press_key(DOWN)


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.result_code = 0

    # 1. 解锁全部 12 域（外设全开 + 融合模式保证可见光/红外参数域都不被跳过）
    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "lowLightVideoInputCount": 1, "infraredVideoInputCount": 1,
        "mcfVideoInputCount": 1, "mainDisplayCount": 1, "wifiCount": 1,
        "compassCount": 1, "gnssCount": 1, "rangeFinderCount": 1, "panTiltCount": 1,
    })
    env.notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
    env.notify("UiNotificationInfraredBadPixelThreshold", {"minValue": 0, "maxValue": 1000, "defaultValue": 100})
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    env.state_is("top_menu_open", 1, label="top menu opened")

    # ---- 域 0: IMAGE_MODE (menu_state=1, 4 行: 日夜/模式/识别/返回) ----
    env.press_key(ENTER)
    env.state_is("menu_state", 1, label="enter IMAGE_MODE")
    env.audit("menu_image_mode")
    # Row 0: 日夜切换
    env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
    # Row 1: 模式切换 (调 3 次回到 2=融合，以免后续跳过可见光/红外域)
    env.press_key(DOWN); env.press_key(ENTER)
    env.press_key(DOWN); env.press_key(DOWN); env.press_key(DOWN)
    env.press_key(ENTER)
    # Row 2: 目标识别
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
    msgs, _ = _take_reqs(env)
    for exp in ("MSG_4_REQ_RES_CAMERA_DAYNIGHT_MODE_SWITCHING",
                "MSG_4_REQ_RES_MAIN_OBSERVE_MODE_SWITCHING",
                "MSG_4_REQ_RES_OBJECT_RECOGNITION_SWITCH"):
        env.check("IMAGE_MODE sent " + exp, exp in msgs, msgs)
    # Row 3: 返回 L1
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 0, label="return from IMAGE_MODE")

    # ---- 域 1: VISIBLE_PAR (menu_state=2, 5 行: 亮度/对比度/透雾开关/透雾强度/返回) ----
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 2, label="enter VISIBLE_PAR")
    env.audit("menu_visible_par")
    for _ in range(4):
        env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
        env.press_key(DOWN)
    msgs, _ = _take_reqs(env)
    for exp in ("MSG_4_REQ_RES_CAMERA_BRIGHTNESS_ADJUST",
                "MSG_4_REQ_RES_CAMERA_CONTRAST_ADJUST",
                "MSG_4_REQ_RES_CAMERA_DEHAZE_SWITCH",
                "MSG_4_REQ_RES_CAMERA_DEHAZE_STRENGTH_ADJUST"):
        env.check("VISIBLE_PAR sent " + exp, exp in msgs, msgs)
    env.press_key(ENTER)  # row 4 返回

    # ---- 域 2: INFRARED_PAR (menu_state=3, 4 行 + L3 坏点面板 6 行) ----
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 3, label="enter INFRARED_PAR")
    for _ in range(2):
        env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
        env.press_key(DOWN)
    # Row 2: 坏点清除 -> 打开 L3 坏点面板
    env.press_key(ENTER)
    env.audit("menu_badpixel_l3")
    # L3 Row 1: 阈值调值
    env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
    # L3 Row 2/3/4: 清除/恢复/保存
    env.press_key(DOWN); env.press_key(ENTER)
    env.press_key(DOWN); env.press_key(ENTER)
    env.press_key(DOWN); env.press_key(ENTER)
    # L3 Row 5: 返回 L2
    env.press_key(DOWN); env.press_key(ENTER)
    msgs, _ = _take_reqs(env)
    for exp in ("MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST",
                "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST",
                "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD",
                "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE"):
        env.check("INFRARED_PAR sent " + exp, exp in msgs, msgs)
    env.press_key(DOWN); env.press_key(ENTER)  # L2 row 3 返回 L1

    # ---- 域 3: GNSS (menu_state=4, 3 行: 开关/定位系统/返回) ----
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 4, label="enter GNSS")
    env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
    msgs, _ = _take_reqs(env)
    env.check("GNSS sent switch", "MSG_4_REQ_RES_GNSS_SWITCH" in msgs, msgs)
    env.check("GNSS sent system", "MSG_4_REQ_RES_GNSS_POSITION_SYSTEM_SWITCHING" in msgs, msgs)
    env.press_key(DOWN); env.press_key(ENTER)  # 返回 L1

    # ---- 域 4: COMPASS (menu_state=5, 6 行: 开关/校正/磁偏角整数/小数/保存/返回) ----
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 5, label="enter COMPASS")
    compass_msgs = []
    # Row 0: 开关 (切两次保持开启)
    env.press_key(ENTER); env.press_key(DOWN); env.press_key(DOWN); env.press_key(ENTER)
    # Row 1: 校正弹窗 ASK -> 确定(START) -> 推送校准成功得分(END) -> 确定保存(STOP saveFlag=1)
    env.press_key(DOWN); env.press_key(ENTER)
    env.audit("menu_compass_calib_ask")
    env.press_key(ENTER)  # 确定开始校准
    m_part, _ = _take_reqs(env)       # 消费 SWITCH / START 与闭环推送的得分=255
    compass_msgs.extend(m_part)
    env.notify("UiNotificationCompassCalibrationScore", {"score": 88, "totalPoints": 100, "calibratedPoints": 100})
    env.audit("menu_compass_calib_end")
    env.press_key(ENTER)  # 确定保存 -> STOP(saveFlag=1)
    # Row 2 & Row 3: 磁偏角整数/小数（验证收到异步 InitialMagneticDeclination 后仍保留青色选中高亮）
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("submenu_item_state", 1, label="COMPASS row2 SELECT")
    env.state_is("submenu_selected_visual", 1, label="COMPASS row2 visual selected")
    env.notify("UiNotificationInitialMagneticDeclination", {"magneticDeclination": 2.5})
    env.state_is("submenu_item_state", 1, label="COMPASS row2 stays SELECT after notify")
    env.state_is("submenu_selected_visual", 1, label="COMPASS row2 keeps visual highlight after notify")
    env.press_key(UP); env.press_key(ENTER)
    env.state_is("submenu_selected_visual", 0, label="COMPASS row2 clears visual highlight")
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)
    # Row 4: 保存配置弹窗 -> 确定
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(ENTER)
    m_part, _ = _take_reqs(env)
    compass_msgs.extend(m_part)
    for exp in ("MSG_4_REQ_RES_COMPASS_SWITCH",
                "MSG_4_REQ_RES_COMPASS_START_CALIBRATION",
                "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION",
                "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION",
                "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG"):
        env.check("COMPASS sent " + exp, exp in compass_msgs, compass_msgs)
    env.press_key(DOWN); env.press_key(ENTER)  # row 5 返回 L1

    # ---- 域 5: SETTINGS (menu_state=7, 8 行) ----
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 7, label="enter SETTINGS")
    env.audit("menu_settings")
    settings_msgs = []
    # Row 0: 语言 (切到英文1，校验原生自称，后续再切回中文0)
    env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)
    env.state_is("lang_id", 1, label="settings switched to EN(1)")
    lang1_audit = env.audit("menu_settings_en")
    env.check("SETTINGS shows English autonym",
              any("English" in (n.text or "") for n in lang1_audit["nodes"] if not n.hidden))
    # Row 1: 恢复出厂 ASK -> 确定 -> 收到自动回复 END -> 确定关闭
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(ENTER)
    m_part, _ = _take_reqs(env); settings_msgs.extend(m_part)
    env.press_key(ENTER)
    # Row 2: 格式化 ASK -> 确定 -> 自动回复 END -> 确定关闭
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(ENTER)
    m_part, _ = _take_reqs(env); settings_msgs.extend(m_part)
    env.press_key(ENTER)
    # Row 3: 日期时间设置 (0..5 年月日时分秒, 6=确定, 7=取消)
    env.press_key(DOWN); env.press_key(ENTER)
    env.audit("menu_date_editor")
    env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)  # 改年+1
    _step_rows(env, 6)  # 移到 slot 6 (确定)
    env.press_key(ENTER)
    # Row 4: WIFI 开关
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
    # Row 5: WIFI 信息显示 -> 自动回包弹窗 -> ENTER 关闭
    env.press_key(DOWN); env.press_key(ENTER)
    m_part, _ = _take_reqs(env); settings_msgs.extend(m_part)
    env.audit("menu_wifi_info_popup")
    env.press_key(ENTER)
    # Row 6: 版本 -> 自动回包弹窗 -> 核对版本号文案 -> ENTER 关闭
    env.press_key(DOWN); env.press_key(ENTER)
    m_part, _ = _take_reqs(env); settings_msgs.extend(m_part)
    ver_audit = env.audit("menu_version_info_popup")
    env.check("version popup shows RG26C_V01.01_HOST",
              any(env.model.version_str in (n.text or "") for n in ver_audit["nodes"] if not n.hidden))
    env.press_key(ENTER)
    # 把语言切回 0 (中文): 向上 6 次回到 row 0
    for _ in range(6):
        env.press_key(UP)
    env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
    m_part, _ = _take_reqs(env); settings_msgs.extend(m_part)
    env.state_is("lang_id", 0, label="settings restored to ZH(0)")
    lang0_audit = env.audit("menu_settings_zh")
    env.check("SETTINGS shows Chinese autonym",
              any("中文" in (n.text or "") for n in lang0_audit["nodes"] if not n.hidden))

    # 动态第 5 语言包 IPC 热加载验证（此时焦点仍在 row 0 且 lang_id == 0）
    case_root = os.path.dirname(os.path.abspath(__file__))
    lang_root = os.path.abspath(os.path.join(
        case_root, "..", "..", "..", "..", "..", "ui", "products", "rg26c", "lang",
    ))
    if not os.path.isdir(lang_root):
        # Frozen vendor layout: <bundle>/_internal/vendor/rg26c_host/cases
        lang_root = os.path.abspath(os.path.join(
            case_root, "..", "..", "..", "..", "assets", "ui", "products", "rg26c", "lang",
        ))
    if not os.path.isdir(lang_root):
        raise FileNotFoundError("RG26C language resources not found: %s" % lang_root)
    res_msg_id = link.find_msg("MSG_4_NOTIFY_RESOURCE_PATH_INFO", exact=True)
    with tempfile.TemporaryDirectory(prefix="rg26c_i18n_") as tmp_lang_dir:
        try:
            for fn in ("0chinese.txt", "1english.txt", "2russian.txt", "3arabic.txt"):
                shutil.copy2(os.path.join(lang_root, fn), os.path.join(tmp_lang_dir, fn))
            with open(os.path.join(lang_root, "1english.txt"), "r", encoding="utf-8") as f:
                fr_lines = []
                for ln in f:
                    if ln.startswith("langId "):
                        fr_lines.append("langId   = 4\n")
                    elif ln.startswith("language "):
                        fr_lines.append("language = Français\n")
                    elif ln.startswith("setup "):
                        fr_lines.append("setup                 = Paramètres\n")
                    elif ln.startswith("languageMenu "):
                        fr_lines.append("languageMenu          = Langue\n")
                    else:
                        fr_lines.append(ln)
            with open(os.path.join(tmp_lang_dir, "4french.txt"), "w", encoding="utf-8", newline="\n") as f:
                f.writelines(fr_lines)

            ok5, det5 = env.sim.push_ipc(
                res_msg_id, b"",
                ["ui/products/rg26c", "mock_thumbs", "reticle", tmp_lang_dir.replace("\\", "/")],
            )
            env.check("IPC sync 5-lang dir", ok5, det5 or "accepted")
            env.state_is("lang_pack_count", 5, label="5 language packs loaded dynamically")

            # 从 0 向下步进绕回第 5 语言 (idx 4, langId=4)
            env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
            m_fr, h_fr = _take_reqs(env)
            env.check("5th lang saved via IPC", "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG" in m_fr, m_fr)
            save_lang4 = [h["fields"]["langType"] for h in h_fr
                          if h["msg_name"] == "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG"]
            env.check("5th lang save langType==4", 4 in save_lang4, save_lang4)
            env.state_is("lang_id", 4, label="active lang_id == 4")
            fr_audit = env.audit("menu_settings_lang5")
            fr_texts = [n.text or "" for n in fr_audit["nodes"] if not n.hidden]
            env.check("5th lang translated title Paramètres", any("Paramètres" in t for t in fr_texts), fr_texts)
            env.check("5th lang shows Français autonym", any("Français" in t for t in fr_texts), fr_texts)
            env.check("5th lang translated row Langue", any("Langue" in t for t in fr_texts), fr_texts)
        finally:
            ok_rst, det_rst = env.sim.push_ipc(
                res_msg_id, b"",
                ["ui/products/rg26c", "mock_thumbs", "reticle", "ui/products/rg26c/lang"],
            )
            env.check("restore 4-lang dir", ok_rst, det_rst or "accepted")
            env.state_is("lang_pack_count", 4, label="restored 4 language packs")
            env.state_is("lang_id", 0, label="fallback to lang_id == 0 after restore")

    for exp in ("MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG",
                "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING",
                "MSG_4_REQ_RES_FORMAT_DISK_PARTITION",
                "MSG_4_REQ_RES_SET_SYSTEM_TIME",
                "MSG_4_REQ_RES_WIFI_SWITCH",
                "MSG_4_REQ_RES_GET_WIFI_INFO",
                "MSG_4_REQ_RES_GET_VERSION_INFO"):
        env.check("SETTINGS sent " + exp, exp in settings_msgs, settings_msgs)
    # 从 row 0 向上 1 次到 row 7 (返回)
    env.press_key(UP); env.press_key(ENTER)

    # ---- 域 6: PSEUDOCOLOR (menu_state=9, 2 行: 类型/返回，含成功/失败回滚选中高亮验证) ----
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 9, label="enter PSEUDOCOLOR")
    env.press_key(ENTER); env.press_key(UP)  # 0 -> 1 成功
    _take_reqs(env)
    env.state_is("submenu_selected_visual", 1, label="PSEUDOCOLOR keeps visual highlight on success")
    env.model.result_code = 1
    env.press_key(UP)  # 1 -> 2 失败应回滚到 1
    msgs, _ = _take_reqs(env)
    env.model.result_code = 0
    env.check("PSEUDOCOLOR sent", "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING" in msgs, msgs)
    env.state_is("submenu_selected_visual", 1, label="PSEUDOCOLOR keeps visual highlight on fail rollback")
    env.press_key(ENTER)  # 退出 SELECT
    env.state_is("submenu_selected_visual", 0, label="PSEUDOCOLOR clears visual highlight")
    env.press_key(DOWN); env.press_key(ENTER)  # 返回 L1

    # ---- 跳过域 7: PLAYBACK (在 50_playback 专项验证) -> 域 8: RANGEFINDER (menu_state=11, 4 行) ----
    env.press_key(DOWN)  # 停在 PLAYBACK
    env.press_key(DOWN)  # 停在 RANGEFINDER
    env.press_key(ENTER)
    env.state_is("menu_state", 11, label="enter RANGEFINDER")
    rf_msgs = []
    # Row 0: 开关 -> SELECT 下收到 RangeFinderStatus 闭环通知仍保留青色选中高亮
    env.press_key(ENTER); env.press_key(DOWN)
    m_part, _ = _take_reqs(env); rf_msgs.extend(m_part)
    env.state_is("submenu_item_state", 1, label="RANGEFINDER row0 stays SELECT")
    env.state_is("submenu_selected_visual", 1, label="RANGEFINDER row0 keeps visual highlight after notify")
    env.press_key(ENTER)
    env.state_is("submenu_selected_visual", 0, label="RANGEFINDER row0 clears visual highlight")
    env.press_key(DOWN)
    for _ in range(2):
        env.press_key(ENTER); env.press_key(DOWN); env.press_key(ENTER)
        env.press_key(DOWN)
    m_part, _ = _take_reqs(env); rf_msgs.extend(m_part)
    msgs = rf_msgs
    for exp in ("MSG_4_REQ_RES_RANGE_FINDER_OPERATE",
                "MSG_4_REQ_RES_RANGE_FREQUENCY_ADJUST",
                "MSG_4_REQ_RES_RANGE_TIME_DURATION_ADJUST"):
        env.check("RANGEFINDER sent " + exp, exp in msgs, msgs)
    env.press_key(ENTER)  # row 3 返回 L1

    # ---- 域 9: DISPLAY (menu_state=12, 6 行: 画中画/扩展/变倍/亮度/对比度/返回) ----
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 12, label="enter DISPLAY")
    disp_msgs = []
    for row_i in range(5):
        env.press_key(ENTER); env.press_key(DOWN)
        if row_i == 2:
            m_part, _ = _take_reqs(env); disp_msgs.extend(m_part)
            env.state_is("submenu_item_state", 1, label="DISPLAY zoom stays SELECT")
            env.state_is("submenu_selected_visual", 1, label="DISPLAY zoom keeps visual highlight after notify")
        env.press_key(ENTER)
        if row_i == 2:
            env.state_is("submenu_selected_visual", 0, label="DISPLAY zoom clears visual highlight")
        env.press_key(DOWN)
    m_part, _ = _take_reqs(env); disp_msgs.extend(m_part)
    msgs = disp_msgs
    for exp in ("MSG_4_REQ_RES_PIP_SWITCH",
                "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH",
                "MSG_4_REQ_RES_VIDEO_ZOOM",
                "MSG_4_REQ_RES_MAIN_DISPLAY_BRIGHTNESS_ADJUST",
                "MSG_4_REQ_RES_MAIN_DISPLAY_CONTRAST_ADJUST"):
        env.check("DISPLAY sent " + exp, exp in msgs, msgs)
    env.press_key(ENTER)  # row 5 返回 L1

    # ---- 域 10: PANTILT (menu_state=13, 7 行: 上/下/左/右/水平速/垂直速/返回) ----
    env.press_key(DOWN); env.press_key(ENTER)
    env.state_is("menu_state", 13, label="enter PANTILT")
    ptz_msgs = []
    ptz_handled = []
    # Row 0 (上): ENTER 选中 -> UP 启动("停止") -> 保留青色高亮 -> UP 停止 -> ENTER 退选中
    env.press_key(ENTER)
    env.state_is("submenu_selected_visual", 1, label="PANTILT row0 selected visual")
    env.press_key(UP)
    m_part, h_part = _take_reqs(env); ptz_msgs.extend(m_part); ptz_handled.extend(h_part)
    env.check("PANTILT row0 switched to 停止", "停止" in _visible_texts(env), _visible_texts(env))
    env.state_is("submenu_item_state", 1, label="PANTILT row0 stays SELECT after V_RUNNING")
    env.state_is("submenu_selected_visual", 1, label="PANTILT row0 keeps visual highlight when 停止")
    env.press_key(UP)
    m_part, h_part = _take_reqs(env); ptz_msgs.extend(m_part); ptz_handled.extend(h_part)
    env.state_is("submenu_selected_visual", 1, label="PANTILT row0 keeps visual highlight after stop")
    env.press_key(ENTER)
    env.state_is("submenu_selected_visual", 0, label="PANTILT row0 clears visual highlight")
    env.press_key(DOWN)
    # Rows 1..5 (下/左/右/水平速/垂直速): 并在 row 2(左) 断言 H_RUNNING 通知后仍保持高亮
    for ptz_row in range(1, 6):
        env.press_key(ENTER); env.press_key(DOWN if ptz_row >= 4 else UP)
        if ptz_row == 2:
            m_part, h_part = _take_reqs(env); ptz_msgs.extend(m_part); ptz_handled.extend(h_part)
            env.state_is("submenu_selected_visual", 1, label="PANTILT row2 keeps visual highlight after H_RUNNING")
        env.press_key(ENTER)
        if ptz_row == 2:
            env.state_is("submenu_selected_visual", 0, label="PANTILT row2 clears visual highlight")
        env.press_key(DOWN)
    m_part, h_part = _take_reqs(env); ptz_msgs.extend(m_part); ptz_handled.extend(h_part)
    msgs, handled = ptz_msgs, ptz_handled
    env.check("PANTILT sent move", "MSG_4_REQ_RES_PANTILT_MOVING_CONTROL" in msgs, msgs)
    env.check("PANTILT sent speed", "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST" in msgs, msgs)
    speed_vals = [h["fields"]["ctrlType"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_PANTILT_MOVING_SPEED_ADJUST"]
    env.check("PANTILT speed encoding 7->90", 90 in speed_vals, speed_vals)
    # 菜单打开期间下发 DeviceAbility 不得丢失 L2 / L1 图标高亮
    ability_payload = {
        "cameraVideoInputCount": 1, "lowLightVideoInputCount": 1, "infraredVideoInputCount": 1,
        "mcfVideoInputCount": 1, "mainDisplayCount": 1, "wifiCount": 1,
        "compassCount": 1, "gnssCount": 1, "rangeFinderCount": 1, "panTiltCount": 1,
    }
    env.notify("UiNotificationDeviceAbility", ability_payload)
    env.state_is("hot_icons", 1, label="DeviceAbility preserves L2 icon highlight")
    env.press_key(ENTER)  # row 6 返回 L1
    env.notify("UiNotificationDeviceAbility", ability_payload)
    env.state_is("hot_icons", 1, label="DeviceAbility preserves L1 icon highlight")

    # ---- 域 11: RETURN 槽位关闭全菜单 (发出 EXIT_MENU_MODE) ----
    env.press_key(DOWN); env.press_key(ENTER)
    msgs, _ = _take_reqs(env)
    env.check("RETURN sent EXIT_MENU_MODE", "MSG_4_REQ_RES_EXIT_MENU_MODE" in msgs, msgs)
    env.state_is("top_menu_open", 0, label="menu closed cleanly")

    # ---- 全局关机弹窗确认测试（取消退出发 EXIT_DIALOG_BOX；确认关机发 SHUTDOWN）----
    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})
    env.press_key(ENTER)  # 默认焦点在取消
    msgs, _ = _take_reqs(env)
    env.check("shutdown cancel sent EXIT_DIALOG_BOX", "MSG_4_REQ_RES_EXIT_DIALOG_BOX" in msgs, msgs)

    env.notify("UiNotificationDialogBoxDisplay", {"dialogType": 2, "option": 0})
    env.press_key(UP)     # 切到确定
    env.press_key(ENTER)
    msgs, _ = _take_reqs(env)
    env.check("shutdown ok sent SHUTDOWN", "MSG_4_REQ_RES_SHUTDOWN" in msgs, msgs)

    errors = env.sim.errors()
    env.check("no [Error] logs", not errors, errors[:2])

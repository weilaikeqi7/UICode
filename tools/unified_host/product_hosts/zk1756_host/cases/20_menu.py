"""20 menu：ZK1756 顶层 22 行三页环形切换、LRF/Setting（日期时间显示、隐藏语言）及分划板 L2/L3/L4 闭环。"""

import re

NAME = "20 menu"
ARGS = []

UP = 0     # ZK1756 约定：UP(0) 上一项 (-1)
DOWN = 1   # DOWN(1) 下一项 (+1)
ENTER = 4


def _visible_texts(dump):
    out = []

    def walk(nodes):
        for n in nodes:
            if not n.get("hidden"):
                if n.get("text"):
                    out.append(n["text"])
                walk(n.get("kids", []))

    for r in dump.get("roots", []):
        walk(r.get("nodes", []))
    return out


def _status_mode_pixels(env):
    screen = next(root for root in env.sim.geo()["roots"] if root["name"] == "screen")
    bar = screen["nodes"][0]
    modes = bar["kids"][0]["kids"][1]["kids"]
    env.check("HUD has polarity and image scene icons", len(modes) == 2, len(modes))
    polarity, scene = modes
    env.check("HUD mode icons aligned with 12px gap",
              scene["x"] == polarity["x"] + polarity["w"] + 12
              and scene["y"] == polarity["y"]
              and (scene["w"], scene["h"]) == (66, 22), modes)
    ppm = env.sim.frame(1024, 768)
    header = b"P6\n1024 768\n255\n"
    env.check("HUD icon capture valid", ppm.startswith(header), ppm[:32])
    pixels = ppm[len(header):]
    crops = []
    for node in modes:
        rows = []
        for y in range(node["y"], node["y"] + node["h"]):
            start = (y * 1024 + node["x"]) * 3
            rows.append(pixels[start:start + node["w"] * 3])
        crops.append(b"".join(rows))
    return crops


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.result_code = 0
    env.model.drain_and_handle(settle=0.15)
    env.model.send_resource_paths()
    env.model.reset_reticle_profiles()
    env.model.send_reticle_overall()
    if env.sim.state().get("rangefinder_on"):
        env.model.send_notify("UiNotificationRangeFinderStatus", {"state": 0})
        env.model.state["range_sw"] = 0

    # 1. 打开 L1 顶层菜单第 1 页（top_page=0，焦点在 row 0 = LRF）
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="open L1 menu")
    env.state_is("top_menu_open", 1, label="top menu opened")
    env.state_is("top_page", 0, label="page 0 shown")
    env.audit("menu_l1_page0")

    # 2. DOWN(1) 步进 8 次跨到第 2 页（top_page=1），再步进 8 次到第 3 页（top_page=2）
    for _ in range(8):
        env.press_key(DOWN)
    env.state_is("top_page", 1, label="wrapped to page 1")
    for _ in range(8):
        env.press_key(DOWN)
    env.state_is("top_page", 2, label="wrapped to page 2")
    env.audit("menu_l1_page2")

    # 3. 回到第 1 页第 0 项 LRF 并打开二级菜单，随后 ESC 退回
    for _ in range(6):
        env.press_key(DOWN)
    env.state_is("top_page", 0, label="wrapped back to page 0")
    env.press_key(ENTER)  # 打开 LRF 子菜单
    env.audit("menu_l2_lrf")
    env.press_key(ENTER)  # 开关 Switch -> ON (依赖 RangeFinderStatus 闭环通知)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("rangefinder_on", 1, label="LRF switch turned ON")
    env.press_key(DOWN)  # Single Measure
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("LRF single measure sent",
              any(h["msg_name"] == "MSG_4_REQ_RES_RANGE_FINDER_OPERATE" for h in handled),
              [h["msg_name"] for h in handled])
    env.check("LRF range readout visible", "256.4M" in _visible_texts(env.sim.geo()), _visible_texts(env.sim.geo())[:12])
    env.press_key(DOWN)  # Continuous Measure (row 2)
    env.press_key(DOWN)  # Unit (row 3)
    env.press_key(ENTER)  # 进入 Unit 编辑态
    env.press_key(UP)     # M -> Y
    env.press_key(UP)     # Y -> M
    env.press_key(ENTER)  # 退出编辑态
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("LRF unit sent SET_USER_COMMON_CONFIG",
              any(h["msg_name"] == "MSG_4_REQ_RES_SET_USER_COMMON_CONFIG" for h in handled),
              [h["msg_name"] for h in handled])
    for _ in range(3):
        env.press_key(UP)  # 回到 Switch 并关回 OFF
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("rangefinder_on", 0, label="LRF switch turned OFF")
    env.press_esc(label="esc LRF")

    # 3b. 第 1 页剩余项: Image Mode / Image Scene / Brightness / Contrast / Sharpness / Extend / PIP
    env.press_key(DOWN)  # row 1: Image Mode
    env.press_key(ENTER)  # 打开伪彩子菜单
    env.press_key(ENTER)  # 选择当前伪彩 -> 发送伪彩切换请求并收起
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("Image Mode sent PSEUDOCOLOR",
              any(h["msg_name"] == "MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING" for h in handled),
              [h["msg_name"] for h in handled])

    env.press_key(DOWN)  # row 2: Image Scene (Soft/Sharp/H/R)
    soft_pixels = _status_mode_pixels(env)
    env.press_key(ENTER)
    mode_pixels = {0: soft_pixels[1]}
    # 双向走完四档并跨越首尾，最后停回锐利，后续菜单走查从下一行继续。
    for key, mode in [(UP, 1), (UP, 2), (UP, 3), (UP, 0),
                      (DOWN, 3), (DOWN, 2), (DOWN, 1), (DOWN, 0), (UP, 1)]:
        env.press_key(key)
        handled = env.model.drain_and_handle(settle=0.25)
        requests = [h for h in handled
                    if h["msg_name"] == "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING"]
        env.check("Image Scene sent mode %d" % mode,
                  len(requests) == 1 and requests[0]["valid_len"]
                  and requests[0]["fields"].get("mode") == mode, requests)
        env.state_is("ir_scenario", mode)
        current = _status_mode_pixels(env)
        env.check("Image Scene preserves polarity icon", current[0] == soft_pixels[0])
        if mode in mode_pixels:
            env.check("Image Scene HUD restores mode %d" % mode, current[1] == mode_pixels[mode])
        else:
            env.check("Image Scene HUD distinct mode %d" % mode,
                      current[1] not in mode_pixels.values() and len(set(current[1])) > 1)
            mode_pixels[mode] = current[1]
        if mode >= 2:
            label = "H" if mode == 2 else "R"
            env.check("Image Scene menu shows " + label, label in _visible_texts(env.sim.geo()))
    env.press_key(ENTER)  # 退出编辑态

    for rname, req_msg in [
        ("Brightness", "MSG_4_REQ_RES_INFRARED_BRIGHTNESS_ADJUST"),
        ("Contrast", "MSG_4_REQ_RES_INFRARED_CONTRAST_ADJUST"),
        ("Sharpness", "MSG_4_REQ_RES_INFRARED_IMAGE_ENHANCE_ADJUST"),
    ]:
        env.press_key(DOWN)
        env.press_key(ENTER)
        env.press_key(UP)
        env.press_key(DOWN)
        env.press_key(ENTER)
        handled = env.model.drain_and_handle(settle=0.25)
        env.check("%s sent %s" % (rname, req_msg),
                  any(h["msg_name"] == req_msg for h in handled),
                  [h["msg_name"] for h in handled])

    env.press_key(DOWN)  # row 6: Extend
    env.press_key(ENTER)
    env.state_is("extend_on", 1, label="Extend toggled ON")
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.25)
    env.check("Extend sent EXTEND_DISPLAY_SWITCH",
              any(h["msg_name"] == "MSG_4_REQ_RES_EXTEND_DISPLAY_SWITCH" for h in handled),
              [h["msg_name"] for h in handled])
    env.state_is("extend_on", 0, label="Extend toggled OFF")

    env.press_key(DOWN)  # row 7: PIP
    env.press_key(ENTER)
    env.state_is("pip_on", 1, label="PIP toggled ON")
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.25)
    env.check("PIP sent PIP_SWITCH",
              any(h["msg_name"] == "MSG_4_REQ_RES_PIP_SWITCH" for h in handled),
              [h["msg_name"] for h in handled])
    env.state_is("pip_on", 0, label="PIP toggled OFF")

    # 4. 从 row 7 按 8 次 UP(0) 环形回绕到末项 row 21 (Setting)
    #    校验设置页不显示语言项，日期/时间行默认值，再依次测 Date / Time / Factory Reset / Format SD / System Info
    for _ in range(8):
        env.press_key(UP)
    env.state_is("top_page", 2, label="Setting page 2")
    env.press_key(ENTER)  # 打开 Setting 子菜单 (row 0 = Date)
    set_audit = env.audit("menu_l2_settings")
    vis = _visible_texts(env.sim.geo())
    date_hits = [t for t in vis if re.match(r"^\d{2}/\d{2}/\d{2}$", t)]
    time_hits = [t for t in vis if re.match(r"^\d{2}:\d{2}$", t)]
    env.check("Settings date row shows default YY/MM/DD", len(date_hits) >= 2, date_hits)
    env.check("Settings time row shows default HH:MM", len(time_hits) >= 2, time_hits)
    env.check("Settings language row hidden",
              not any(t in ("English", "中文", "Русский") for t in vis),
              [t for t in vis if t in ("English", "中文", "Русский")])
    env.check("menu_l2_settings geo ok", set_audit["ok"], set_audit["errors"][:3])

    env.press_key(ENTER)  # 打开日期编辑器 (year, month, day, confirm)
    for _ in range(3):
        env.press_key(DOWN)  # 移到 Confirm
    env.press_key(ENTER)  # 发送 SET_SYSTEM_TIME
    handled = env.model.drain_and_handle(settle=0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent SET_SYSTEM_TIME", "MSG_4_REQ_RES_SET_SYSTEM_TIME" in msgs, msgs)

    env.press_key(DOWN)   # Setting row 1: Time
    env.press_key(ENTER)  # 打开时间编辑器 (hour, minute, confirm)
    for _ in range(2):
        env.press_key(DOWN)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("sent SET_SYSTEM_TIME (Time)",
              any(h["msg_name"] == "MSG_4_REQ_RES_SET_SYSTEM_TIME" for h in handled),
              [h["msg_name"] for h in handled])

    env.press_key(DOWN)   # Setting row 2: Factory Reset
    env.press_key(ENTER)  # 默认 Cancel -> DOWN 到 OK
    env.press_key(DOWN)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("sent RESTORE_FACTORY_SETTING",
              any(h["msg_name"] == "MSG_4_REQ_RES_RESTORE_FACTORY_SETTING" for h in handled),
              [h["msg_name"] for h in handled])

    env.press_key(DOWN)   # Setting row 3: Formatting SD
    env.press_key(ENTER)
    env.press_key(DOWN)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("sent FORMAT_DISK_PARTITION",
              any(h["msg_name"] == "MSG_4_REQ_RES_FORMAT_DISK_PARTITION" for h in handled),
              [h["msg_name"] for h in handled])

    env.press_key(DOWN)   # Setting row 4: System Info
    env.press_key(ENTER)  # 并发 GET_VERSION_INFO + GET_WIFI_INFO
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("System Info sent GET_VERSION_INFO", "MSG_4_REQ_RES_GET_VERSION_INFO" in msgs, msgs)
    env.check("System Info sent GET_WIFI_INFO", "MSG_4_REQ_RES_GET_WIFI_INFO" in msgs, msgs)
    env.sim.ping()
    vis_info = _visible_texts(env.sim.geo())
    env.check("System Info shows version", any("ZK1756_V01.01_HOST" in t for t in vis_info), vis_info[:10])
    env.press_key(ENTER)  # 关闭 System Info 单按钮弹窗
    env.press_esc(label="esc Setting")

    # 4b. Page 3 其余项: row 19 Status Bar / row 18 Dead Pixel / row 17 Compass Calib / row 16 Standby
    env.press_key(UP)  # row 20 Playback
    env.press_key(UP)  # row 19 Status Bar
    env.press_key(ENTER)
    env.press_key(ENTER)

    env.press_key(UP)  # row 18 Dead Pixel Repair
    env.notify("UiNotificationInfraredBadPixelThreshold", {
        "minValue": 0, "maxValue": 1000, "defaultValue": 100,
    })
    env.press_key(ENTER)  # 打开坏点子菜单 [0=坏点, 1=热像素, 2=返回]
    env.press_key(ENTER)  # 打开坏点面板 [0=阈值, 1=Clear, 2=Restore, 3=Save, 4=Return]
    env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)  # Threshold +1
    env.press_key(DOWN); env.press_key(ENTER)  # Clear
    env.press_key(DOWN); env.press_key(ENTER)  # Restore
    env.press_key(DOWN); env.press_key(ENTER)  # Save
    handled = env.model.drain_and_handle(settle=0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("BadPixel sent threshold", "MSG_4_REQ_RES_INFRARED_SET_BAD_PIXEL_THRESHOLD" in msgs, msgs)
    env.check("BadPixel sent operate", "MSG_4_REQ_RES_INFRARED_BAD_PIXEL_OPERATE" in msgs, msgs)
    env.press_esc(label="esc bad pixel panel")

    env.press_key(DOWN)   # 热像素行
    env.press_key(ENTER)  # 打开热像素面板 [0=Clear, 1=Restore, 2=Save, 3=Return]
    env.press_key(ENTER)  # Clear
    env.press_key(DOWN); env.press_key(ENTER)  # Restore
    env.press_key(DOWN); env.press_key(ENTER)  # Save
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("HotPixel sent operate",
              any(h["msg_name"] == "MSG_4_REQ_RES_INFRARED_HOT_PIXEL_REPAIR_OPERATE" for h in handled),
              [h["msg_name"] for h in handled])
    env.press_esc(label="esc hot pixel panel")
    env.press_esc(label="esc dead pixel menu")

    env.press_key(UP)    # row 17 Compass Calibration
    env.press_key(ENTER)  # [0=Start, 1=Declination, 2=Return]
    env.press_key(ENTER)  # 三步校准弹框: Start -> Stop -> Ok
    env.press_key(ENTER)
    env.press_key(ENTER)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("Compass sent START_CALIBRATION", "MSG_4_REQ_RES_COMPASS_START_CALIBRATION" in msgs, msgs)
    env.check("Compass sent STOP_CALIBRATION", "MSG_4_REQ_RES_COMPASS_STOP_CALIBRATION" in msgs, msgs)

    env.press_key(DOWN)   # Declination
    env.press_key(ENTER)  # 打开 6 位磁偏角编辑器 [0..5 digits, 6 Ok, 7 Cancel]
    env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)  # 改符号位并预览
    for _ in range(6):
        env.press_key(DOWN)  # 移到 OK
    env.press_key(ENTER)   # Ok -> set + save_compass_config
    handled = env.model.drain_and_handle(settle=0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("Compass sent SET_MAGNETIC_DECLINATION", "MSG_4_REQ_RES_COMPASS_SET_MAGNETIC_DECLINATION" in msgs, msgs)
    env.check("Compass sent SAVE_CONFIG", "MSG_4_REQ_RES_COMPASS_SAVE_CONFIG" in msgs, msgs)
    env.press_esc(label="esc compass submenu")

    env.press_key(UP)    # row 16 Standby Timer
    env.press_key(ENTER)
    env.press_key(ENTER)  # toggle switch
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)  # step minutes
    env.press_key(UP); env.press_key(ENTER)  # restore switch
    env.model.drain_and_handle(settle=0.25)
    env.press_esc(label="esc standby submenu")

    # 5. 分划板全链路闭环：从 row 16 (Standby) 按 4 次 UP(0) 到达 Page 1 的 row 12 (Reticle)
    for _ in range(4):
        env.press_key(UP)
    env.state_is("top_page", 1, label="Reticle page 1")
    env.press_key(ENTER)  # 请求 WEAPON_OPERATE_MARK_CONFIG(op=0) 打开 L2
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("Reticle requested mark config", "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG" in msgs, msgs)
    env.audit("menu_l2_reticle")
    vis_ret = _visible_texts(env.sim.geo())
    env.check("Reticle L2 shows G1/S1/C1 & distances",
              all(x in vis_ret for x in ("G1", "S1", "C1", "100", "200")), vis_ret[:20])

    # L2 row 0 Display switch / row 1 Rotary switch
    env.press_key(ENTER); env.model.drain_and_handle(settle=0.25)
    env.press_key(ENTER); env.model.drain_and_handle(settle=0.25)
    env.press_key(DOWN)
    env.press_key(ENTER); env.model.drain_and_handle(settle=0.25)
    env.press_key(ENTER); env.model.drain_and_handle(settle=0.25)

    # row 2 Profile: 切枪 G1 -> G2
    env.press_key(DOWN)
    env.press_key(ENTER)
    env.press_key(UP)
    handled = env.model.drain_and_handle(settle=0.35)
    g2_reqs = [h["fields"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG"]
    env.check("Reticle switched to G2", any(r.get("opType") == 1 and r.get("weaponIndex") == 2 for r in g2_reqs), g2_reqs)
    env.press_key(ENTER)

    # row 3 Style & row 4 Color
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("Reticle sent STYLE", "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE" in msgs, msgs)
    env.check("Reticle sent COLOR", "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR" in msgs, msgs)

    # row 5 Reset & row 6 Add Distance
    env.press_key(DOWN); env.press_key(ENTER)  # Reset G2 -> [100, 200, 300]
    env.model.drain_and_handle(settle=0.3)
    env.press_key(DOWN); env.press_key(ENTER)  # 打开 Add Distance 4位编辑器
    for _ in range(4):
        env.press_key(DOWN)
    env.press_key(ENTER)  # 确认新增 100m -> focus 回到 Add Distance
    handled = env.model.drain_and_handle(settle=0.35)
    env.check("Reticle added distance",
              any(h["msg_name"] == "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE" and h["fields"].get("opType") == 1 for h in handled),
              handled)

    # 从 row 6 (Add Distance) 按 2 次 DOWN 到 dist[0] -> ENTER 查询进 L3 -> ENTER Calibration 进 L4
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("Reticle queried distance for L3", "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE" in msgs, msgs)
    env.audit("menu_l3_reticle_dist")

    env.press_key(ENTER)  # Calibration -> L4 (发 moveDir=0)
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("Reticle entered L4 calibration", "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION" in msgs, msgs)
    env.audit("menu_l4_calibration")

    # 校枪 X 轴移动一次 (+2) -> 检查回填值 2
    env.press_key(ENTER)
    env.press_key(UP)
    handled = env.model.drain_and_handle(settle=0.35)
    moves = [h["fields"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION"]
    env.check("Reticle moveDir=4 sent", any(m.get("moveDir") == 4 for m in moves), moves)
    vis_l4 = _visible_texts(env.sim.geo())
    env.check("Reticle L4 rel_x updated to 2", "2" in vis_l4, vis_l4[:12])
    env.press_key(ENTER)

    # L4 其余项: row 1 Zero Y / row 2 Zero Clear / row 3 Digital Zoom / row 4 Freeze
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)  # Zero Y
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(ENTER)  # Zero Clear dialog -> OK (Clear)
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(UP); env.press_key(ENTER)  # Digital Zoom
    env.press_key(DOWN); env.press_key(ENTER); env.press_key(ENTER)  # Freeze ON -> OFF
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("Reticle sent SHOOT_ZERO", "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO" in msgs, msgs)
    env.check("Reticle sent VIDEO_ZOOM", "MSG_4_REQ_RES_VIDEO_ZOOM" in msgs, msgs)
    env.check("Reticle sent VIDEO_OUTPUT_FREEZE", "MSG_4_REQ_RES_VIDEO_OUTPUT_FREEZE" in msgs, msgs)

    # 退回 L3 测 Set Primacy / Modify / Delete
    env.press_esc(label="esc L4")
    env.press_key(DOWN); env.press_key(ENTER)  # Set Primacy Distance
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("Reticle sent SET_DEFAULT_SHOOT_DISTANCE",
              any(h["msg_name"] == "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE" for h in handled),
              [h["msg_name"] for h in handled])

    env.press_key(DOWN); env.press_key(ENTER)  # Modify Distance -> 编辑器
    for _ in range(4):
        env.press_key(DOWN)
    env.press_key(ENTER)  # opType=3 并回到 L2 该距离行
    handled = env.model.drain_and_handle(settle=0.35)
    env.check("Reticle modified distance",
              any(h["msg_name"] == "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE" and h["fields"].get("opType") == 3 for h in handled),
              handled)

    env.press_key(ENTER)  # 再次进入 L3 测 Delete Distance
    env.model.drain_and_handle(settle=0.3)
    for _ in range(3):
        env.press_key(DOWN)
    env.press_key(ENTER)  # opType=2 删除并退回 L2
    handled = env.model.drain_and_handle(settle=0.35)
    env.check("Reticle deleted distance",
              any(h["msg_name"] == "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE" and h["fields"].get("opType") == 2 for h in handled),
              handled)

    # ESC 退出 L2 (保存提示默认焦点 OK -> 保存退出) -> L1
    env.press_esc(label="esc L2 prompt")
    env.press_key(ENTER)  # 确认保存 -> WEAPON_SAVE_CONFIG
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("Reticle saved on exit", "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG" in msgs, msgs)

    # 5b. 闭环开关逐项验证（当前焦点在 row 12 Reticle）
    env.press_key(DOWN)  # row 13: Ballistic (初始=1)
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("ballistic_on", 0, label="Ballistic toggled OFF via response")
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("ballistic_on", 1, label="Ballistic toggled back ON")

    env.press_key(DOWN)  # row 14: Microphone
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("Microphone sent SET_USER_MEDIA_CONFIG",
              any(h["msg_name"] == "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG" for h in handled),
              [h["msg_name"] for h in handled])
    env.state_is("mic_on", 1, label="Microphone turned ON via SetUserMediaConfig rsp")

    env.press_key(DOWN)  # row 15: RAV Recording
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.3)
    env.check("RAV sent SET_USER_MEDIA_CONFIG",
              any(h["msg_name"] == "MSG_4_REQ_RES_SET_USER_MEDIA_CONFIG" for h in handled),
              [h["msg_name"] for h in handled])
    env.state_is("rav_on", 1, label="RAV Recording turned ON via SetUserMediaConfig rsp")

    # 模拟主控返回失败 result=1 时，RAV 状态保持不变
    env.model.result_code = 1
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("rav_on", 1, label="RAV Recording unchanged when result_code=1")
    env.model.result_code = 0
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("rav_on", 0, label="RAV Recording turned OFF")

    env.press_key(UP)    # row 14: Microphone -> 恢复 OFF
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("mic_on", 0, label="Microphone turned OFF")

    for _ in range(6):
        env.press_key(UP)  # row 8: Wi-Fi
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("wifi_on", 1, label="Wi-Fi turned ON via DeviceStatus")

    env.press_key(DOWN)  # row 9: Bluetooth
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("bluetooth_on", 1, label="Bluetooth turned ON via DeviceStatus")

    env.press_key(ENTER)  # Bluetooth -> OFF
    env.model.drain_and_handle(settle=0.3)
    env.state_is("bluetooth_on", 0, label="Bluetooth turned OFF")
    env.press_key(UP)    # row 8: Wi-Fi -> OFF
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.3)
    env.state_is("wifi_on", 0, label="Wi-Fi turned OFF")

    env.press_key(DOWN)  # row 9: Bluetooth
    env.press_key(DOWN)  # row 10: Tilt
    env.press_key(ENTER)
    env.press_key(ENTER)
    env.press_key(DOWN)  # row 11: Compass
    env.press_key(ENTER)
    env.press_key(ENTER)

    # 6. ESC 关闭顶层菜单并验证发 EXIT_MENU_MODE
    env.press_esc(label="esc L1")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent EXIT_MENU_MODE", "MSG_4_REQ_RES_EXIT_MENU_MODE" in msgs, msgs)
    env.state_is("top_menu_open", 0, label="top menu closed")

    errors = env.sim.errors()
    env.check("no [Error] logs", not errors, errors[:2])

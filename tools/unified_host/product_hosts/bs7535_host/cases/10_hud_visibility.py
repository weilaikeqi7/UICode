"""10 hud_visibility：所有实况 HUD 显隐规则、ROE_S8 -1 不变哨兵、菜单常驻日期/电量与零按键提示。"""

import _kit
import geo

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

    # 1b. 像素级验证：OSD-Off 显示模拟视频底层，OSD-On 顶栏按 55% alpha 合成。
    #     host 模式关闭底层动画，固定采样点不含文字/图标；960x768 为 1280x1024 的 3/4。
    frame_off = env.sim.frame(960, 768)
    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1})
    frame_on = env.sim.frame(960, 768)
    sky = (0x1C, 0x2A, 0x25)
    hud_bg = (0x08, 0x13, 0x0E)
    off_top = _kit.ppm_pixel(frame_off, 6, 6)
    on_top = _kit.ppm_pixel(frame_on, 6, 6)
    expected_top = _kit.blend_rgb(hud_bg, sky, 140)
    env.check("video underlay visible with OSD off",
              max(abs(a - b) for a, b in zip(off_top, sky)) <= 2,
              {"actual": off_top, "expected": sky})
    env.check("top bar blends 55% HUD over video",
              max(abs(a - b) for a, b in zip(on_top, expected_top)) <= 2,
              {"actual": on_top, "expected": expected_top})
    off_clear = _kit.ppm_pixel(frame_off, 750, 375)
    on_clear = _kit.ppm_pixel(frame_on, 750, 375)
    env.check("transparent OSD does not dim full frame",
              max(abs(a - b) for a, b in zip(on_clear, off_clear)) <= 2,
              {"osd_off": off_clear, "osd_on": on_clear})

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

    # 2b. 电量超限值(>100，含底层上报 255/0xFF)统一钳位至 100%
    env.notify("UiNotificationPeripheralRealTimeInfo", {
        "sdPercent": 62, "externalPower": 1, "batteryPercent": 255, "sdAvailableGB": 30.1,
    })
    env.check("255 with ext_power clears low_bat", env.state()["low_bat_visible"] == 0, env.state())
    bot_255_ac = [n.text for n in geo.audit_geometry(env.geo(), 1280, 1024, 1280, 1024)["nodes"]
                  if n.root_name == "screen" and not n.hidden and n.cls == "label" and n.y >= 960 and n.x >= 1100]
    env.check("255 with ext_power clamps to 100%",
              "100%" in bot_255_ac and not any("255" in t for t in bot_255_ac), bot_255_ac)

    env.notify("UiNotificationPeripheralRealTimeInfo", {
        "sdPercent": 62, "externalPower": 0, "batteryPercent": 255, "sdAvailableGB": 30.1,
    })
    env.check("255 without ext_power does not trigger low_bat", env.state()["low_bat_visible"] == 0, env.state())
    bot_255_bat = [n.text for n in geo.audit_geometry(env.geo(), 1280, 1024, 1280, 1024)["nodes"]
                   if n.root_name == "screen" and not n.hidden and n.cls == "label" and n.y >= 960 and n.x >= 1100]
    env.check("255 without ext_power clamps to 100%",
              "100%" in bot_255_bat and not any("255" in t for t in bot_255_bat), bot_255_bat)

    env.notify("UiNotificationPeripheralRealTimeInfo", {
        "sdPercent": 62, "externalPower": 0, "batteryPercent": 105, "sdAvailableGB": 30.1,
    })
    audit_100 = geo.audit_geometry(env.geo(), 1280, 1024, 1280, 1024)
    nodes_100 = audit_100["nodes"]
    bot_clamp = [n.text for n in nodes_100
                 if n.root_name == "screen" and not n.hidden and n.cls == "label" and n.y >= 960 and n.x >= 1100]
    env.check("battery > 100 clamps to 100%", "100%" in bot_clamp, bot_clamp)
    dt_100 = [n for n in nodes_100
              if n.root_name == "screen" and not n.hidden and n.cls == "label" and n.y >= 960 and "-" in n.text and ":" in n.text]
    bat_100 = [n for n in nodes_100
               if n.root_name == "screen" and not n.hidden and n.cls == "label" and n.y >= 960 and n.x >= 1100 and "100%" in n.text]
    env.check("100% keeps datetime unclipped on left",
              len(dt_100) == 1 and len(bat_100) == 1 and dt_100[0].parent is not None
              and dt_100[0].x >= dt_100[0].parent.x and dt_100[0].right < bat_100[0].x
              and dt_100[0].parent.x >= 870,
              [(n.x, n.right, n.parent.x if n.parent else None, n.text) for n in dt_100])

    env.notify("UiNotificationPeripheralRealTimeInfo", {
        "sdPercent": 62, "externalPower": 0, "batteryPercent": 19, "sdAvailableGB": 30.1,
    })
    nodes_19 = geo.audit_geometry(env.geo(), 1280, 1024, 1280, 1024)["nodes"]
    dt_19 = [n for n in nodes_19
             if n.root_name == "screen" and not n.hidden and n.cls == "label" and n.y >= 960 and "-" in n.text and ":" in n.text]
    bat_19 = [n for n in nodes_19
              if n.root_name == "screen" and not n.hidden and n.cls == "label" and n.y >= 960 and n.x >= 1100 and "19% !" in n.text]
    env.check("19% ! keeps datetime unclipped on left",
              len(dt_19) == 1 and len(bat_19) == 1 and dt_19[0].parent is not None
              and dt_19[0].x >= dt_19[0].parent.x and dt_19[0].right < bat_19[0].x
              and dt_19[0].parent.x >= 870,
              [(n.x, n.right, n.parent.x if n.parent else None, n.text) for n in dt_19])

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
    #    同时验证菜单态 BottomBar 右侧日期时间与电量(%)常驻显示、响应 datetime=0/1，且无按键提示
    env.state_is("roll_hidden", 0, "RollScale_L visible in LIVE")
    env.open_menu()
    env.state_is("drawer_visible", 1, "Drawer visible in L1")
    env.state_is("roll_hidden", 1, "RollScale_L hidden when Drawer opens")

    dump = _kit.audit_geo_clean(env, "l1_menu_botbar")
    audit = geo.audit_geometry(dump, canvas_w=1280, canvas_h=1024, fb_w=1280, fb_h=1024)
    vis_labels = [n for n in audit["nodes"] if n.root_name == "screen" and not n.hidden and n.cls == "label"]
    dt_nodes = [n for n in vis_labels if n.y >= 960 and n.x >= 900 and "-" in n.text and ":" in n.text]
    bat_nodes = [n for n in vis_labels if n.y >= 960 and n.x >= 1100 and "%" in n.text]
    env.check("menu BottomBar keeps datetime visible", len(dt_nodes) == 1, [n.text for n in vis_labels if n.y >= 960])
    env.check("menu BottomBar keeps battery% visible", len(bat_nodes) == 1, [n.text for n in vis_labels if n.y >= 960])

    banned = ("ESC", "确认(M)", "+/-", "+ / -", "返回 退出", "返回 L1", "[M]")
    leaked = [n.text for n in vis_labels if any(b in (n.text or "") for b in banned)]
    env.check("no key-hint labels visible in L1", len(leaked) == 0, leaked)

    env.notify("UiNotificationOsdShowSwitch", {"all": -1, "datetime": 0})
    dump_nodt = env.geo()
    vis_nodt = [n for n in geo.audit_geometry(dump_nodt, 1280, 1024, 1280, 1024)["nodes"]
                if n.root_name == "screen" and not n.hidden and n.cls == "label" and n.y >= 960 and n.x >= 900 and "-" in n.text and ":" in n.text]
    env.check("menu BottomBar honors osd_datetime=0", len(vis_nodt) == 0, [n.text for n in vis_nodt])
    env.notify("UiNotificationOsdShowSwitch", {"all": -1, "datetime": 1})

    env.esc()
    env.state_is("page", 0, "Returned to LIVE")
    env.state_is("roll_hidden", 0, "RollScale_L restored in LIVE")

"""60 geom：四语言 × 双画布形态(1024x768 全屏 & 960x720@1280x720 带边条) × 四页面几何审计与基线比对。

全部通过 Python 主控 TCP 协议驱动。
"""

NAME = "60 geom"

UP = 0
DOWN = 1
ENTER = 4

VARIANTS = [
    {"suffix": "geom-l0-1024x768", "args": ["-l", "0", "-W", "1024", "-H", "768"]},
    {"suffix": "geom-l1-1024x768", "args": ["-l", "1", "-W", "1024", "-H", "768"]},
    {"suffix": "geom-l2-1024x768", "args": ["-l", "2", "-W", "1024", "-H", "768"]},
    {"suffix": "geom-l3-1024x768", "args": ["-l", "3", "-W", "1024", "-H", "768"]},
    {"suffix": "geom-l0-framed-960x720", "args": ["-l", "0", "-W", "960", "-H", "720", "-fb", "1280x720"]},
    {"suffix": "geom-l3-framed-960x720", "args": ["-l", "3", "-W", "960", "-H", "720", "-fb", "1280x720"]},
    {"suffix": "geom-selftest-1024x768", "args": ["-l", "0", "-W", "1024", "-H", "768", "-p", "1"]},
    {"suffix": "geom-pb-thumb-1024x768", "args": ["-l", "0", "-W", "1024", "-H", "768"], "setup": "playback"},
    {"suffix": "geom-pb-table-framed", "args": ["-l", "0", "-W", "960", "-H", "720", "-fb", "1280x720", "-v", "0"], "setup": "playback"},
    {"suffix": "geom-i18n-ru-framed", "args": ["-l", "2", "-W", "960", "-H", "720", "-fb", "1280x720"], "setup": "i18n_stress"},
    {"suffix": "geom-i18n-ar-framed", "args": ["-l", "3", "-W", "960", "-H", "720", "-fb", "1280x720"], "setup": "i18n_stress"},
]


def _enter_playback_via_ipc(env):
    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.result_code = 0
    env.model.reset_media_library()

    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
        "mainDisplayCount": 1, "wifiCount": 1,
        "compassCount": 1, "gnssCount": 1, "rangeFinderCount": 1, "panTiltCount": 1,
    })
    env.notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
    env.model.send_resource_paths("ui/products/rg26c", "mock_thumbs")
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    for _ in range(7):
        env.press_key(DOWN)
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.45)
    env.state_is("in_playback_list", 1, label="in_playback_list=1")


def _enter_i18n_stress_via_ipc(env):
    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.result_code = 0

    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "lowLightVideoInputCount": 1,
        "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
        "mainDisplayCount": 1, "wifiCount": 1,
        "compassCount": 1, "gnssCount": 1, "rangeFinderCount": 1, "panTiltCount": 1,
    })
    env.notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
    env.notify("UiNotificationGnssData", {
        "valid": 1, "satelliteCount": 12, "gaussZone": 20,
        "gaussX": 4418000.5, "gaussY": 448000.25,
        "longitude": 116.3975, "latitude": 39.9087, "altitude": 55.5,
    })
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)  # 进入二级子菜单：图像参数（红外）（含超长俄语/阿语标题与行）
    env.model.drain_and_handle(settle=0.35)
    env.state_is("menu_state", 3, label="entered L2 submenu")


def run(env, variant=None):
    v = variant or {}
    setup = v.get("setup")
    suffix = v.get("suffix") or "geom"
    if setup == "playback":
        _enter_playback_via_ipc(env)
    elif setup == "i18n_stress":
        _enter_i18n_stress_via_ipc(env)

    dump = env.geo(suffix, save_baseline=True)
    if suffix == "geom-selftest-1024x768":
        env.audit("selftest_no_warnings", fail_on_warn=True)
    elif setup == "i18n_stress":
        res = env.audit(suffix + "_audit", fail_on_warn=False)
        env.check(suffix + " no parent_overflow", len(res["parent_overflow"]) == 0, res["parent_overflow"][:3])
        env.check(suffix + " no out_of_bounds", len(res["out_of_bounds"]) == 0, res["out_of_bounds"][:3])

    nodes = dump.get("nodes_used")
    env.check("geo has nodes", isinstance(nodes, int) and nodes > 40, nodes)
    roots = dump.get("roots") or []
    names = sorted(root.get("name") for root in roots)
    env.check("geo roots", names == ["screen", "sys", "top"], names)

"""40 geom：ZK1756 多语言 OSD / 菜单 / 自检 / 双回放视图几何体检与基线回归。"""

import time

NAME = "40 geom"

UP = 0
DOWN = 1
ENTER = 4

VARIANTS = [
    {"suffix": "geom-en-1024x768", "args": ["-l", "1"], "tag": "geom-en-1024x768", "setup": "menu_l1"},
    {"suffix": "geom-zh-1024x768", "args": ["-l", "0"], "tag": "geom-zh-1024x768", "setup": "menu_l1"},
    {"suffix": "geom-ru-1024x768", "args": ["-l", "2"], "tag": "geom-ru-1024x768", "setup": "menu_l1"},
    {"suffix": "geom-selftest-1024x768", "args": ["-p", "1"], "tag": "geom-selftest-1024x768", "setup": "none"},
    {"suffix": "geom-pb-thumb-1024x768", "args": ["-v", "1"], "tag": "geom-pb-thumb-1024x768", "setup": "playback"},
    {"suffix": "geom-pb-table-1024x768", "args": ["-v", "0"], "tag": "geom-pb-table-1024x768", "setup": "playback"},
]


def run(env, variant):
    env.model.drain_and_handle(settle=0.15)
    env.model.send_resource_paths()
    setup = variant["setup"]

    if setup == "menu_l1":
        env.notify("UiNotificationCompassData", {"yaw": 30.0, "pitch": 2.0, "roll": 5.0})
        env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
        time.sleep(0.15)
    elif setup == "playback":
        env.model.auto_reply = True
        env.model.reset_media_library()
        env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0})
        env.press_key(DOWN)
        env.press_key(DOWN)
        env.press_key(ENTER)
        env.model.drain_and_handle(settle=0.45)
        env.state_is("in_playback_page", 1, label="in_playback_page=1")

    dump = env.geo(variant["tag"])
    env.check("geo has nodes", bool(dump.get("roots")), "empty roots")
    env.check("geo roots", [r.get("name") for r in dump.get("roots", [])] == ["screen", "top", "sys"],
              [r.get("name") for r in dump.get("roots", [])])

"""20 menu：用主控按键事件走一遍顶层菜单 → 二级子菜单 → 返回，并做焦点与几何体检。"""

NAME = "20 menu"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4


def run(env):
    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
        "mainDisplayCount": 1, "compassCount": 1, "gnssCount": 1, "panTiltCount": 1,
    })
    env.notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})

    state = env.state()
    icons = state.get("top_icon_count", 0)
    env.check("top_icon_count present", icons >= 10, icons)

    # 打开顶层菜单
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="open top")
    env.state_is("top_menu_open", 1)
    env.state_is("hot_icons", 1, label="single hot icon")
    env.audit("menu_top")

    # 上下移动焦点：hot_index 必须跟着变且能回到原槽位
    before = env.state().get("hot_index")
    env.press_key(DOWN, label="down once")
    after = env.state().get("hot_index")
    env.check("focus moved on DOWN", before != after, "%s -> %s" % (before, after))
    env.press_key(UP, label="up once")
    back = env.state().get("hot_index")
    env.check("focus returns on UP", back == before, "%s -> %s" % (back, before))

    # 进入二级子菜单（当前焦点域）
    env.press_key(ENTER, label="enter domain")
    state = env.state()
    env.check("submenu open", state.get("menu_state") not in (0, None), state.get("menu_state"))
    env.audit("menu_sub")

    # 子菜单里再下移一行
    env.press_key(DOWN, label="submenu down")
    env.audit("menu_sub_row1")

    # 关菜单并核对状态复位
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1}, label="close all")
    env.model.drain_and_handle(settle=0.2)
    env.state_is("top_menu_open", 0, label="closed")
    env.state_is("menu_state", 0, label="menu_state reset")
    env.audit("menu_after_close")

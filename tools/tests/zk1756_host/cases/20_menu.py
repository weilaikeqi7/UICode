"""20 menu：ZK1756 顶层 21 行三页环形切换、LRF/Setting 子菜单及语言保存。"""

NAME = "20 menu"
ARGS = []

UP = 0     # ZK1756 约定：UP(0) 向下移动下标 (+1)
DOWN = 1   # DOWN(1) 向上移动下标 (-1)
ENTER = 4


def run(env):
    env.model.auto_reply = True
    env.model.drain_and_handle(settle=0.15)
    env.model.send_resource_paths()

    # 1. 打开 L1 顶层菜单第 1 页（top_page=0，焦点在 row 0 = LRF）
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="open L1 menu")
    env.state_is("top_menu_open", 1, label="top menu opened")
    env.state_is("top_page", 0, label="page 0 shown")
    env.audit("menu_l1_page0")

    # 2. UP(0) 步进 7 次跨到第 2 页（top_page=1），再步进 7 次到第 3 页（top_page=2）
    for _ in range(7):
        env.press_key(UP)
    env.state_is("top_page", 1, label="wrapped to page 1")
    for _ in range(7):
        env.press_key(UP)
    env.state_is("top_page", 2, label="wrapped to page 2")
    env.audit("menu_l1_page2")

    # 3. 回到第 1 页第 0 项 LRF 并打开二级菜单，随后 ESC 退回
    for _ in range(7):
        env.press_key(UP)
    env.state_is("top_page", 0, label="wrapped back to page 0")
    env.press_key(ENTER)  # 打开 LRF 子菜单
    env.audit("menu_l2_lrf")
    env.press_esc(label="esc LRF")

    # 4. 从 row 0 按 1 次 DOWN(1) 环绕到末项 row 20 (Setting)，打开 Setting -> Language 切语言
    env.press_key(DOWN)
    env.state_is("top_page", 2, label="Setting page 2")
    env.press_key(ENTER)  # 打开 Setting 子菜单 (row 0 = Date)
    env.audit("menu_l2_settings")
    env.press_key(UP)     # row 1 = Time
    env.press_key(UP)     # row 2 = Language
    env.press_key(ENTER)  # 进入语言编辑
    env.press_key(UP)     # 切换到下一语言包 -> 发送 SAVE_LANGUAGE_CONFIG
    handled = env.model.drain_and_handle(settle=0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent SAVE_LANGUAGE_CONFIG", "MSG_4_REQ_RES_SAVE_LANGUAGE_CONFIG" in msgs, msgs)
    env.press_key(ENTER)  # 退出语言编辑
    env.press_esc(label="esc Setting")

    # 5. ESC 关闭顶层菜单并验证发 EXIT_MENU_MODE
    env.press_esc(label="esc L1")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent EXIT_MENU_MODE", "MSG_4_REQ_RES_EXIT_MENU_MODE" in msgs, msgs)
    env.state_is("top_menu_open", 0, label="top menu closed")

    errors = env.sim.errors()
    env.check("no [Error] logs", not errors, errors[:2])

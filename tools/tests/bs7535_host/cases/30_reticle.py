"""30 reticle：A03 11行(含自适应/手动亮度)、A11 两段式+4位距离编辑器、A12 L4校枪、脏退出提示。"""

NAME = "30_reticle"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True

    env.open_menu()
    for _ in range(4):
        env.press_key(DOWN)  # row 4 = 05 分划板
    env.press_key(ENTER)
    env.state_is("drawer_rows", 11, "A03 Reticle L2 has 11 rows")

    # 行 6 (manual_luma): 下移 6 步 -> 进入 LOCK -> +1 调节 -> 发 WEAPON_SET_RETICLE_LUMA -> M 退出 LOCK
    for _ in range(6):
        env.press_key(DOWN)
    env.press_key(ENTER)
    env.press_key(UP)
    env.press_key(ENTER)
    handled = env.drain(0.3)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent WEAPON_SET_RETICLE_LUMA", "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA" in msgs, msgs)

    # 行 8 (距离管理 A11): 下移 2 步 -> ENTER 进距离列表 -> 再下移 1 步到 新增距离 -> 打开 DistanceEditorCard (aux=4)
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("page", 9, "Entered A11 Distance Manager")
    env.press_key(DOWN)  # 新增距离
    env.press_key(ENTER)
    env.state_is("aux_card", 4, "DistanceEditorCard opened (aux=4)")
    env.press_key(UP)    # 千位 +1
    for _ in range(4):
        env.press_key(ENTER)  # 4 位依次确认提交
    handled = env.drain(0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent OPERATE_SHOOT_DISTANCE add", "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE" in msgs, msgs)

    # 返回到 A03 (因 dirty=true, ESC 触发保存提示弹窗 active_modal=5)
    env.esc()
    env.state_is("page", 8, "Back on A03 Reticle L2")
    env.esc()
    env.state_is("active_modal", 5, "Dirty exit triggers save prompt modal")
    env.press_key(DOWN)  # focus Save
    env.press_key(ENTER)
    handled = env.drain(0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("dirty exit sent WEAPON_SAVE_CONFIG", "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG" in msgs, msgs)
    env.force_close_menu()

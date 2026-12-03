"""30 reticle：A03 11行、A11 20距离+添加、0/9999边界、A12校准确认与脏退出提示。"""

import _kit
import link

NAME = "30_reticle"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4


def _visible_texts(env):
    return [n.get("text", "") for _, n, _, _, _ in _kit.walk_geo_nodes(env.geo())
            if not n.get("hidden") and n.get("cls") == "label" and n.get("text")]


def _requests(handled, msg_name):
    return [h["fields"] for h in handled if h["msg_name"] == msg_name]


def _set_distance_digits(env, digits):
    """在当前距离编辑器位输入 4 位数字并提交。"""
    for index, digit in enumerate(digits):
        current = 1 if index == 1 else 0  # 新增编辑器初值 0100
        if index > 1:
            current = 0
        delta = digit - current
        if delta > 0:
            for _ in range(delta):
                env.press_key(UP)
        elif delta < 0:
            for _ in range(-delta):
                env.press_key(DOWN)
        env.press_key(ENTER)


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True

    # 预置 18 个距离，随后通过 UI 添加 0 与 9999，最终验证 20 距离 + 添加行。
    gun = env.model.reticle["weapons"][0]
    gun["items"] = [
        {"dist": 100 + index * 100, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0}
        for index in range(18)
    ]
    gun["default_dist_idx"] = 1
    env.model.send_reticle_overall()

    env.open_menu()
    for _ in range(5):
        env.press_key(DOWN)  # row 5 = 06 分划板
    env.press_key(ENTER)
    env.state_is("page", 9, "Entered A03 Reticle L2")
    env.state_is("drawer_rows", 11, "A03 Reticle L2 has 11 rows")

    # 行 6 (manual_luma)：进入 LOCK -> UI +1 (6->7) -> 协议下发 70 -> M 退出 LOCK。
    for _ in range(6):
        env.press_key(DOWN)
    env.press_key(ENTER)
    env.press_key(UP)
    env.press_key(ENTER)
    handled = env.drain(0.3)
    luma = _requests(handled, "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA")
    env.check("sent WEAPON_SET_RETICLE_LUMA brightness=70 (UI 7 x10)",
              len(luma) == 1 and luma[0].get("brightness") == 70, luma)

    # 行 8 (距离管理 A11)：查询后显示 18 个距离 + 添加行。
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("page", 10, "Entered A11 Distance Manager")
    query = env.drain(0.35)
    query_reqs = _requests(query, "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE")
    env.check("Distance Manager queries current gun",
              len(query_reqs) == 1 and query_reqs[0].get("opType") == 0, query_reqs)
    env.state_is("drawer_rows", 19, "18 distances plus Add Distance row")

    # 添加距离 0：0100 -> 0000。
    for _ in range(18):
        env.press_key(DOWN)
    env.check("Add Distance row visible", "新增射击距离" in _visible_texts(env), _visible_texts(env))
    env.press_key(ENTER)
    env.state_is("aux_card", 4, "DistanceEditorCard opened for zero boundary")
    _set_distance_digits(env, (0, 0, 0, 0))
    add_zero = env.drain(0.35)
    add_zero_reqs = _requests(add_zero, "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE")
    env.check("Add Distance accepts 0",
              len(add_zero_reqs) == 1 and add_zero_reqs[0].get("opType") == 1
              and add_zero_reqs[0].get("distanceValue") == 0, add_zero_reqs)
    env.state_is("drawer_rows", 20, "19 distances plus Add Distance row after adding 0")

    # 添加距离 9999：0100 -> 9999。新增 0 后焦点停在新距离行，先绕回首行。
    env.press_key(DOWN)
    env.press_key(DOWN)
    for _ in range(19):
        env.press_key(DOWN)
    env.check("Add Distance row remains visible at 19 distances",
              "新增射击距离" in _visible_texts(env), _visible_texts(env))
    env.press_key(ENTER)
    env.state_is("aux_card", 4, "DistanceEditorCard opened for 9999 boundary")
    _set_distance_digits(env, (9, 9, 9, 9))
    add_max = env.drain(0.35)
    add_max_reqs = _requests(add_max, "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE")
    env.check("Add Distance accepts 9999",
              len(add_max_reqs) == 1 and add_max_reqs[0].get("opType") == 1
              and add_max_reqs[0].get("distanceValue") == 9999, add_max_reqs)
    env.state_is("drawer_rows", 21, "20 distances plus Add Distance row at capacity")
    env.press_key(DOWN)  # 9999 -> 添加行，使 0/9999/添加同时进入可视区
    dist_texts = _visible_texts(env)
    env.check("Distance list shows both boundaries and Add row",
              all(text in dist_texts for text in ("0 m ", "9999 m ", "新增射击距离")), dist_texts)

    # A12：从添加行绕回首行后选择距离 -> 进入校枪 -> 保存校准确认。
    env.press_key(DOWN)
    env.press_key(ENTER)  # 选择第一个距离，进入单距离动作页
    env.state_is("drawer_rows", 4, "Selected distance shows four stage-two actions")
    env.press_key(DOWN)
    env.press_key(ENTER)  # 进入校枪归零
    env.state_is("page", 11, "Entered A12 Zero Calibration")
    env.state_is("drawer_rows", 7, "A12 has seven calibration rows")
    env.press_key(ENTER)  # X 偏移 LOCK
    env.press_key(UP)
    env.press_key(ENTER)
    for _ in range(4):
        env.press_key(DOWN)  # row 4: 保存校准
    env.press_key(ENTER)
    env.state_is("active_modal", 6, "A12 save opens zero-action confirmation modal")
    env.press_key(DOWN)   # 默认焦点在取消，切换到保存
    env.press_key(ENTER)
    calib = env.drain(0.45)
    zero_reqs = _requests(calib, "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO")
    save_reqs = _requests(calib, "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG")
    env.check("A12 confirmation writes absolute zero",
              len(zero_reqs) == 1 and zero_reqs[0].get("zeroType") == 1, zero_reqs)
    env.check("A12 zero response triggers WEAPON_SAVE_CONFIG", len(save_reqs) == 1, save_reqs)
    env.state_is("active_modal", 0, "A12 confirmation closes modal")

    # 保存响应已自动返回单距离动作页；再返回距离列表与 A03，制造脏状态验证 ESC 保存提示。
    env.state_is("drawer_rows", 4, "Save response returned to distance stage-two actions")
    env.esc()  # 单距离动作页 -> 距离列表
    env.state_is("drawer_rows", 21, "Returned to 20-distance list")
    env.esc()  # 距离列表 -> A03
    env.state_is("page", 9, "Back on A03 Reticle L2")
    # 返回焦点恢复：当初从 A03 row 8 (距离管理) 下钻，ESC 返回后焦点停在 row 8
    # （而非旧行为的 row 0）。先 UP 8 次回到 row 0 (分划板显示) 再切换制造 dirty。
    for _ in range(8):
        env.press_key(UP)
    env.press_key(ENTER)  # 切换分划板显示，制造 dirty
    env.drain(0.2)
    env.esc()
    env.state_is("active_modal", 5, "Dirty exit triggers save prompt modal")
    # 默认焦点在「取消」，直接 ENTER 取消：关闭弹窗并退回 L1，焦点应恢复在 06 分划板 (row 5)，
    # 且菜单本地弹窗关闭不得发送 EXIT_DIALOG_BOX（避免固件清除菜单按键窗口）。
    env.press_key(ENTER)
    cancel_msgs = [h["msg_name"] for h in env.drain(0.25)]
    env.check("dirty exit cancel must NOT send EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" not in cancel_msgs, cancel_msgs)
    env.state_is("active_modal", 0, "Dirty exit cancel closes modal")
    env.state_is("page", 1, "Dirty exit cancel returns to L1")
    env.state_is("focus_row", 5, "Dirty exit cancel restores focus to 06 Reticle (row 5)")
    # 验证回到 L1 后上下导航仍正常（DOWN -> row 6，UP -> row 5），再重新进入 06 分划板。
    env.press_key(DOWN)
    env.state_is("focus_row", 6, "L1 navigation DOWN moves from row 5 to row 6 after cancel")
    env.press_key(UP)
    env.state_is("focus_row", 5, "L1 navigation UP returns to row 5")
    env.press_key(ENTER)
    env.state_is("page", 9, "Re-entered A03 Reticle L2 from row 5")
    env.press_key(ENTER)  # 切换分划板显示，制造 dirty
    env.drain(0.2)
    env.esc()
    env.state_is("active_modal", 5, "Dirty exit triggers save prompt modal again")
    env.press_key(DOWN)  # focus Save
    env.press_key(ENTER)
    dirty_save = env.drain(0.35)
    save_reqs = _requests(dirty_save, "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG")
    save_msgs = [h["msg_name"] for h in dirty_save]
    env.check("dirty exit sent WEAPON_SAVE_CONFIG", len(save_reqs) == 1, save_reqs)
    env.check("dirty exit save must NOT send EXIT_DIALOG_BOX",
              "MSG_4_REQ_RES_EXIT_DIALOG_BOX" not in save_msgs, save_msgs)
    env.force_close_menu()

    # 3.1.3/3.2.1.2 分划板更新通知: -1 哨兵与缺失 BMP 文件均不得误置为显示或触发未就绪叠加。
    msg_id, payload = link.encode_notify_reticle_update([
        {"state": -1, "width": 100, "height": 100, "cuttingWidth": 100, "cuttingHeight": 100, "name": ""},
        {"state": -1, "width": 100, "height": 100, "cuttingWidth": 100, "cuttingHeight": 100, "name": ""},
        {"state": 1, "width": 100, "height": 100, "cuttingWidth": 100, "cuttingHeight": 100,
         "name": "/run/nonexistent_reticleUi2.bmp"},
    ])
    ok, detail = env.sim.push_raw_frame(msg_id, payload)
    env.check("reticle -1 sentinel and missing BMP push ok", ok, detail)
    env.state_is("reticle_overlay_hidden", 1, "Reticle -1 sentinel and missing BMP stay hidden")

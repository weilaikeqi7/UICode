"""30 playback：ZK1756 回放默认时间、分页、播放/停止及删除二次确认弹窗闭环。"""

import datetime

NAME = "30 playback"
ARGS = []

UP = 0     # ZK1756: UP(0) = ui_focus_prev()（上一项）
DOWN = 1   # DOWN(1) = ui_focus_next()（下一项）
ENTER = 4


def run(env):
    env.model.auto_reply = True
    env.model.result_code = 0
    env.model.reset_media_library()
    env.model.drain_and_handle(settle=0.15)
    env.model.send_resource_paths()

    # 1. 打开顶层菜单，按 2 次 UP(0) 从第 1 行环形回绕到 ZK_TOP_PLAYBACK(20)，按 ENTER 进回放页
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="open top menu")
    env.press_key(UP)
    env.press_key(UP)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.45)
    msgs = [h["msg_name"] for h in handled]
    env.check("playback requested list", "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST" in msgs, msgs)
    first_reqs = [h["fields"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]
    env.check("initial query unfiltered", bool(first_reqs) and first_reqs[0].get("year") == 2024, first_reqs)
    env.state_is("in_playback_page", 1, label="in_playback_page=1")

    pb_audit = env.audit("playback_list_page1")
    vis_texts = [n.text for n in pb_audit["nodes"] if not n.hidden and n.text]
    cur_year = str(datetime.datetime.now().year)
    env.check("playback defaults to current year", cur_year in vis_texts, vis_texts)
    env.check("playback shows 1/3 pager", "1/3" in vis_texts, vis_texts)
    env.check("playback shows mock_01.mp4", "mock_01.mp4" in vis_texts, vis_texts)

    # 2. 初始列表返回后默认聚焦在首条媒体(slot 9) -> 按 10 次 UP(0) 经 0 回绕到 Next(slot 23) -> ENTER 翻到第 2 页
    for _ in range(10):
        env.press_key(UP)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.4)
    starts = [h["fields"]["startIndex"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]
    env.check("next page startIndex==12", 12 in starts, starts)

    # 3. UP(0) 到 Previous 按钮 -> ENTER 回到第 1 页
    env.press_key(UP)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.4)
    starts = [h["fields"]["startIndex"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]
    env.check("prev page startIndex==0", 0 in starts, starts)

    # 4. 从 Previous(slot 22) 向回走 13 步 UP(0) 到第 1 条媒体(slot 9 = mock_01.mp4)并 ENTER 播放
    for _ in range(13):
        env.press_key(UP)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.35)
    play_reqs = [h for h in handled if h["msg_name"] == "MSG_4_REQ_RES_PLAY_MEDIA_FILE"]
    env.check("sent PlayMediaFile(mock_01.mp4)",
              len(play_reqs) == 1 and play_reqs[0]["fields"].get("fileName") == "mock_01.mp4",
              play_reqs)
    env.state_is("in_video_play", 1, label="entered video play")
    env.audit("playback_video_screen")

    # 5. 播放屏：UP/DOWN 切相邻 -> ENTER 停止返回列表
    env.press_key(UP)
    env.press_key(DOWN)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent PlayAdjacentMediaFile", "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE" in msgs, msgs)
    env.check("sent StopMediaFilePlay", "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY" in msgs, msgs)
    env.state_is("in_video_play", 0, label="returned from video play")

    # 6. 切到 Delete Mode（从 slot 9 按 UP 到 slot 8）-> ENTER 切模式 -> DOWN 回 slot 9 触发删除弹窗
    env.press_key(UP)
    env.press_key(ENTER)
    env.press_key(DOWN)
    env.press_key(ENTER)  # 打开删除二次确认弹窗（默认聚焦 Cancel）
    env.state_is("pb_delete_confirm_open", 1, label="delete confirm dialog opened")
    env.audit("playback_delete_confirm")

    # 6a. 默认焦点在 Cancel -> 直接 ENTER 取消（不发删除请求，焦点回到 mock_01.mp4）
    env.press_key(ENTER)
    handled_cancel = env.model.drain_and_handle(settle=0.25)
    cancel_del = [h for h in handled_cancel if h["msg_name"] == "MSG_4_REQ_RES_DEL_MEDIA_FILE"]
    env.check("delete cancel sends no request", len(cancel_del) == 0, cancel_del)
    env.state_is("pb_delete_confirm_open", 0, label="delete dialog closed on cancel")

    # 6b. 再次 ENTER 弹窗 -> DOWN 切到 OK -> ENTER 确认删除 mock_01.mp4
    env.press_key(ENTER)
    env.state_is("pb_delete_confirm_open", 1, label="delete dialog reopened")
    env.press_key(DOWN)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.4)
    del_reqs = [h for h in handled if h["msg_name"] == "MSG_4_REQ_RES_DEL_MEDIA_FILE"]
    env.check("sent DeleteMediaFile(mock_01.mp4)",
              len(del_reqs) == 1 and del_reqs[0]["fields"].get("fileName") == "mock_01.mp4",
              del_reqs)
    env.state_is("pb_delete_confirm_open", 0, label="delete dialog closed on ok")

    # 7. 从第 1 条媒体(slot 9) 按 12 次 DOWN(1) 到 Back(slot 21) -> ENTER 退出回放
    for _ in range(12):
        env.press_key(DOWN)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent ExitPlaybackList", "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST" in msgs, msgs)
    env.state_is("in_playback_page", 0, label="exited playback list")

    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    env.model.drain_and_handle(settle=0.2)
    # 模拟相册仅提供 mock_01..12.jpg，第 2 页及删首条后出现的 mock_13..24 会触发 ZK1756
    # playback_view 的 lv_image_set_src 回退尝试打开不存在的缩略图；其余 [Error] 一律视为失败
    errors = [e for e in env.sim.errors() if "image_decoder_get_info: File open failed" not in e]
    env.check("no [Error] logs", not errors, errors[:2])

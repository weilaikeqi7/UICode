"""50 playback：回放列表分页 (28条=3页)、播放/相邻切换/停止/删除 VAR 请求与几何体检。"""

import datetime

import link

NAME = "50 playback"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4
LIST = "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"


def _list_requests(env):
    return [h["fields"] for h in env.model.drain_and_handle(settle=0.15)
            if h["msg_name"] == LIST]


def _check_pager(env, expected, label):
    nodes = env.audit("playback_pager")["nodes"]
    visible = [n.text for n in nodes if not n.hidden and n.text]
    env.check(label, expected in visible, visible)
    return visible


def _check_paging_replies(env, page_rows, exp_pages):
    # 初始焦点在「全部」，先翻到第二页，再重新查询首页。
    env.press_key(UP)
    env.press_key(ENTER)
    _list_requests(env)
    env.press_key(DOWN)
    env.press_key(ENTER)
    starts = [r["startIndex"] for r in _list_requests(env)]
    env.check("All queries startIndex=0", starts == [0], starts)
    visible = _check_pager(env, "1/%d" % exp_pages, "All resets the page counter")
    env.check("All shows first-page media", "mock_01.mp4" in visible, visible)

    env.press_key(UP)
    env.press_key(ENTER)
    starts = [r["startIndex"] for r in _list_requests(env)]
    env.check("next after All queries page 2", starts == [page_rows], starts)
    _check_pager(env, "2/%d" % exp_pages, "next after All shows page 2")

    # 保留第三页的响应，等第二次翻页按键已被处理再送达。
    env.model.auto_reply = False
    try:
        env.press_key(ENTER)
        starts = [r["startIndex"] for r in _list_requests(env)]
        env.check("third page query sent", starts == [2 * page_rows], starts)
        env.press_key(UP)
        env.press_key(ENTER)
        discarded = _list_requests(env)
        env.check("previous page not sent while third page is pending", not discarded, discarded)
        media = env.model.media_library
        msg_id, frame = link.encode_rsp_media_list(0, len(media), media[2 * page_rows:3 * page_rows])
        accepted, detail = env.model.send_raw_response(LIST, msg_id, frame)
        env.check("third-page response accepted", accepted, detail)
    finally:
        env.model.auto_reply = True
    _check_pager(env, "3/%d" % exp_pages, "late third-page response keeps the correct page")

    # 末页条目减少后，原「上一页」焦点槽超出范围，界面将焦点移回「全部」。
    env.press_key(ENTER)
    starts = [r["startIndex"] for r in _list_requests(env)]
    env.check("All on the last page queries startIndex=0", starts == [0], starts)
    _check_pager(env, "1/%d" % exp_pages, "All from the last page resets the counter")


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.result_code = 0
    env.model.reset_media_library()

    # 1. 下发能力 + 融合模式(确保全部 12 槽位不裁剪) + 缩略图资源路径 + 打开菜单进入 PLAYBACK 域（槽位 7）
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
    env.press_key(ENTER)  # 进入回放列表，发出 GetMediaFileList(start=0)
    handled = env.model.drain_and_handle(settle=0.45)
    msgs = [h["msg_name"] for h in handled]
    env.check("playback requested list", "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST" in msgs, msgs)
    first_reqs = [h["fields"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]
    env.check("initial list query unfiltered", bool(first_reqs) and first_reqs[0].get("year") == 2024, first_reqs)
    env.state_is("in_playback_list", 1, label="in_playback_list=1")
    page_rows = int(env.state().get("page_rows", 12) or 12)

    pb_audit = env.audit("playback_list_page1")
    vis_texts = [n.text for n in pb_audit["nodes"] if not n.hidden and n.text]
    cur_year = str(datetime.datetime.now().year)
    env.check("playback filter defaults to current year", cur_year in vis_texts, vis_texts)
    env.check("playback shows single '全部' button", vis_texts.count("全部") == 1, vis_texts)
    exp_pages = (28 + page_rows - 1) // page_rows
    env.check("playback shows 1/%d pager" % exp_pages, ("1/%d" % exp_pages) in vis_texts, vis_texts)
    env.check("playback shows mock_01.mp4", "mock_01.mp4" in vis_texts, vis_texts)
    _check_paging_replies(env, page_rows, exp_pages)

    # 2. 聚焦 0(全部) -> 向上 1 步到达末槽 下一页(9+page_rows+2)，按 ENTER 翻到第 2 页
    env.press_key(UP)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.4)
    starts = [h["fields"]["startIndex"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]
    env.check("next page startIndex==%d" % page_rows, page_rows in starts, starts)

    # 3. 向上 1 步到 上一页，按 ENTER 回到第 1 页
    env.press_key(UP)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.4)
    starts = [h["fields"]["startIndex"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]
    env.check("prev page startIndex==0", 0 in starts, starts)

    # 4. 回到第 1 条媒体（从 上一页 向上 page_rows+1 步到 slot 9）并按 ENTER 播放（VAR 请求 PlayMediaFile）
    # slot 顺序：0..8(过滤与模式), 9..8+page_rows(本页媒体), 随后 返回 / 上一页 / 下一页
    for _ in range(page_rows + 1):
        env.press_key(UP)
    env.model.result_code = 1
    env.press_key(ENTER)
    rejected = env.model.drain_and_handle(settle=0.2)
    env.check("sent play request before receiving failure",
              any(h["msg_name"] == "MSG_4_REQ_RES_PLAY_MEDIA_FILE" for h in rejected), rejected)
    env.state_is("in_video_play", 0, label="rejected playback keeps the list")
    env.model.result_code = 0
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.35)
    play_reqs = [h for h in handled if h["msg_name"] == "MSG_4_REQ_RES_PLAY_MEDIA_FILE"]
    env.check("sent PlayMediaFile(mock_01.mp4)",
              len(play_reqs) == 1 and play_reqs[0]["fields"].get("fileName") == "mock_01.mp4",
              play_reqs)
    env.state_is("in_video_play", 1, label="entered video play screen")
    env.audit("playback_video_screen")

    # 5. 视频播放屏操作：UP(上一个) / DOWN(下一个) / ENTER(停止播放)
    env.press_key(UP)
    env.press_key(DOWN)
    env.model.result_code = 1
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent PlayAdjacentMediaFile", "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE" in msgs, msgs)
    env.check("sent StopMediaFilePlay", "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY" in msgs, msgs)
    env.state_is("in_video_play", 1, label="rejected stop keeps the playback page")
    env.model.result_code = 0
    env.press_key(ENTER)
    env.model.drain_and_handle(settle=0.2)
    env.state_is("in_video_play", 0, label="returned from video play")

    # 6. 切到 删除模式（当前在 slot 9 -> UP 到 slot 8 删除模式），按 ENTER 切模式，再 DOWN 到 slot 9 触发删除确认弹窗
    env.press_key(UP)
    env.press_key(ENTER)
    env.press_key(DOWN)
    env.press_key(ENTER)  # 打开删除二次确认弹窗（默认聚焦取消）
    env.state_is("pb_delete_confirm_open", 1, label="delete confirm dialog opened")
    env.audit("playback_delete_confirm")

    # 6a. 默认焦点在"取消"，直接按 ENTER 取消（不发删除请求，弹窗关闭）
    env.press_key(ENTER)
    handled_cancel = env.model.drain_and_handle(settle=0.25)
    cancel_del = [h for h in handled_cancel if h["msg_name"] == "MSG_4_REQ_RES_DEL_MEDIA_FILE"]
    env.check("delete cancel sends no request", len(cancel_del) == 0, cancel_del)
    env.state_is("pb_delete_confirm_open", 0, label="delete confirm dialog closed on cancel")

    # 6b. 再次 ENTER 弹窗 -> UP 切换到"确定" -> ENTER 确认删除 mock_01.mp4
    env.press_key(ENTER)
    env.state_is("pb_delete_confirm_open", 1, label="delete confirm dialog reopened")
    env.press_key(UP)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.4)
    del_reqs = [h for h in handled if h["msg_name"] == "MSG_4_REQ_RES_DEL_MEDIA_FILE"]
    env.check("sent DeleteMediaFile(mock_01.mp4)",
              len(del_reqs) == 1 and del_reqs[0]["fields"].get("fileName") == "mock_01.mp4",
              del_reqs)
    env.state_is("pb_delete_confirm_open", 0, label="delete confirm dialog closed on ok")

    # 7. 返回主屏（当前焦点在 slot 9，slot 9+page_rows 是 返回，按 page_rows 次 DOWN 到 返回）
    for _ in range(page_rows):
        env.press_key(DOWN)
    env.press_key(ENTER)
    handled = env.model.drain_and_handle(settle=0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent ExitPlaybackList", "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST" in msgs, msgs)
    env.state_is("in_playback_list", 0, label="exited playback list")

    # 关闭顶层菜单
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    env.model.drain_and_handle(settle=0.2)
    errors = env.sim.errors()
    env.check("no [Error] logs", not errors, errors[:2])

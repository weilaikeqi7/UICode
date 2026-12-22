"""31 playback osd switch / media play operate：停止播放后回到回放列表并恢复焦点；OSD(0) 不误退；列表页 ESC 才退出回放页。"""

NAME = "31 playback osd switch"
ARGS = []

UP = 0     # ZK1756: UP(0) = ui_focus_prev()（上一项）
DOWN = 1   # DOWN(1) = ui_focus_next()（下一项）
ENTER = 4


def _open_menu_and_enter_playback(env):
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="open top menu")
    env.press_key(UP, label="nav to Playback row")
    env.press_key(UP, label="nav to Playback row")
    env.press_key(ENTER, label="enter playback")
    handled = env.model.drain_and_handle(settle=0.4)
    msgs = [h["msg_name"] for h in handled]
    env.check("entered playback list", "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST" in msgs, msgs)
    env.state_is("in_playback_page", 1, label="in_playback_page=1")


def _esc_out_of_list_and_close_menu(env, tag):
    env.state_is("focused", 1, label=f"focus in playback list ({tag})")
    env.press_esc(label=f"esc leave playback list ({tag})")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check(f"list ESC sent ExitPlaybackList ({tag})", "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST" in msgs, msgs)
    env.state_is("in_playback_page", 0, label=f"left playback list ({tag})")
    env.state_is("top_menu_open", 1, label=f"menu still open with Playback row focused ({tag})")
    env.state_is("focused", 1, label=f"focus restored to Playback row ({tag})")
    env.press_esc(label=f"esc close top menu ({tag})")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check(f"ESC sent EXIT_MENU_MODE ({tag})", "MSG_4_REQ_RES_EXIT_MENU_MODE" in msgs, msgs)
    env.check(f"ESC sent no StopMediaFilePlay ({tag})", "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY" not in msgs, msgs)


def run(env):
    env.model.auto_reply = True
    env.model.result_code = 0
    env.model.reset_media_library()
    env.model.drain_and_handle(settle=0.15)
    env.model.send_resource_paths()

    # 1. 播放开始前主控先发 OSD all=0（隐藏 OSD），UI 不能误退出回放列表
    _open_menu_and_enter_playback(env)
    env.notify("UiNotificationOsdShowSwitch", {"all": 0, "datetime": 0}, label="osd off at play start")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check("osd off sent no ExitPlaybackList", "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST" not in msgs, msgs)
    env.state_is("in_playback_page", 1, label="in_playback_page stays 1 on osd off")
    env.state_is("top_menu_open", 1, label="menu still open on osd off")

    # 2. 播放首条进入全屏播放条；媒体播放操作通知 action=1（开始播放）不改界面
    env.press_key(ENTER, label="play first file")
    env.model.drain_and_handle(settle=0.35)
    env.state_is("in_video_play", 1, label="in_video_play=1")
    env.notify("UiNotificationMediaFilePlayOperate", {"action": 1}, label="media play start")
    env.model.drain_and_handle(settle=0.15)
    env.state_is("in_video_play", 1, label="play operate start keeps playbar")

    # 3. 全屏播放条期间主控下发 OSD all=1（停止播放）：应回放列表，不能退出回放页到主界面
    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1}, label="osd switch during playbar")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check("osd switch sent no ExitPlaybackList", "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST" not in msgs, msgs)
    env.state_is("in_video_play", 0, label="left playbar")
    env.state_is("in_playback_page", 1, label="back to playback list, not main")
    env.state_is("top_menu_open", 1, label="menu remains open")
    _esc_out_of_list_and_close_menu(env, "osd switch")

    # 4. 再进回放并播放，主控仅下发 MEDIA_FILE_PLAY_OPERATE action=0（停止播放）也回到列表
    _open_menu_and_enter_playback(env)
    env.press_key(ENTER, label="play first file again")
    env.model.drain_and_handle(settle=0.35)
    env.state_is("in_video_play", 1, label="in_video_play=1 again")
    env.notify("UiNotificationMediaFilePlayOperate", {"action": 0}, label="media play stop")
    handled = env.model.drain_and_handle(settle=0.25)
    msgs = [h["msg_name"] for h in handled]
    env.check("play-operate stop sent no ExitPlaybackList", "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST" not in msgs, msgs)
    env.state_is("in_video_play", 0, label="left playbar on play-operate stop")
    env.state_is("in_playback_page", 1, label="back to playback list on play-operate stop")
    env.state_is("focused", 1, label="focus restored to list row")
    _esc_out_of_list_and_close_menu(env, "play-operate stop")

    # 5. 回放列表页期间收到 OSD all=1：保持列表与焦点，之后 ESC 正常退出
    _open_menu_and_enter_playback(env)
    env.notify("UiNotificationOsdShowSwitch", {"all": 1, "datetime": 1}, label="osd switch in list")
    env.model.drain_and_handle(settle=0.25)
    env.state_is("in_playback_page", 1, label="list stays on osd all=1")
    _esc_out_of_list_and_close_menu(env, "list osd switch")

    errors = [e for e in env.sim.errors() if "image_decoder_get_info: File open failed" not in e]
    env.check("no [Error] logs", not errors, errors[:2])

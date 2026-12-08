"""40 playback_5x4：方案 5A (4x2 每页8张, 280x224 严格5:4)、筛选、本地化、删除与全屏。"""

import datetime
import _kit

NAME = "40_playback_5x4"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4


def _visible_texts(env):
    return [n.get("text", "") for _, n, _, _, _ in _kit.walk_geo_nodes(env.geo())
            if not n.get("hidden") and n.get("cls") == "label" and n.get("text")]


def _switch_language(env, lang_id):
    env.notify("UiNotificationDeviceInitConfig", {"satelliteSystem": 0, "language": lang_id})


def run(env):
    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.reset_media_library()
    env.model.send_resource_paths("ui/products/bs7535", "mock_thumbs")

    env.open_menu()
    for _ in range(8):
        env.press_key(DOWN)  # row 8 = 09 媒体回放
    env.press_key(ENTER)
    handled = env.drain(0.45)
    reqs = [h["fields"] for h in handled if h["msg_name"] == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]
    env.check("playback requestCount == 8 (5A)", bool(reqs) and reqs[0].get("requestCount") == 8, reqs)
    env.check("playback default year == 2024 (UI_MEDIA_YEAR_ALL)", bool(reqs) and reqs[0].get("year") == 2024, reqs)
    env.state_is("in_playback", 1, "in_playback == 1")
    env.state_is("pb_page_rows", 8, "playback paging uses eight rows per page")
    env.state_is("drawer_visible", 0, "drawer hidden during playback")
    env.state_is("reticle_overlay_hidden", 1, "reticle overlay hidden during playback")

    # 几何体检：8 张卡片均解码并渲染严格 280x224 (5:4) 缩略图，布局为 4 列 x 2 行。
    dump = _kit.audit_geo_clean(env, "playback_5x4")
    thumb_imgs = [(int(n["x"]), int(n["y"]), int(n["w"]), int(n["h"]))
                  for _, n, _, _, _ in _kit.walk_geo_nodes(dump)
                  if not n.get("hidden") and n.get("cls") == "image"
                  and int(n.get("w", 0)) == 280 and int(n.get("h", 0)) == 224]
    env.check("found 8 visible 280x224 (5:4) decoded thumb images", len(thumb_imgs) == 8, len(thumb_imgs))
    env.check("playback grid has four columns", len({item[0] for item in thumb_imgs}) == 4, thumb_imgs)
    env.check("playback grid has two rows", len({item[1] for item in thumb_imgs}) == 2, thumb_imgs)

    # 页码与每页数量随语言本地化。
    page_expected = {
        0: "每页 8 · 第 1 / 4 页",
        1: "8 per page · Page 1 / 4",
        2: "8 на стр. · Стр. 1 / 4",
    }
    for lang_id, expected in page_expected.items():
        _switch_language(env, lang_id)
        texts = _visible_texts(env)
        env.check("playback page indicator localized lang=%d" % lang_id,
                  expected in texts, {"expected": expected, "texts": texts[-12:]})
    _switch_language(env, 0)

    # 打开筛选浮层：年月日时分默认预填当前系统时间（而非全部 All）。
    for _ in range(3):
        env.press_key(UP)  # cards[0] -> btn_del_mode -> btn_refresh -> btn_filter
    env.press_key(ENTER)
    env.state_is("pb_filter_open", 1, "FilterPopover opened")
    flt_dump = _kit.audit_geo_clean(env, "playback_filter")
    now = datetime.datetime.now()
    cur_year = str(max(2025, now.year))
    vis_texts = [n.get("text", "") for _, n, _, _, _ in _kit.walk_geo_nodes(flt_dump)
                 if not n.get("hidden") and n.get("cls") == "label" and n.get("text")]
    env.check("filter default year prefilled to current year %s" % cur_year,
              cur_year in vis_texts, vis_texts[-16:])
    env.esc()
    env.state_is("pb_filter_open", 0, "FilterPopover closed")
    for _ in range(3):
        env.press_key(DOWN)  # btn_filter -> btn_refresh -> btn_del_mode -> cards[0]

    # 全屏播放 A05：时长与播放文件名本地化，且零进度条/滑块。
    env.press_key(ENTER)
    env.drain(0.35)
    env.state_is("in_fullscreen_play", 1, "Entered A05 fullscreen player")
    full_dump = _kit.audit_geo_clean(env, "playback_fullscreen")
    vis_bars = [n for _, n, _, _, _ in _kit.walk_geo_nodes(full_dump)
                if not n.get("hidden") and n.get("cls") in ("bar", "slider")]
    env.check("A05 fullscreen has zero progress bars/sliders (Rule G4)", len(vis_bars) == 0, len(vis_bars))
    full_expected = {
        0: ("▶ 播放中 ·mock_01.mp4", "时长 01:08"),
        1: ("▶ Playing ·mock_01.mp4", "Duration 01:08"),
        2: ("▶ Воспр. ·mock_01.mp4", "Длит. 01:08"),
    }
    for lang_id, (playing, duration) in full_expected.items():
        _switch_language(env, lang_id)
        texts = _visible_texts(env)
        env.check("fullscreen filename localized lang=%d" % lang_id,
                  playing in texts, {"expected": playing, "texts": texts[-12:]})
        env.check("fullscreen duration localized lang=%d" % lang_id,
                  duration in texts, {"expected": duration, "texts": texts[-12:]})
    _switch_language(env, 0)
    env.press_key(UP)
    env.press_key(DOWN)
    # 确认键（真机短按 M）退出全屏播放器回到 5:4 网格。
    env.press_key(ENTER)
    handled = env.drain(0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent STOP_MEDIA_FILE_PLAY on ENTER", "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY" in msgs, msgs)
    env.state_is("in_fullscreen_play", 0, "Returned to 5:4 grid on ENTER")

    # 再次进入全屏并验证 ESC 与异步通知停止均能恢复焦点到 5:4 网格。
    env.press_key(ENTER)
    env.drain(0.35)
    env.state_is("in_fullscreen_play", 1, "Re-entered A05 fullscreen player")
    env.esc()
    handled = env.drain(0.35)
    msgs = [h["msg_name"] for h in handled]
    env.check("sent STOP_MEDIA_FILE_PLAY on ESC", "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY" in msgs, msgs)
    env.state_is("in_fullscreen_play", 0, "Returned to 5:4 grid on ESC")

    # 切删除模式 A16：从 card 0 按 UP 到达 btn_del_mode 并 ENTER，再 DOWN 回 card 0 触发 A06。
    env.press_key(UP)
    env.press_key(ENTER)
    env.state_is("pb_delete_mode", 1, "Switched to A16 delete mode")
    env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("active_modal", 11, "Opened A06 delete confirm modal")
    env.press_key(DOWN)  # confirm delete
    env.press_key(ENTER)
    handled = env.drain(0.4)
    msgs = [h["msg_name"] for h in handled]
    env.check("confirmed DEL_MEDIA_FILE", "MSG_4_REQ_RES_DEL_MEDIA_FILE" in msgs, msgs)

    env.esc()  # 退出回放回 L1
    env.esc()  # 退出 L1 回 Live
    env.state_is("page", 0, "Returned cleanly to LIVE")

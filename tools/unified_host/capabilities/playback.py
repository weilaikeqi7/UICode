"""Media library, capture, recording timer & playback capability plugin."""

from __future__ import annotations

import datetime
import time
from typing import Any

from .base import CapabilityPlugin, ctrl


def make_default_media_library():
    """Generate 28 mock media entries (12 mock_XX.mp4 matching mock_thumbs, plus vid/pic)."""
    items = []
    base_ts = int(datetime.datetime(2026, 11, 24, 10, 0, 0).timestamp())
    for i in range(1, 29):
        if i <= 12:
            name = "mock_%02d.mp4" % i
            mtype = 1
            dur = 68 + (i - 1) * 45
            ts = base_ts + (i - 1) * 3600
        elif i <= 22:
            name = "vid_20261124_%02d.mp4" % i
            mtype = 1
            dur = 120 + i * 10
            ts = base_ts + (i - 1) * 1800
        else:
            name = "pic_20261123_%02d.jpg" % (i - 22)
            mtype = 0
            dur = 0
            ts = int(datetime.datetime(2026, 11, 23, 15, i - 10, 0).timestamp())
        items.append({
            "type": mtype,
            "size": i * 1024 * 1024 + 512 * 1024,
            "duration": dur,
            "createTime": ts,
            "name": name,
        })
    return items


class PlaybackCapability(CapabilityPlugin):
    cap_id = "playback"
    title = "媒体录制与回放"
    tab_id = "tab_playback"
    tab_label = "媒体/回放"
    keywords = "拍照 录像 回放 删除 文件 列表 播放 playback record capture"
    handled_requests = (
        "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE",
        "MSG_4_REQ_RES_RECORD_MEDIA_FILE",
        "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST",
        "MSG_4_REQ_RES_DEL_MEDIA_FILE",
        "MSG_4_REQ_RES_PLAY_MEDIA_FILE",
        "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE",
        "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY",
        "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        self.twin.media_library = make_default_media_library()
        self.twin.playing_file = ""
        self.capture_sim = {"active": False, "end_ts": 0.0, "elapsed": 0.0}
        self.record_sim = {"active": False, "start_ts": 0.0, "last_sec": -1, "last_ts": 0.0}

    def start_capture_sim(self):
        now = time.monotonic()
        self.capture_sim.update({"active": True, "end_ts": now})
        self.twin.send_notify("UiNotificationCaptureStatus", {"action": 1})

    def start_record_sim(self):
        now = time.monotonic()
        self.record_sim.update({"active": True, "start_ts": now, "last_sec": 0, "last_ts": now})
        self.twin.send_notify("UiNotificationRecordStatus", {"countUpTime": 0})

    def stop_record_sim(self):
        self.record_sim["active"] = False
        self.record_sim["last_sec"] = -1
        self.twin.send_notify("UiNotificationRecordStatus", {"countUpTime": -1})

    def filter_media(self, q):
        """Filter media library using UI_MEDIA_YEAR_ALL (<=2024 means unfiltered) sentinel."""
        ftype = int(q.get("requestedFileType", -1))
        year = int(q.get("year", 2024))
        month = int(q.get("month", 0))
        day = int(q.get("day", 0))
        hour = int(q.get("hour", -1))
        minute = int(q.get("minute", -1))
        matched = []
        for it in self.twin.media_library:
            if ftype >= 0 and it["type"] != ftype:
                continue
            if year > 2024:
                dt = datetime.datetime.fromtimestamp(it["createTime"])
                if dt.year != year:
                    continue
                if month > 0:
                    if dt.month != month:
                        continue
                    if day > 0:
                        if dt.day != day:
                            continue
                        if hour >= 0:
                            if dt.hour != hour:
                                continue
                            if minute >= 0 and dt.minute != minute:
                                continue
            matched.append(it)
        return matched

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        st = self.twin.state
        if msg_name == "MSG_4_REQ_RES_CAPTURE_MEDIA_FILE":
            if self.twin.manifest_id == "bs7535":
                self.start_capture_sim()
            return "拍照开始"
        if msg_name == "MSG_4_REQ_RES_RECORD_MEDIA_FILE":
            if int(fields.get("recordSwitch", 1)) == 1:
                self.start_record_sim()
                return "录像开始"
            self.stop_record_sim()
            return "录像停止"
        if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
            st["last_pb_query"] = dict(fields)
            return "查询媒体列表 start=%s count=%s" % (fields.get("startIndex", 0), fields.get("requestCount", 12))
        if msg_name == "MSG_4_REQ_RES_PLAY_MEDIA_FILE":
            self.twin.playing_file = fields.get("fileName", "")
            return "播放媒体文件 %s" % self.twin.playing_file
        if msg_name == "MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE":
            direction = int(fields.get("direction", 1))
            names = [m["name"] for m in self.twin.media_library]
            if names:
                idx = names.index(self.twin.playing_file) if self.twin.playing_file in names else 0
                idx = (idx + 1) % len(names) if direction else (idx - 1) % len(names)
                self.twin.playing_file = names[idx]
            return "切换相邻媒体(%s) -> %s" % (direction, self.twin.playing_file or "--")
        if msg_name == "MSG_4_REQ_RES_DEL_MEDIA_FILE":
            fn = fields.get("fileName", "")
            if self.twin.result_code == 0:
                self.twin.media_library = [m for m in self.twin.media_library if m["name"] != fn]
            return "删除媒体 %s (剩余 %d 条)" % (fn, len(self.twin.media_library))
        if msg_name == "MSG_4_REQ_RES_STOP_MEDIA_FILE_PLAY":
            self.twin.playing_file = ""
            return "停止媒体播放"
        if msg_name == "MSG_4_REQ_RES_EXIT_PLAYBACK_MEDIA_LIST":
            return "退出回放列表"
        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        if msg_name == "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST":
            matched = self.filter_media(fields)
            start = max(0, int(fields.get("startIndex", 0)))
            default_cnt = 8 if self.twin.manifest_id == "bs7535" else 12
            count = max(0, min(12, int(fields.get("requestCount", default_cnt))))
            page_items = matched[start:start + count] if res == 0 else []
            mid, mtext = self.twin.link.encode_rsp_media_list(res_u8, len(matched), page_items)
            self.twin.send_raw_response(msg_name, mid, mtext, {
                "result": res_u8, "totalCount": len(matched), "fileCount": len(page_items),
                "names": [it["name"] for it in page_items],
            })
            return True
        if msg_name == "MSG_4_REQ_RES_RECORD_MEDIA_FILE":
            self.twin.send_response_struct(msg_name, "UiResponseRecordMediaFile", {
                "recordSwitch": int(fields.get("recordSwitch", 0)),
                "result": res_u8,
            })
            return True
        return False

    def tick(self, now: float) -> bool:
        changed = False
        if self.capture_sim["active"] and (now - self.capture_sim["end_ts"]) >= 0.8:
            self.capture_sim["active"] = False
            self.twin.send_notify("UiNotificationCaptureStatus", {"action": 0})
            changed = True
        if self.record_sim["active"]:
            elapsed = max(0, int(now - self.record_sim["start_ts"]))
            if elapsed > self.record_sim["last_sec"]:
                self.record_sim["last_sec"] = elapsed
                self.record_sim["last_ts"] = now
                self.twin.send_notify("UiNotificationRecordStatus", {"countUpTime": elapsed})
                changed = True
        return changed

    def ui_groups(self) -> list[dict[str, Any]]:
        kw = self.keywords
        return [
            {
                "id": "grp_record",
                "label": "录像状态与计时 (RecordStatus)",
                "description": "下发 MSG_4_NOTIFY_RECORD_STATUS：countUpTime >= 0 显示录像红点与计时，-1 停止录像并隐藏",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw + " 录像 计时 record",
                "controls": [
                    ctrl("record_sec", "spin", "录像秒数", default=83, min=-1, max=9999, step=1, keywords=kw),
                    ctrl("record_auto", "check", "自动每秒递增录像计时", default=False, keywords=kw),
                    ctrl("send_record_sec", "button", "按上方秒数推送录像计时", role="primary", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationRecordStatus",
                                  "values": {"countUpTime": {"control": "record_sec"}}}]),
                    ctrl("stop_record", "button", "停止录像 (countUpTime=-1)", role="preset", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationRecordStatus", "values": {"countUpTime": -1}}]),
                ],
            },
            {
                "id": "grp_capture",
                "label": "拍照状态指示 (CaptureStatus)",
                "description": "下发 MSG_4_NOTIFY_CAPTURE_STATUS：1 显示拍照提示图标，0 恢复空闲",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw + " 拍照 capture",
                "controls": [
                    ctrl("capture_start", "button", "拍照中 (action=1)", role="primary", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationCaptureStatus", "values": {"action": 1}}]),
                    ctrl("capture_end", "button", "拍照结束 (action=0)", keywords=kw,
                         action=[{"op": "notify", "struct": "UiNotificationCaptureStatus", "values": {"action": 0}}]),
                ],
            },
            {
                "id": "grp_playback",
                "label": "主机模拟媒体库 (28 条 · 回放数据源)",
                "description": "控制主机响应 GET_MEDIA_FILE_LIST 时的本地模拟文件列表（默认含 mock_01..12.mp4 对应缩略图）",
                "tab_id": self.tab_id,
                "tab_label": self.tab_label,
                "keywords": kw + " 回放 媒体库",
                "controls": [
                    ctrl("reset_media_lib", "button", "重置默认 28 条媒体库", role="primary", keywords=kw,
                         action=[{"op": "model", "method": "reset_media_library"}]),
                    ctrl("clear_media_lib", "button", "清空媒体库 (0 条 · 测空列表态)", keywords=kw,
                         action=[{"op": "model", "method": "clear_media_library"}]),
                ],
            },
        ]

#!/usr/bin/env python3
"""从现有 UI_IPC_DEFINE_* 宏生成 request_list.h，避免手抄 76 条出错。"""
import re
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
REQ = ROOT / "ui" / "ipc" / "requests"

# 分组顺序沿用现有文件，便于对照 review
GROUPS = [
    ("request_system_video_network.c", "系统、视频与网络"),
    ("request_video_peripheral_system.c", "视频、外设与系统操作"),
    ("request_queries_operations.c", "查询与带校验操作"),
    ("request_user_config.c", "用户配置"),
    ("request_media.c", "媒体文件"),
    ("request_reticle.c", "分划（reticle）"),
]

# 这些函数在 .c 里手写（带业务校验或字符串段），清单里登记为 CUSTOM
CUSTOM = {
    "GetMediaFileList": ("MSG_4_REQ_RES_GET_MEDIA_FILE_LIST", "UiRequestGetMediaFileList"),
    "PlayAdjacentMediaFile": ("MSG_4_REQ_RES_PLAY_ADJACENT_MEDIA_FILE", None),
    "DeleteMediaFile": ("MSG_4_REQ_RES_DEL_MEDIA_FILE", None),
    "PlayMediaFile": ("MSG_4_REQ_RES_PLAY_MEDIA_FILE", None),
    "CameraExposure": ("MSG_4_REQ_RES_CAMERA_EXPOSURE_ADJUST", "UiRequestAdjustCameraExposure"),
    "RecordMediaFile": ("MSG_4_REQ_RES_RECORD_MEDIA_FILE", "UiRequestRecordMediaFile"),
    "InfraredManualRemoveBadPixel": ("MSG_4_REQ_RES_INFRARED_MANUAL_REMOVE_BAD_PIXEL",
                                     "UiRequestInfraredManualRemoveBadPixel"),
    "InfraredSdNuc": ("MSG_4_REQ_RES_INFRARED_SD_NUC", "UiRequestInfraredSdNuc"),
}

macro_re = re.compile(
    r"^UI_IPC_DEFINE_(EMPTY_)?REQUEST\(\s*([A-Za-z0-9_]+)\s*,\s*([A-Za-z0-9_]+)\s*(?:,\s*([A-Za-z0-9_]+)\s*)?\)"
)

entries = []  # (group, kind, name, msgtype, payload)
for fname, group in GROUPS:
    for line in (REQ / fname).read_text(encoding="utf-8").splitlines():
        m = macro_re.match(line.strip())
        if not m:
            continue
        empty, name, msgtype, payload = m.groups()
        kind = "EMPTY" if empty else "FIXED"
        entries.append((group, kind, name, msgtype, payload))

# CUSTOM 项插回它们原本所在的组，保持协议分组可读
CUSTOM_GROUP = {
    "GetMediaFileList": "媒体文件",
    "PlayAdjacentMediaFile": "媒体文件",
    "DeleteMediaFile": "媒体文件",
    "PlayMediaFile": "媒体文件",
    "CameraExposure": "查询与带校验操作",
    "RecordMediaFile": "查询与带校验操作",
    "InfraredManualRemoveBadPixel": "查询与带校验操作",
    "InfraredSdNuc": "查询与带校验操作",
}
for name, (msgtype, payload) in CUSTOM.items():
    entries.append((CUSTOM_GROUP[name], "CUSTOM", name, msgtype, payload))

order = [g for _, g in GROUPS]
out = []
out.append("/*")
out.append(" * 请求协议总清单 —— X-Macro，本文件故意没有 include guard。")
out.append(" *")
out.append(" * 使用前先 #define 下面三个宏，再 #include 本文件，用完 #undef。")
out.append(" * 同一份清单生成：枚举、函数声明、函数定义、协议描述表，")
out.append(" * 因此「消息类型码」与「载荷大小」永远出自同一行，不可能写岔。")
out.append(" *")
out.append(" *   UI_REQ(name, msgType, PayloadType)   定长载荷")
out.append(" *   UI_REQ_EMPTY(name, msgType)          无载荷，只有 18 字节头")
out.append(" *   UI_REQ_CUSTOM(name, msgType, size)   带校验或字符串段，函数手写")
out.append(" *")
out.append(" * 新增一种请求：只在本文件加一行。声明、定义、描述表会自动跟上。")
out.append(" * CUSTOM 项的 size 用于协议描述表导出（载荷大小），运行期不强制。")
out.append(" */")
out.append("")

seen_names = set()
seen_types = {}
for group in order:
    out.append(f"/* ---- {group} ---- */")
    for g, kind, name, msgtype, payload in entries:
        if g != group:
            continue
        if name in seen_names:
            raise SystemExit(f"duplicate request name: {name}")
        seen_names.add(name)
        if msgtype in seen_types:
            raise SystemExit(f"duplicate message type: {msgtype} ({name} / {seen_types[msgtype]})")
        seen_types[msgtype] = name
        if kind == "EMPTY":
            out.append(f"UI_REQ_EMPTY({name}, {msgtype})")
        elif kind == "FIXED":
            out.append(f"UI_REQ({name}, {msgtype}, {payload})")
        else:
            size = f"sizeof({payload})" if payload else "0"
            out.append(f"UI_REQ_CUSTOM({name}, {msgtype}, {size})")
    out.append("")

target = REQ / "request_list.h"
target.write_text("\n".join(out).rstrip() + "\n", encoding="utf-8", newline="\n")
print(f"wrote {target}: {len(entries)} entries "
      f"({sum(1 for e in entries if e[1]=='FIXED')} fixed, "
      f"{sum(1 for e in entries if e[1]=='EMPTY')} empty, "
      f"{sum(1 for e in entries if e[1]=='CUSTOM')} custom)")

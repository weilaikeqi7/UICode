"""40 requests：验证 UI 出站请求均落在协议表内、dataLength 与结构体解码严格自洽。"""

import link
import wire_tables

NAME = "40 requests"
ARGS = []


def run(env):
    env.model.auto_reply = True
    env.notify("UiNotificationDeviceAbility", {
        "cameraVideoInputCount": 1, "infraredVideoInputCount": 1, "mcfVideoInputCount": 1,
        "mainDisplayCount": 1, "compassCount": 1, "gnssCount": 1, "panTiltCount": 1,
    })
    env.sim.drain_tx(settle=0.2)

    # 打开菜单 -> 进入图像模式 -> 调一次值 -> 返回 -> 退出菜单，触发多类请求并逐字段校验
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="open top")
    env.press_key(4, label="enter IMAGE_MODE")
    env.press_key(4, label="select day/night")
    env.press_key(1, label="toggle day/night")
    env.press_key(4, label="confirm day/night")
    env.press_key(0, label="up to return")
    env.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1}, label="close menu")

    frames = env.sim.drain_tx(settle=0.35)
    known = set(wire_tables.MSG.values())
    unknown = []
    bad_size = []
    decode_errs = []

    for msg_type, mtext in frames:
        if msg_type not in known:
            unknown.append(msg_type)
            continue
        decoded = link.decode_tx_request(msg_type, mtext)
        if not decoded.get("valid_len"):
            decode_errs.append("%s len=%d actual=%d" % (decoded["msg_name"], decoded["data_len"], len(mtext) - 4))
        expected = _expected_len(decoded["msg_name"])
        if expected is not None and len(mtext) != expected:
            bad_size.append("%s len %d != %d" % (decoded["msg_name"], len(mtext), expected))

    env.check("requests captured", len(frames) >= 2, len(frames))
    env.check("requests use known msg ids", not unknown, unknown[:4])
    env.check("request struct lengths (18B header)", not bad_size, bad_size[:4])
    env.check("request decode valid", not decode_errs, decode_errs[:4])


def _expected_len(msg_name):
    """请求帧长度：4B dataLength + 18B UiIpcMessageHeader + 定长载荷字节。"""
    for item in wire_tables.REQUESTS:
        if item.get("msg") != msg_name:
            continue
        if item.get("kind") == "VAR":
            return None
        payload = item.get("payload")
        if not payload:
            return 4 + link.IPC_HEADER_BYTES
        try:
            body = link.pack_struct(payload, {}, header=False, strict=False)
        except KeyError:
            return None
        return 4 + link.IPC_HEADER_BYTES + len(body)
    return None

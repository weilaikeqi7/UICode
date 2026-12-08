"""80 robust：桥接与校验器必须把畸形入站帧挡在 UI 之外。"""

NAME = "80 robust"

ARGS = []


def run(env):
    import link

    # 1) 线上不存在的消息号：validator 必须拒
    env.expect_reject(0x00010203, b"", label="unknown msg id")

    # 2) 帧头 concreteMsgType 与 msgType 不一致：validator 必须拒
    msg_type = link.find_msg("NOTIFY_DEVICE_INIT_CONFIG_INFO")
    body = link.ipc_frame(msg_type, b"")
    broken = bytearray(body)
    broken[5] = (msg_type + 1) & 0xFF        # 4B dataLength 之后的 concreteMsgType
    env.expect_reject(msg_type, bytes(broken[4:]), label="concrete msgType mismatch")

    # 3) 截断的 payload：结构性不足，validator 必须拒
    env.expect_reject(msg_type, b"", label="truncated payload")

    # 4) 正常帧仍然要进得去（反例不能把正常路径也堵死）
    env.notify("UiNotificationDeviceInitConfig", {"language": 0}, label="valid frame still accepted")

    errors = env.sim.errors()
    env.check("no [Error] logs", not errors, errors[:2])

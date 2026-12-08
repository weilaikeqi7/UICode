"""50 robust：ZK1756 桥接与校验器异常帧拦截测试。"""

NAME = "50 robust"
ARGS = []


def run(env):
    import link

    env.model.drain_and_handle(settle=0.15)
    base_err_idx = len(env.sim.errors())

    # 1) 未知消息号
    accepted, detail = env.sim.push_ipc(0x00010203, b"", ())
    env.check("unknown msg id rejected", not accepted, detail or "accepted(!)")

    # 2) concreteMsgType 错位
    msg_type = link.find_msg("NOTIFY_DEVICE_INIT_CONFIG_INFO")
    body = link.ipc_frame(msg_type, b"")
    broken = bytearray(body)
    broken[5] = (msg_type + 1) & 0xFF
    accepted, detail = env.sim.push_ipc(msg_type, bytes(broken[4:]), ())
    env.check("concrete msgType mismatch rejected", not accepted, detail or "accepted(!)")

    # 3) 截断载荷
    accepted, detail = env.sim.push_ipc(msg_type, b"", ())
    env.check("truncated payload rejected", not accepted, detail or "accepted(!)")

    # 4) 合法帧仍正常接收
    env.notify("UiNotificationDeviceInitConfig", {"language": 1}, label="valid frame still accepted")

    errors = env.sim.errors()[base_err_idx:]
    env.check("no [Error] logs", not errors, errors[:2])

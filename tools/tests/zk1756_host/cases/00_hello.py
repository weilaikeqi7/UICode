"""00 hello：zk1756 控制面握手、ping 回声、状态、几何与 640x480 实景抓帧。"""

NAME = "00 hello"
ARGS = []


def run(env):
    handled = env.model.drain_and_handle(settle=0.25)
    req_msgs = [h["msg_name"] for h in handled]
    env.check("startup sends GET_USER_COMMON_CONFIG",
              "MSG_4_REQ_RES_GET_USER_COMMON_CONFIG" in req_msgs, req_msgs)
    env.check("startup sends GET_USER_MEDIA_CONFIG",
              "MSG_4_REQ_RES_GET_USER_MEDIA_CONFIG" in req_msgs, req_msgs)
    env.check("startup config reqs valid", all(h["valid_len"] for h in handled), req_msgs)

    info = env.sim.hello()
    env.check("hello ok", info.get("ok") is True, info.get("role"))
    env.check("hello product", info.get("product") == "zk1756", info.get("product"))
    env.check("hello canvas", (info.get("canvas_w"), info.get("canvas_h")) == (1024, 768),
              "%sx%s" % (info.get("canvas_w"), info.get("canvas_h")))
    env.check("hello build_time", bool(info.get("build_time")) and info["build_time"] != "unknown",
              info.get("build_time"))
    env.check("hello frame", info.get("frame") is True, info.get("frame"))

    pong = env.sim.ping()
    env.check("ping reply", pong[:1] in (b"{",), pong[:60])

    state = env.state()
    for key in ("top_menu_open", "top_page", "in_playback_page", "pb_delete_confirm_open", "popup_depth"):
        env.check("state has %s" % key, key in state, sorted(state.keys()))

    env.geo("hello")

    ppm = env.sim.frame(640, 480)
    hdr = b"P6\n640 480\n255\n"
    env.check("frame ppm header", ppm.startswith(hdr), ppm[:32])
    env.check("frame ppm bytes", len(ppm) == len(hdr) + 640 * 480 * 3, len(ppm))
    pixels = ppm[len(hdr):]
    non_black = any(pixels[i] or pixels[i + 1] or pixels[i + 2] for i in range(0, len(pixels), 97))
    unique_samples = {pixels[i:i + 3] for i in range(0, len(pixels), 97)}
    env.check("frame ppm non-uniform", non_black and len(unique_samples) > 1, len(unique_samples))

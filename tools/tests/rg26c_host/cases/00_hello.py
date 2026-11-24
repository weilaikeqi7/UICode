"""00 hello：控制面握手、ping 回声、状态与几何自洽。"""

NAME = "00 hello"
ARGS = []


def run(env):
    info = env.sim.hello()
    env.check("hello ok", info.get("ok") is True, info.get("role"))
    env.check("hello product", info.get("product") == "rg26c", info.get("product"))
    env.check("hello canvas", (info.get("canvas_w"), info.get("canvas_h")) == (1024, 768),
              "%sx%s" % (info.get("canvas_w"), info.get("canvas_h")))
    env.check("hello build_time", bool(info.get("build_time")) and info["build_time"] != "unknown",
              info.get("build_time"))
    env.check("hello max_data_len", info.get("max_data_len") == 636, info.get("max_data_len"))
    env.check("hello msg_version", info.get("msg_version") == 0, info.get("msg_version"))

    pong = env.sim.ping()
    env.check("ping reply", pong[:1] in (b"{",), pong[:60])

    state = env.state()
    for key in ("menu_state", "top_menu_open", "focused", "hot_icons"):
        env.check("state has %s" % key, key in state, sorted(state.keys()))

    env.geo("hello")

"""00 hello：控制面握手、ping 回声、状态与几何自洽。"""

from pathlib import Path
from tempfile import TemporaryDirectory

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
    env.check("hello frame", info.get("frame") is True, info.get("frame"))

    pong = env.sim.ping()
    env.check("ping reply", pong[:1] in (b"{",), pong[:60])

    state = env.state()
    for key in ("menu_state", "top_menu_open", "focused", "hot_icons"):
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

    with TemporaryDirectory(prefix="uicode-lang-") as directory:
        path = Path(directory)
        for lang_id in (0, 7):
            (path / ("%d-pack.txt" % lang_id)).write_text(
                "[meta]\nlangId = %d\nlanguage = Test %d\nconfirm = OK\n" % (lang_id, lang_id),
                encoding="utf-8",
            )
        env.notify("UiNotificationDeviceInitConfig", {"language": 7})
        env.state_is("lang_id", 0, label="default language before custom pack arrives")
        accepted, detail = env.model.send_resource_paths(translate=path.as_posix())
        env.check("custom language directory accepted", accepted, detail)
        env.state_is("lang_pack_count", 2, label="custom language packs discovered")
        env.state_is("lang_id", 7, label="startup language applied when its pack arrives")

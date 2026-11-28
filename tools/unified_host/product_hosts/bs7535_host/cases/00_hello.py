"""00 hello：控制面握手、默认中文 (lang_id=0)、1280x1024 与 960x768 帧缓冲。"""

NAME = "00_hello"
ARGS = []


def run(env):
    info = env.sim.hello()
    env.check("hello ok", info.get("ok") is True, info)
    env.check("hello product bs7535", info.get("product") == "bs7535", info.get("product"))
    env.check("hello canvas 1280x1024", (info.get("canvas_w"), info.get("canvas_h")) == (1280, 1024),
              "%sx%s" % (info.get("canvas_w"), info.get("canvas_h")))
    env.state_is("lang_id", 0, "default_language_id == 0 (Chinese)")
    env.state_is("page", 0, "initial page == LIVE(0)")
    env.state_is("pb_page_rows", 8, "scheme 5A pb_page_rows == 8")
    env.state_is("lang_pack_count", 3, "loaded 3 lang packs (zh/en/ru)")

    ppm = env.sim.frame(960, 768)
    hdr = b"P6\n960 768\n255\n"
    env.check("frame 960x768 ppm", ppm.startswith(hdr) and len(ppm) == len(hdr) + 960 * 768 * 3, len(ppm))

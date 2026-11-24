"""60 geom：四语言 × 双画布形态(1024x768 全屏 & 960x720@1280x720 带边条) × 四页面几何审计与基线比对。

同时支持 --offline (--geo-dump) 离线运行与 TCP 在线运行。
"""

NAME = "60 geom"

VARIANTS = [
    {"suffix": "geom-l0-1024x768", "args": ["-l", "0", "-W", "1024", "-H", "768"]},
    {"suffix": "geom-l1-1024x768", "args": ["-l", "1", "-W", "1024", "-H", "768"]},
    {"suffix": "geom-l2-1024x768", "args": ["-l", "2", "-W", "1024", "-H", "768"]},
    {"suffix": "geom-l3-1024x768", "args": ["-l", "3", "-W", "1024", "-H", "768"]},
    {"suffix": "geom-l0-framed-960x720", "args": ["-l", "0", "-W", "960", "-H", "720", "-fb", "1280x720"]},
    {"suffix": "geom-l3-framed-960x720", "args": ["-l", "3", "-W", "960", "-H", "720", "-fb", "1280x720"]},
    {"suffix": "geom-selftest-1024x768", "args": ["-l", "0", "-W", "1024", "-H", "768", "-p", "1"]},
    {"suffix": "geom-pb-thumb-1024x768", "args": ["-l", "0", "-W", "1024", "-H", "768", "--mock"]},
    {"suffix": "geom-pb-table-framed", "args": ["-l", "0", "-W", "960", "-H", "720", "-fb", "1280x720", "--mock", "-v", "0"]},
]


def run(env, variant=None):
    dump = env.geo((variant or {}).get("suffix") or "geom", save_baseline=True)
    nodes = dump.get("nodes_used")
    env.check("geo has nodes", isinstance(nodes, int) and nodes > 40, nodes)
    roots = dump.get("roots") or []
    names = sorted(root.get("name") for root in roots)
    env.check("geo roots", names == ["screen", "sys", "top"], names)

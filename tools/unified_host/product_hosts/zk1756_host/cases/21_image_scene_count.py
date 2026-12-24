"""21 image scene count：红外参数回包 observeSceneCount 动态限制图像模式可选数量。"""

import link

NAME = "21 image scene count"
ARGS = []

UP = 0
DOWN = 1
ENTER = 4

IR_RSP = "MSG_4_REQ_RES_GET_VIDEO_INPUT_INFRARED_PARA"
IR_RSP_STRUCT = "UiResponseGetVideoInputInfraredParameters"
SCENE_REQ = "MSG_4_REQ_RES_INFRARED_SCENARIO_MODE_SWITCHING"

MODE_LABELS = {
    0: ("Soft", "柔和", "Мягкий"),
    1: ("Sharp", "锐利", "Резкий"),
    2: ("H",),
    3: ("R",),
}


def _visible_texts(dump):
    out = []

    def walk(nodes):
        for node in nodes:
            if not node.get("hidden"):
                if node.get("text"):
                    out.append(node["text"])
                walk(node.get("kids", []))

    for root in dump.get("roots", []):
        walk(root.get("nodes", []))
    return out


def _status_mode_pixels(env):
    screen = next(root for root in env.sim.geo()["roots"] if root["name"] == "screen")
    bar = screen["nodes"][0]
    modes = bar["kids"][0]["kids"][1]["kids"]
    env.check("HUD has polarity and image scene icons", len(modes) == 2, len(modes))
    ppm = env.sim.frame(1024, 768)
    header = b"P6\n1024 768\n255\n"
    env.check("HUD icon capture valid", ppm.startswith(header), ppm[:32])
    pixels = ppm[len(header):]
    crops = []
    for node in modes:
        rows = []
        for y in range(node["y"], node["y"] + node["h"]):
            start = (y * 1024 + node["x"]) * 3
            rows.append(pixels[start:start + node["w"] * 3])
        crops.append(b"".join(rows))
    return crops


def _send_ir_response(env, pseudo_count, scene_count, result=0, label=""):
    accepted, detail = env.model.send_response_struct(IR_RSP, IR_RSP_STRUCT, {
        "result": result,
        "pseudoColorCount": pseudo_count,
        "observeSceneCount": scene_count,
    })
    env.check(label or ("IR response accepted (pseudo=%d scene=%d result=%d)" % (
        pseudo_count, scene_count, result)), accepted, detail)
    return accepted


def _check_visible_mode(env, expected, label, polarity, mode_pixels):
    current = _status_mode_pixels(env)
    env.check(label + " preserves polarity icon", current[0] == polarity)
    scene = current[1]
    if expected in mode_pixels:
        env.check(label + " restores mode %d icon" % expected, scene == mode_pixels[expected])
    else:
        env.check(label + " shows distinct mode %d icon" % expected,
                  scene not in mode_pixels.values() and len(set(scene)) > 1,
                  "unique bytes %d" % len(set(scene)))
        mode_pixels[expected] = scene
    texts = _visible_texts(env.sim.geo())
    labels = MODE_LABELS[expected]
    env.check(label + " menu shows " + labels[0], any(t in labels for t in texts), texts[:24])


def _press_mode(env, key, expected, label, polarity, mode_pixels):
    env.press_key(key)
    handled = env.model.drain_and_handle(settle=0.2)
    requests = [h for h in handled if h["msg_name"] == SCENE_REQ]
    env.check(label + " sends mode %d" % expected,
              len(requests) == 1 and requests[0]["valid_len"]
              and requests[0]["fields"].get("mode") == expected,
              [(r.get("valid_len"), r.get("fields")) for r in requests])
    env.state_is("ir_scenario", expected, label=label + " state")
    _check_visible_mode(env, expected, label, polarity, mode_pixels)


def run(env):
    # 协议字节布局：18B 帧头 + result + pseudoColorCount + observeSceneCount = 21B。
    packed = link.pack_struct(IR_RSP_STRUCT, {
        "result": 0, "pseudoColorCount": 9, "observeSceneCount": 3,
    }, header=True, strict=True)
    decoded, _ = link.unpack_struct(IR_RSP_STRUCT, packed, has_header=True)
    env.check("IR response packs to 21 bytes", len(packed) == 21, len(packed))
    env.check("observeSceneCount is appended last byte", packed[18:] == bytes([0, 9, 3]),
              packed[18:].hex())
    env.check("IR response round-trips new field",
              decoded.get("pseudoColorCount") == 9 and decoded.get("observeSceneCount") == 3,
              decoded)

    env.model.auto_reply = True
    env.model.closed_loop = True
    env.model.result_code = 0
    # 主控回包先返回场景数量 2；启动阶段 UI 主动 GET，回包应被 21B 校验链接受。
    env.model.state["observe_scene_count"] = 2
    startup = env.model.drain_and_handle(settle=0.25)
    startup_names = [h["msg_name"] for h in startup]
    ir_gets = [h for h in startup if h["msg_name"] == IR_RSP]
    env.check("startup actively sends one infrared GET",
              len(ir_gets) == 1 and ir_gets[0]["valid_len"], startup_names)
    env.state_is("ir_scenario_count", 2, label="startup response applies scene count")
    env.state_is("pseudo_color_count", 9, label="startup response keeps pseudo count")

    # 打开 L1 菜单并定位到第 3 行（图像模式），进入行内编辑。
    env.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="open L1 menu")
    env.state_is("top_menu_open", 1, label="top menu opened")
    env.press_key(DOWN)
    env.press_key(DOWN)
    env.press_key(ENTER)
    env.state_is("ir_scenario", 0, label="image scene editing starts at Soft")
    soft = _status_mode_pixels(env)
    polarity = soft[0]
    mode_pixels = {0: soft[1]}
    initial_texts = _visible_texts(env.sim.geo())
    env.check("initial menu shows Soft",
              any(t in MODE_LABELS[0] for t in initial_texts), initial_texts[:24])

    # count=2：只在 0/1 间双向环形切换，永不发送 2/3。
    for index, (key, expected) in enumerate([
        (UP, 1), (UP, 0), (DOWN, 1), (DOWN, 0),
    ], start=1):
        _press_mode(env, key, expected, "count=2 step %d" % index, polarity, mode_pixels)

    # count=3：可选 0/1/2(H)，双向跨边界；不出现 R。
    _send_ir_response(env, 9, 3, label="scene count 3 response accepted")
    env.state_is("ir_scenario_count", 3, label="scene count updated to 3")
    env.state_is("ir_scenario", 0, label="current mode remains Soft for count 3")
    for index, (key, expected) in enumerate([
        (UP, 1), (UP, 2), (UP, 0), (DOWN, 2), (DOWN, 1), (DOWN, 0),
    ], start=1):
        _press_mode(env, key, expected, "count=3 step %d" % index, polarity, mode_pixels)

    # count=4：恢复 Soft/Sharp/H/R 四档，验证能到达 R 并绕回 Soft。
    _send_ir_response(env, 9, 4, label="scene count 4 response accepted")
    env.state_is("ir_scenario_count", 4, label="scene count updated to 4")
    _press_mode(env, DOWN, 3, "count=4 wrap to R", polarity, mode_pixels)
    _press_mode(env, UP, 0, "count=4 R wraps to Soft", polarity, mode_pixels)

    # 当前处于 R 时主控把数量收紧到 2：当前模式回退 Soft，菜单与底栏图标同步。
    _press_mode(env, DOWN, 3, "prepare R before shrink", polarity, mode_pixels)
    _send_ir_response(env, 9, 2, label="scene count shrink response accepted")
    env.state_is("ir_scenario_count", 2, label="scene count shrunk to 2")
    env.state_is("ir_scenario", 0, label="out-of-range current mode falls back to Soft")
    _check_visible_mode(env, 0, "after shrink", polarity, mode_pixels)

    # count=1：只有 Soft，上下键均保持 0。
    _send_ir_response(env, 9, 1, label="scene count 1 response accepted")
    env.state_is("ir_scenario_count", 1, label="scene count updated to 1")
    _press_mode(env, UP, 0, "count=1 UP stays Soft", polarity, mode_pixels)
    _press_mode(env, DOWN, 0, "count=1 DOWN stays Soft", polarity, mode_pixels)

    # 伪彩数量与观测场景数量互不干扰；失败结果和越界数量不改 UI 状态。
    _send_ir_response(env, 7, 2, label="independent counts response accepted")
    env.state_is("pseudo_color_count", 7, label="pseudo count updated to 7")
    env.state_is("ir_scenario_count", 2, label="scene count updated to 2")
    _send_ir_response(env, 3, 4, result=1, label="failed IR response accepted by IPC")
    env.state_is("pseudo_color_count", 7, label="failed response keeps pseudo count")
    env.state_is("ir_scenario_count", 2, label="failed response keeps scene count")
    _send_ir_response(env, 7, 0, label="zero scene count response")
    env.state_is("ir_scenario_count", 2, label="zero scene count ignored")
    _send_ir_response(env, 7, 5, label="over-max scene count response")
    env.state_is("ir_scenario_count", 2, label="over-max scene count ignored")
    _send_ir_response(env, 0, 3, label="valid scene with invalid pseudo response")
    env.state_is("pseudo_color_count", 7, label="zero pseudo count ignored")
    env.state_is("ir_scenario_count", 3, label="valid scene count still applies independently")
    _send_ir_response(env, 16, 4, label="over-max pseudo with valid scene response")
    env.state_is("pseudo_color_count", 7, label="over-max pseudo count ignored")
    env.state_is("ir_scenario_count", 4, label="scene count 4 applies independently")

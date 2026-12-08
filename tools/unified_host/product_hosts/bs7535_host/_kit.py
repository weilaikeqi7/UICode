"""bs7535_host —— BS7535 模拟器测试与遍历验收夹具。"""

import time

import geo
import host_model
import link


class BsEnv(object):
    def __init__(self, sim, model=None):
        self.sim = sim
        self.model = model if model is not None else host_model.BsHostControllerModel(sim=sim, stdout_log=False)
        if self.model.sim is None and sim is not None:
            self.model.attach(sim)
        self.checks = []

    def check(self, name, ok, detail=""):
        self.checks.append({"name": name, "ok": bool(ok), "detail": str(detail)[:350]})
        return bool(ok)

    def failures(self):
        return [c for c in self.checks if not c["ok"]]

    def notify(self, struct_name, values=None, msg_key=None, label=None):
        key = msg_key or host_model.NOTIFY_STRUCT_TO_MSG[struct_name]
        msg_type = link.find_msg(key, exact=True)
        ok, detail = self.sim.push_struct(struct_name, values or {}, msg_type=msg_type, strict=True)
        if ok:
            self.model.covered_notify.add(key)
        return self.check(label or struct_name, ok, detail or "ok")

    def push_strings(self, msg_key, strings, label=None):
        msg_type = link.find_msg(msg_key, exact=True)
        ok, detail = self.sim.push_ipc(msg_type, b"", strings)
        if ok:
            self.model.covered_notify.add(msg_key)
        return self.check(label or msg_key, ok, detail or "ok")

    def press_key(self, code, delay=0.064, label=None):
        ok = self.notify("UiNotificationKeyEventInfo", {
            "inMenu": 1, "keyCode": code, "keyEvent": 1,
        }, label=label or ("key %d" % code))
        half = max(0.032, float(delay) * 0.5)
        time.sleep(half)
        self.sim.ping()
        time.sleep(half)
        self.sim.ping()
        return ok

    def open_menu(self):
        ok = self.notify("UiNotificationMainMenuOperate", {"action": 1, "option": 0}, label="open_menu")
        time.sleep(0.05)
        self.sim.ping()
        return ok

    def esc(self):
        ok = self.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 0}, label="esc")
        time.sleep(0.07)
        self.sim.ping()
        return ok

    def force_close_menu(self):
        ok = self.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1}, label="force_close")
        time.sleep(0.05)
        self.sim.ping()
        return ok

    def state(self):
        return self.sim.state()

    def state_is(self, key, expected, label=None):
        st = self.state()
        return self.check(label or ("state %s==%r" % (key, expected)), st.get(key) == expected,
                          "actual=%r" % (st.get(key),))

    def geo(self):
        return self.sim.geo()

    def drain(self, settle=0.25):
        return self.model.drain_and_handle(settle=settle)


def walk_geo_nodes(dump):
    """Yield (root_name, node_dict, parent_dict, rw, rh) for every node in geo dump."""
    for root in dump.get("roots", []):
        rname = root.get("name", "screen")
        rw, rh = int(root.get("w", 1280)), int(root.get("h", 1024))
        rb = {"x": 0, "y": 0, "w": rw, "h": rh, "hidden": False}

        def rec(n, parent):
            yield (rname, n, parent, rw, rh)
            for k in n.get("kids", []):
                for item in rec(k, n):
                    yield item

        for top in root.get("nodes", []):
            for item in rec(top, rb):
                yield item


def ppm_pixel(ppm, x, y):
    """Return one RGB tuple from a binary P6 PPM, validating its header/size."""
    header, pixels = ppm.split(b"\n255\n", 1)
    lines = header.splitlines()
    if len(lines) != 2 or lines[0] != b"P6":
        raise ValueError("invalid P6 header")
    width, height = (int(value) for value in lines[1].split())
    if not (0 <= x < width and 0 <= y < height):
        raise ValueError("pixel outside PPM bounds")
    expected = width * height * 3
    if len(pixels) != expected:
        raise ValueError("P6 pixel payload length %d != %d" % (len(pixels), expected))
    offset = (y * width + x) * 3
    return tuple(pixels[offset:offset + 3])


def blend_rgb(foreground, background, opacity):
    """Expected LVGL-style straight-alpha RGB blend, rounded to nearest channel."""
    return tuple((fg * opacity + bg * (255 - opacity) + 127) // 255
                 for fg, bg in zip(foreground, background))


def audit_geo_clean(env, tag, allow_scroll_containers=True):
    dump = env.geo()
    audit = geo.audit_geometry(dump, canvas_w=1280, canvas_h=1024, fb_w=1280, fb_h=1024)
    errors = list(audit["errors"])
    if not allow_scroll_containers:
        errors.extend(audit["parent_overflow"])
    env.check("geo_clean:%s" % tag, len(errors) == 0, "; ".join(errors[:4]) or ("clean (%s)" % audit["screen_kind"]))
    return dump

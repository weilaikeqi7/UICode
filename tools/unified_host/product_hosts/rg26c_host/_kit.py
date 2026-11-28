"""用例共用夹具：断言记录、IPC 下发、主控闭环收发、几何审计与基线比对。"""

import json
import os
import time

import geo
import host_model
import link


class Env(object):
    def __init__(self, sim, product, baseline_dir, update_baseline=False,
                 canvas_w=1024, canvas_h=768, fb_w=1024, fb_h=768, model=None):
        self.sim = sim
        self.product = product
        self.baseline_dir = baseline_dir
        self.update_baseline = update_baseline
        self.canvas_w = int(canvas_w)
        self.canvas_h = int(canvas_h)
        self.fb_w = int(fb_w)
        self.fb_h = int(fb_h)
        self.model = model or host_model.HostControllerModel(sim=sim, stdout_log=False)
        self.checks = []
        self.notes = []

    # ---------------- 断言 ----------------
    def check(self, name, ok, detail=""):
        self.checks.append({"name": name, "ok": bool(ok), "detail": str(detail)[:400]})
        return bool(ok)

    def note(self, text):
        self.notes.append(text)

    def failures(self):
        return [c for c in self.checks if not c["ok"]]

    # ---------------- IPC 下发 ----------------
    def notify(self, struct_name, values=None, msg_key=None, label=None):
        """下发一条通知；优先走精确映射表，缺省时按结构体名推导。"""
        if struct_name in NO_WIRE_MESSAGE:
            self.note("skip %s: %s" % (struct_name, NO_WIRE_MESSAGE[struct_name]))
            return True
        if msg_key:
            msg_type = link.find_msg(msg_key)
        elif struct_name in host_model.NOTIFY_STRUCT_TO_MSG:
            msg_type = link.find_msg(host_model.NOTIFY_STRUCT_TO_MSG[struct_name], exact=True)
        else:
            msg_type = _guess_notify_msg(struct_name)
        try:
            accepted, detail = self.sim.push_struct(struct_name, values or {}, msg_type=msg_type, strict=True)
            if accepted and self.model is not None:
                self.model.covered_notify.add(link.msg_name_by_id(msg_type))
        except Exception as exc:
            return self.check(label or struct_name, False, "pack/push failed: %r" % (exc,))
        return self.check(label or struct_name, accepted, detail or "accepted")

    def press_key(self, code, in_menu=1, delay=0.064, label=None):
        """发送一次硬件按键事件并等待 LVGL 读周期消费 PRESSED -> RELEASED。"""
        ok = self.notify("UiNotificationKeyEventInfo", {
            "inMenu": in_menu, "keyCode": code, "keyEvent": 1,
        }, label=label or ("key %d" % code))
        half = max(0.032, float(delay) * 0.5)
        time.sleep(half)
        self.sim.ping()
        time.sleep(half)
        self.sim.ping()
        return ok

    def raw(self, msg_type, payload=b"", strings=(), label=None):
        try:
            accepted, detail = self.sim.push_ipc(msg_type, payload, strings)
        except TimeoutError as exc:
            return self.check(label or ("msg %d" % msg_type), False, "timeout: %s" % exc)
        return self.check(label or ("msg %d" % msg_type), accepted, detail or "accepted")

    def expect_reject(self, msg_type, payload=b"", label=None):
        """反例：必须被桥接的 validator 拒收。"""
        try:
            accepted, detail = self.sim.push_ipc(msg_type, payload, ())
        except TimeoutError as exc:
            return self.check(label or ("reject %d" % msg_type), False, "timeout: %s" % exc)
        return self.check(label or ("reject %d" % msg_type), not accepted, detail or "accepted(!)")

    # ---------------- 几何 ----------------
    def audit(self, tag, fail_on_warn=False):
        """抓一帧几何并执行四维位置/尺寸合理性审计 + layout_metrics 锚点核对。"""
        dump = self.sim.geo()
        res = geo.audit_geometry(dump, canvas_w=self.canvas_w, canvas_h=self.canvas_h,
                                 fb_w=self.fb_w, fb_h=self.fb_h)
        detail = "; ".join(res["errors"][:3]) or ("clean (%s, %d nodes, %d anchors, %d warns)" % (
            res["screen_kind"], res["stats"].get("nodes", 0), len(res["anchors"]), len(res["warnings"])))
        self.check("audit:%s" % tag, res["ok"] and (not fail_on_warn or not res["warnings"]), detail)
        return res

    def geo(self, tag, save_baseline=True):
        """抓一帧几何：跑审计 + 与基线零容差比对。返回 dump。"""
        dump = self.sim.geo()
        res = geo.audit_geometry(dump, canvas_w=self.canvas_w, canvas_h=self.canvas_h,
                                 fb_w=self.fb_w, fb_h=self.fb_h)
        self.check("geo:%s invariants" % tag, res["ok"],
                   "; ".join(res["errors"][:3]) or "clean (%d nodes, %d anchors)" % (
                       res["stats"].get("nodes", 0), len(res["anchors"])))
        path = os.path.join(self.baseline_dir, "%s-%s.json" % (self.product, tag))
        current = geo.baseline_list(dump)
        if self.update_baseline and save_baseline:
            _write_json(path, current)
            self.note("baseline updated: %s (%d nodes)" % (os.path.basename(path), len(current)))
            return dump
        if not save_baseline:
            return dump
        baseline = _read_json(path)
        if baseline is None:
            self.check("geo:%s baseline" % tag, False, "missing baseline %s (run with --update-baseline)" % path)
            return dump
        missing, extra, changed = geo.diff_against_baseline(dump, baseline)
        detail = ""
        if missing:
            detail += "missing %d: %s " % (len(missing), missing[:3])
        if extra:
            detail += "extra %d: %s " % (len(extra), extra[:3])
        if changed:
            detail += "changed %d: %s" % (len(changed), [c[0] for c in changed[:3]])
        self.check("geo:%s baseline" % tag, not (missing or extra or changed), detail or "identical")
        return dump

    # ---------------- 状态 ----------------
    def state(self):
        return self.sim.state()

    def state_is(self, key, value, label=None):
        state = self.state()
        return self.check(label or ("state %s==%r" % (key, value)), state.get(key) == value,
                          "actual %r" % (state.get(key),))


MSG_OVERRIDES = {
    "UiNotificationObserveMode": "MSG_4_NOTIFY_OBSERVE_MODE",
    "UiNotificationDialogBoxDisplay": "MSG_4_NOTIFY_DIALOG_BOX_DISP",
    "UiNotificationInfraredBadPixelCount": "MSG_4_NOTIFY_INFRARED_BAD_PIXEL_NUM",
    "UiNotificationInfraredPseudoColorMode": "MSG_4_NOTIFY_INFRARED_PSEUDO_COLOR_MODE",
}

NO_WIRE_MESSAGE = {}


def _guess_notify_msg(struct_name):
    if struct_name in MSG_OVERRIDES:
        return link.find_msg(MSG_OVERRIDES[struct_name], exact=True)
    stem = struct_name
    for prefix in ("UiNotification", "UiRequest", "UiResponse"):
        if stem.startswith(prefix):
            stem = stem[len(prefix):]
            break
    words = _split_camel(stem)
    for candidate in ("_".join(words), "_".join(words[:-1]) if len(words) > 1 else words[0]):
        if not candidate:
            continue
        try:
            return link.find_msg(candidate)
        except KeyError:
            continue
    raise KeyError("cannot map struct %s to a message id" % struct_name)


def _split_camel(text):
    out = []
    for ch in text:
        if ch.isupper() and out and not out[-1].endswith("_"):
            out.append("_" + ch.lower())
        else:
            out.append(ch.lower())
    return "".join(out).strip("_").split("_") if out else []


def _read_json(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return json.load(handle)
    except (IOError, OSError, ValueError):
        return None


def _write_json(path, data):
    directory = os.path.dirname(path)
    if directory and not os.path.isdir(directory):
        os.makedirs(directory)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=0, sort_keys=True)
        handle.write("\n")

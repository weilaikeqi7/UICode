"""ZK1756 测试用例共用夹具：断言、IPC 下发、闭环收发、几何审计与基线比对。"""

import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
_RG26C_HOST = os.path.abspath(os.path.join(HERE, "..", "rg26c_host"))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
if _RG26C_HOST not in sys.path:
    sys.path.append(_RG26C_HOST)

import geo          # noqa: E402
import host_model   # noqa: E402
import link         # noqa: E402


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
        self.model = model or host_model.ZkHostControllerModel(sim=sim, stdout_log=False)
        self.checks = []
        self.notes = []

    def check(self, name, ok, detail=""):
        self.checks.append({"name": name, "ok": bool(ok), "detail": str(detail)[:400]})
        return bool(ok)

    def note(self, text):
        self.notes.append(text)

    def failures(self):
        return [c for c in self.checks if not c["ok"]]

    def notify(self, struct_name, values=None, msg_key=None, label=None):
        if msg_key:
            msg_type = link.find_msg(msg_key)
        elif struct_name in host_model.NOTIFY_STRUCT_TO_MSG:
            msg_type = link.find_msg(host_model.NOTIFY_STRUCT_TO_MSG[struct_name], exact=True)
        else:
            msg_type = link.find_msg(struct_name)
        try:
            accepted, detail = self.sim.push_struct(struct_name, values or {}, msg_type=msg_type, strict=True)
            if accepted and self.model is not None:
                self.model.covered_notify.add(link.msg_name_by_id(msg_type))
        except Exception as exc:
            return self.check(label or struct_name, False, "pack/push failed: %r" % (exc,))
        return self.check(label or struct_name, accepted, detail or "accepted")

    def press_key(self, code, in_menu=1, delay=0.064, label=None):
        ok = self.notify("UiNotificationKeyEventInfo", {
            "inMenu": in_menu, "keyCode": code, "keyEvent": 1,
        }, label=label or ("key %d" % code))
        half = max(0.032, float(delay) * 0.5)
        time.sleep(half)
        self.sim.ping()
        time.sleep(half)
        self.sim.ping()
        return ok

    def press_esc(self, delay=0.064, label="esc"):
        ok = self.notify("UiNotificationMainMenuOperate", {"action": 0, "option": 0}, label=label)
        half = max(0.032, float(delay) * 0.5)
        time.sleep(half)
        self.sim.ping()
        time.sleep(half)
        self.sim.ping()
        return ok

    def audit(self, tag, fail_on_warn=False):
        dump = self.sim.geo()
        res = geo.audit_geometry(dump, canvas_w=self.canvas_w, canvas_h=self.canvas_h,
                                 fb_w=self.fb_w, fb_h=self.fb_h)
        detail = "; ".join(res["errors"][:3]) or ("clean (%s, %d nodes, %d anchors, %d warns)" % (
            res["screen_kind"], res["stats"].get("nodes", 0), len(res["anchors"]), len(res["warnings"])))
        self.check("audit:%s" % tag, res["ok"] and (not fail_on_warn or not res["warnings"]), detail)
        return res

    def geo(self, tag, save_baseline=True):
        dump = self.sim.geo()
        res = geo.audit_geometry(dump, canvas_w=self.canvas_w, canvas_h=self.canvas_h,
                                 fb_w=self.fb_w, fb_h=self.fb_h)
        self.check("geo:%s invariants" % tag, res["ok"],
                   "; ".join(res["errors"][:3]) or "clean (%d nodes, %d anchors)" % (
                       res["stats"].get("nodes", 0), len(res["anchors"])))
        path = os.path.join(self.baseline_dir, "%s-%s.json" % (self.product, tag))
        if save_baseline:
            if self.update_baseline or not os.path.isfile(path):
                os.makedirs(self.baseline_dir, exist_ok=True)
                with open(path, "w", encoding="utf-8") as fp:
                    json.dump(geo.baseline_list(dump), fp, indent=0, ensure_ascii=False)
                self.note("baseline written: %s" % path)
            else:
                with open(path, "r", encoding="utf-8") as fp:
                    expected = json.load(fp)
                missing, extra, changed = geo.diff_against_baseline(dump, expected)
                ok = not missing and not extra and not changed
                parts = []
                if missing:
                    parts.append("missing %d: %s" % (len(missing), missing[:3]))
                if extra:
                    parts.append("extra %d: %s" % (len(extra), extra[:3]))
                if changed:
                    parts.append("changed %d: %s" % (len(changed), [c[0] for c in changed[:3]]))
                self.check("geo:%s baseline" % tag, ok, "; ".join(parts) or "identical")
        return dump

    def state(self):
        return self.sim.state()

    def state_is(self, key, expected, label=None):
        actual = self.state().get(key)
        return self.check(label or ("%s=%r" % (key, expected)), actual == expected, "actual %r" % (actual,))

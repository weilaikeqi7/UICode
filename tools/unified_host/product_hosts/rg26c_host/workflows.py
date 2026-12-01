"""Tk-free RG26C walkthrough and offline checks shared by old/new frontends."""

from __future__ import annotations

import importlib
import os
import sys

import _kit
import geo
import host_model
import link


def run_auto(model, sim, emit=None, canvas=(1024, 768, 1024, 768)):
    emit = emit or (lambda *args, **kwargs: None)
    if sim is None:
        raise RuntimeError("simulator is not connected")
    cases_dir = os.path.dirname(os.path.abspath(__file__)) + "/cases"
    if cases_dir not in sys.path:
        sys.path.insert(0, cases_dir)
    sim.drain_tx(settle=0.05, timeout=0.5)
    model.auto_reply = True
    model.closed_loop = True
    model.result_code = 0
    model.send_notify("UiNotificationObserveMode", {"mainScreenMode": 2, "pipMode": 0})
    model.send_notify("UiNotificationMainMenuOperate", {"action": 0, "option": 1})
    model.send_notify("UiNotificationDialogBoxDisplay", {"dialogType": 0, "option": 1})
    # A launch with -p 1 stays on the self-test screen until it receives a
    # completed self-test result.  The walkthrough exercises the main OSD HUD,
    # so finish the startup self-test first and let its 1s auto-exit timer load
    # the main screen; otherwise a framed -p 1 launch makes every HUD check fail.
    model.send_notify("UiNotificationPeripheralSelfTestInfo", {
        "selfCheckState": 1, "selfItem": [1] * 7, "reserved": 0,
    })
    model.drain_and_handle(settle=1.25, timeout=2.0)
    cw, ch, fb_w, fb_h = canvas
    env = _kit.Env(sim, "rg26c", os.path.join(os.path.dirname(__file__), "baseline"), False,
                   canvas_w=cw, canvas_h=ch, fb_w=fb_w, fb_h=fb_h, model=model)
    modules = [importlib.import_module(name) for name in ("10_hud", "30_menu_rows", "50_playback", "80_robust")]
    for index, module in enumerate(modules, start=1):
        before = len(env.checks)
        emit("case_started", {"name": module.NAME, "index": index, "total": len(modules)})
        try:
            module.run(env)
        except Exception as exc:
            env.check("case raised", False, "%s: %s" % (type(exc).__name__, exc))
        case_checks = env.checks[before:]
        case_failures = [item for item in case_checks if not item["ok"]]
        emit("case_finished", {"name": module.NAME, "index": index, "total": len(modules),
                               "status": "FAIL" if case_failures else "PASS",
                               "checks": case_checks, "failures": case_failures})
    failures = env.failures()
    return {"status": "PASS" if not failures else "FAIL", "checks": env.checks,
            "failures": failures, "cases": [module.NAME for module in modules]}


def run_offline_selftest(emit=None):
    emit = emit or (lambda *args, **kwargs: None)
    checks = []
    total = len(host_model.RG26C_SUBSCRIBED_NOTIFICATIONS) + 3

    def check(name, ok, detail=""):
        checks.append({"name": name, "ok": bool(ok), "detail": str(detail)})
        emit("check_finished", {"name": name, "ok": bool(ok), "detail": str(detail),
                                "index": len(checks), "total": total})

    for msg_name, struct_name, _desc in host_model.RG26C_SUBSCRIBED_NOTIFICATIONS:
        try:
            msg_id = link.find_msg(msg_name, exact=True)
            if struct_name == "UiNotificationResourcePathInfo":
                mid, mtext = link.encode_notify_resource_paths("a", "b", "c", "d")
                ok = mid == msg_id and len(mtext) > 22
            else:
                body = link.pack_struct(struct_name, {}, header=True, strict=True)
                ok = len(body) >= link.IPC_HEADER_BYTES
            check("pack " + msg_name, ok)
        except Exception as exc:
            check("pack " + msg_name, False, exc)

    model = host_model.HostControllerModel(stdout_log=False)
    check("media library has 28 entries", len(model.media_library) == 28, len(model.media_library))
    check("pseudo color default in 0..7", 0 <= model.state.get("pseudo_color", 0) <= 7,
          model.state.get("pseudo_color"))

    synthetic = {
        "roots": [
            {"name": "screen", "x": 0, "y": 0, "w": 1024, "h": 768,
             "nodes": [{"p": "screen", "cls": "label", "x": 10, "y": 10, "w": 200, "h": 40,
                        "rx": 10, "ry": 10, "hidden": False, "text": "RG26C", "kids": []}]},
            {"name": "sys", "x": 0, "y": 0, "w": 1024, "h": 768, "nodes": []},
            {"name": "top", "x": 0, "y": 0, "w": 1024, "h": 768, "nodes": []},
        ],
        "nodes_used": 1,
    }
    try:
        audit = geo.audit_geometry(synthetic, canvas_w=1024, canvas_h=768,
                                   fb_w=1024, fb_h=768)
        check("synthetic geometry audit", audit["ok"], audit["errors"][:3])
    except Exception as exc:
        check("synthetic geometry audit", False, exc)

    failures = [item for item in checks if not item["ok"]]
    return {"status": "PASS" if not failures else "FAIL", "checks": checks, "failures": failures}

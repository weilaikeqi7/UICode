"""Tk-free ZK1756 walkthrough and offline checks shared by old/new frontends."""

from __future__ import annotations

import importlib
import os
import sys

import _kit
import geo
import host_model
import link


def run_auto(model, sim, emit=None):
    emit = emit or (lambda *args, **kwargs: None)
    if sim is None:
        raise RuntimeError("simulator is not connected")
    cases_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cases")
    if cases_dir not in sys.path:
        sys.path.insert(0, cases_dir)
    sim.drain_tx(settle=0.05, timeout=0.5)
    model.auto_reply = True
    model.closed_loop = True
    model.result_code = 0
    model.reset_reticle_profiles()
    model.send_reticle_overall()
    env = _kit.Env(sim, "zk1756", os.path.join(os.path.dirname(__file__), "baseline"), False,
                   canvas_w=1024, canvas_h=768, fb_w=1024, fb_h=768, model=model)
    modules = [importlib.import_module(name) for name in ("10_hud", "20_menu", "30_playback", "50_robust")]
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
    total = len(host_model.ZK1756_SUBSCRIBED_NOTIFICATIONS) + 4

    def check(name, ok, detail=""):
        checks.append({"name": name, "ok": bool(ok), "detail": str(detail)})
        emit("check_finished", {"name": name, "ok": bool(ok), "detail": str(detail),
                                "index": len(checks), "total": total})

    for msg_name, struct_name, _desc in host_model.ZK1756_SUBSCRIBED_NOTIFICATIONS:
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

    model = host_model.ZkHostControllerModel(stdout_log=False)
    model.auto_reply = False
    check("media library has 28 entries", len(model.media_library) == 28, len(model.media_library))
    check("reticle defaults 4/6/5", len(model.reticle["weapons"]) == 4
          and model.reticle["style_count"] == 6 and model.reticle["color_count"] == 5,
          model.reticle)

    mid = link.find_msg("MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG", exact=True)
    frame = link.ipc_frame(mid, link.pack_struct("UiRequestWeaponMarkConfigOperate",
                                                {"videoChannel": 0, "weaponIndex": 2, "opType": 1},
                                                header=False))
    model.handle_tx_frame(mid, frame)
    check("weapon select business state", model.reticle.get("cur_weapon") == 2,
          model.reticle.get("cur_weapon"))

    synthetic = {
        "roots": [
            {"name": "screen", "x": 0, "y": 0, "w": 1024, "h": 768,
             "nodes": [{"p": "screen", "cls": "label", "x": 10, "y": 10, "w": 200, "h": 40,
                        "rx": 10, "ry": 10, "hidden": False, "text": "ZK1756", "kids": []}]},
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

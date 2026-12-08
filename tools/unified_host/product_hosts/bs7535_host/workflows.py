"""Tk-free BS7535 walkthrough and offline checks shared by old/new frontends."""

from __future__ import annotations

import time

import _kit
import geo
import host_model
import link
import run


def run_auto(model, sim, emit=None):
    emit = emit or (lambda *args, **kwargs: None)
    if sim is None:
        raise RuntimeError("simulator is not connected")

    # The CLI regression starts every module with a fresh simulator and model.
    # Do the same here so state left by one module cannot change the next
    # module's expected initial state (for example LRF power or language).
    log_cb = getattr(model, "log_cb", None)
    stdout_log = getattr(model, "stdout_log", True)
    cases = run.load_cases()
    checks = []
    covered_notify = set()
    covered_requests = set()
    covered_responses = set()
    for index, module in enumerate(cases, start=1):
        before = len(checks)
        emit("case_started", {"name": module.NAME, "index": index, "total": len(cases)})
        try:
            sim.stop(graceful=True)
            sim.start_and_connect()
            model.__init__(sim=sim, log_cb=log_cb, stdout_log=stdout_log)
            model.auto_reply = True
            model.closed_loop = True
            model.result_code = 0
            env = _kit.BsEnv(sim, model=model)
            module.run(env)
            checks.extend(env.checks)
            covered_notify.update(model.covered_notify)
            covered_requests.update(model.covered_requests)
            covered_responses.update(model.covered_responses)
        except Exception as exc:
            checks.append({"name": "case raised", "ok": False,
                           "detail": "%s: %s" % (type(exc).__name__, exc)})
        case_checks = checks[before:]
        case_failures = [item for item in case_checks if not item["ok"]]
        emit("case_finished", {"name": module.NAME, "index": index, "total": len(cases),
                               "status": "FAIL" if case_failures else "PASS",
                               "checks": case_checks, "failures": case_failures})

    model.covered_notify = covered_notify
    model.covered_requests = covered_requests
    model.covered_responses = covered_responses
    failures = [item for item in checks if not item["ok"]]
    return {"status": "PASS" if not failures else "FAIL", "checks": checks,
            "failures": failures, "cases": [module.NAME for module in cases]}


def run_offline_selftest(emit=None):
    emit = emit or (lambda *args, **kwargs: None)
    checks = []
    total = len(host_model.BS7535_SUBSCRIBED_NOTIFICATIONS) + 4

    def check(name, ok, detail=""):
        checks.append({"name": name, "ok": bool(ok), "detail": str(detail)})
        emit("check_finished", {"name": name, "ok": bool(ok), "detail": str(detail),
                                "index": len(checks), "total": total})

    for msg_name, struct_name, _desc in host_model.BS7535_SUBSCRIBED_NOTIFICATIONS:
        try:
            msg_id = link.find_msg(msg_name, exact=True)
            if struct_name == "UiNotificationResourcePathInfo":
                mid, mtext = link.encode_notify_resource_paths("a", "b", "c", "d")
                ok = mid == msg_id and len(mtext) > 22
            elif struct_name == "UiNotificationReticleInfoUpdate":
                ok = msg_id > 0
            else:
                body = link.pack_struct(struct_name, {}, header=True, strict=True)
                ok = len(body) >= link.IPC_HEADER_BYTES
            check("pack " + msg_name, ok)
        except Exception as exc:
            check("pack " + msg_name, False, exc)

    model = host_model.BsHostControllerModel(stdout_log=False)
    model.auto_reply = False
    check("media library has 28 entries", len(model.media_library) == 28, len(model.media_library))
    check("reticle defaults 4/6/5", len(model.reticle["weapons"]) == 4
          and model.reticle["style_count"] == 6 and model.reticle["color_count"] == 5,
          model.reticle)

    mid = link.find_msg("MSG_4_REQ_RES_SET_USER_COMMON_CONFIG", exact=True)
    frame = link.ipc_frame(mid, link.pack_struct("UiRequestSetUserCommonConfig", {
        "saveFlag": 1, "showDateTime": 0, "standbyTimeout": 600, "shutdownTimeout": 900,
        "distanceUnit": 1, "batteryLevel": -1,
    }, header=False))
    model.handle_tx_frame(mid, frame)
    check("common config business state", model.state["standby_timeout"] == 600
          and model.state["shutdown_timeout"] == 900 and model.state["distance_unit"] == 1,
          model.state)

    synthetic = {
        "roots": [
            {"name": "screen", "x": 0, "y": 0, "w": 1280, "h": 1024,
             "nodes": [{"p": "screen", "cls": "label", "x": 10, "y": 10, "w": 200, "h": 40,
                        "rx": 10, "ry": 10, "hidden": False, "text": "BS7535", "kids": []}]},
            {"name": "sys", "x": 0, "y": 0, "w": 1280, "h": 1024, "nodes": []},
            {"name": "top", "x": 0, "y": 0, "w": 1280, "h": 1024, "nodes": []},
        ],
        "nodes_used": 1,
    }
    try:
        audit = geo.audit_geometry(synthetic, canvas_w=1280, canvas_h=1024,
                                   fb_w=1280, fb_h=1024)
        check("synthetic geometry audit", audit["ok"], audit["errors"][:3])
    except Exception as exc:
        check("synthetic geometry audit", False, exc)

    failures = [item for item in checks if not item["ok"]]
    return {"status": "PASS" if not failures else "FAIL", "checks": checks, "failures": failures}

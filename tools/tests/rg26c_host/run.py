"""rg26c 主控替身测试入口。

    python tools/tests/rg26c_host/run.py                 # 全量（需要能 bind 回环）
    python tools/tests/rg26c_host/run.py --filter menu      # 只跑名字含 menu 的用例
    python tools/tests/rg26c_host/run.py --offline       # 只跑几何（--geo-dump，无需 TCP）
    python tools/tests/rg26c_host/run.py --update-baseline
    python tools/tests/rg26c_host/run.py --list             # 列出用例
"""

import argparse
import importlib.util
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import _kit          # noqa: E402
import geo           # noqa: E402
import simproc       # noqa: E402

CASES_DIR = os.path.join(HERE, "cases")
BASELINE_DIR = os.path.join(HERE, "baseline")
DEFAULT_EXE = os.path.join("cmake-build", "sim", "rg26c", "Release", "bin",
                           "rg26cUiAarch64V01c01Glibc.exe")

GREEN = "PASS"
RED = "FAIL"
YELLOW = "SKIP"


def _parse_canvas_from_args(args_list):
    cw, ch = 1024, 768
    fb_w, fb_h = None, None
    i = 0
    while i < len(args_list):
        a = args_list[i]
        if a in ("-W", "--width") and i + 1 < len(args_list):
            cw = int(args_list[i + 1])
            i += 2
            continue
        if a in ("-H", "--height") and i + 1 < len(args_list):
            ch = int(args_list[i + 1])
            i += 2
            continue
        if a in ("-fb", "--fb") and i + 1 < len(args_list):
            parts = args_list[i + 1].lower().split("x")
            if len(parts) == 2:
                fb_w, fb_h = int(parts[0]), int(parts[1])
            i += 2
            continue
        i += 1
    return cw, ch, (fb_w or cw), (fb_h or ch)


def load_cases():
    out = []
    for name in sorted(os.listdir(CASES_DIR)):
        if not name.endswith(".py") or name.startswith("_"):
            continue
        path = os.path.join(CASES_DIR, name)
        spec = importlib.util.spec_from_file_location("case_" + name[:-3], path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        out.append(module)
    return out


def run_case(module, exe, variant, args_ns):
    label = module.NAME + ((" [" + variant["suffix"] + "]") if variant.get("suffix") else "")
    v_args = list(variant.get("args") or [])
    cw, ch, fb_w, fb_h = _parse_canvas_from_args(v_args)
    launch_args = ([] if ("-W" in v_args or "--width" in v_args) else ["-W", "1024", "-H", "768"])
    launch_args += ["--host-port", str(args_ns.port)] + v_args

    sim = simproc.SimProc(exe, launch_args, headless=not args_ns.show_window)
    env = _kit.Env(None, args_ns.product, BASELINE_DIR, args_ns.update_baseline,
                   canvas_w=cw, canvas_h=ch, fb_w=fb_w, fb_h=fb_h)
    try:
        sim.start_and_connect()
    except simproc.HostUnavailable as exc:
        sim.kill()
        return label, YELLOW, [], "cannot open loopback socket: %s" % str(exc).split(":")[0]
    except simproc.SimDied as exc:
        sim.kill()
        return label, RED, [{"name": "sim started", "ok": False, "detail": str(exc)[:400]}], ""
    env.sim = sim
    env.model.attach(sim)
    try:
        if len(getattr(module.run, "__code__").co_varnames) > 1 and "variant" in module.run.__code__.co_varnames[:2]:
            module.run(env, variant)
        else:
            module.run(env)
    except Exception as exc:
        env.check("case raised", False, "%s: %s" % (type(exc).__name__, exc))
    finally:
        sim.stop(graceful=True)
    return label, (GREEN if not env.failures() else RED), env.checks, ""


def run_offline(args_ns):
    """不连 TCP：直接用 --geo-dump 落盘再校验，覆盖 60_geom 的全部变体。"""
    module = None
    for case in load_cases():
        if case.NAME.startswith("60"):
            module = case
            break
    if module is None:
        print("no geometry case found")
        return 1

    tmpdir = os.path.join(HERE, "_geo_tmp")
    if os.path.isdir(tmpdir):
        shutil.rmtree(tmpdir, ignore_errors=True)
    os.makedirs(tmpdir)
    results = []
    sub_env = simproc._build_sim_env(headless=not args_ns.show_window)
    try:
        for variant in module.VARIANTS:
            v_args = list(variant["args"])
            cw, ch, fb_w, fb_h = _parse_canvas_from_args(v_args)
            dump_path = os.path.join(tmpdir, (variant["suffix"] or "geo") + ".json")
            base_args = [] if ("-W" in v_args or "--width" in v_args) else ["-W", "1024", "-H", "768"]
            cmd = [args_ns.exe] + base_args + ["--auto-exit", "--geo-dump", dump_path] + v_args
            proc = subprocess.run(cmd, env=sub_env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  universal_newlines=True, errors="replace", timeout=120)
            if not os.path.isfile(dump_path):
                results.append((variant["suffix"], RED, "no dump file (rc=%s)" % proc.returncode,
                                proc.stdout[-400:]))
                continue
            with open(dump_path, "r", encoding="utf-8") as handle:
                dump = json.load(handle)
            audit = geo.audit_geometry(dump, canvas_w=cw, canvas_h=ch, fb_w=fb_w, fb_h=fb_h)
            current = geo.baseline_list(dump)
            base_path = os.path.join(BASELINE_DIR, "%s-%s.json" % (args_ns.product, variant["suffix"]))
            if args_ns.update_baseline:
                _kit._write_json(base_path, current)
                status = GREEN if audit["ok"] else RED
                detail = "%d nodes, %d anchors (baseline updated)" % (len(current), len(audit["anchors"]))
                if not audit["ok"]:
                    detail = "; ".join(audit["errors"][:3])
                results.append((variant["suffix"], status, detail, ""))
                continue
            baseline = _kit._read_json(base_path)
            detail = "%d nodes, %d anchors, %d warns" % (len(current), len(audit["anchors"]), len(audit["warnings"]))
            status = GREEN
            if not audit["ok"]:
                status, detail = RED, "; ".join(audit["errors"][:3])
            elif baseline is None:
                status = YELLOW
                detail += " (no baseline)"
            else:
                missing, extra, changed = geo.diff_against_baseline(dump, baseline)
                if missing or extra or changed:
                    status = RED
                    detail = "missing %d extra %d changed %d" % (len(missing), len(extra), len(changed))
            results.append((variant["suffix"], status, detail, ""))
    finally:
        shutil.rmtree(tmpdir, ignore_errors=True)

    print("")
    for suffix, status, detail, extra in results:
        print("[%s] %s: %s" % (status, suffix, detail))
        if status == RED and extra:
            print("       " + extra.replace(chr(10), chr(10) + "       ")[-1200:])
    failed = [row for row in results if row[1] == RED]
    print("")
    print("offline geometry: %d variant(s), %d failed" % (len(results), len(failed)))
    return 1 if failed else 0


def main(argv):
    parser = argparse.ArgumentParser(description="rg26c host simulator test suite")
    parser.add_argument("--exe", default=DEFAULT_EXE)
    parser.add_argument("--product", default="rg26c")
    parser.add_argument("--port", type=int, default=29341)
    parser.add_argument("--filter", default="", help="only run cases whose name contains this substring")
    parser.add_argument("--update-baseline", action="store_true")
    parser.add_argument("--offline", action="store_true", help="geometry only, no TCP (uses --geo-dump)")
    parser.add_argument("--show-window", action="store_true", help="show SDL simulator window instead of dummy driver")
    parser.add_argument("--verbose", action="store_true")
    parser.add_argument("--list", action="store_true")
    args_ns = parser.parse_args(argv)

    cases = load_cases()
    if args_ns.list:
        for case in cases:
            print("%-14s %s" % (case.NAME, os.path.basename(case.__file__)))
        return 0

    if not os.path.isfile(args_ns.exe):
        print("missing simulator executable: %s" % args_ns.exe)
        return 2
    if args_ns.offline:
        return run_offline(args_ns)

    selected = [case for case in cases if args_ns.filter in case.NAME]
    if not selected:
        print("no cases matched filter %r" % args_ns.filter)
        return 2

    total = 0
    failed = 0
    skipped = 0
    for case in selected:
        variants = getattr(case, "VARIANTS", [{"suffix": "", "args": []}])
        for variant in variants:
            label, status, checks, extra = run_case(case, args_ns.exe, variant, args_ns)
            total += 1
            if status == RED:
                failed += 1
            elif status == YELLOW:
                skipped += 1
            print("[%s] %s%s" % (status, label, ("" if not extra else "  <- " + extra)))
            for check in checks:
                if not check["ok"] or args_ns.verbose:
                    print("       %s %s  %s" % ("ok  " if check["ok"] else "FAIL",
                                                check["name"], check["detail"]))
            if status == YELLOW:
                print("       loopback unavailable here; run this suite on a host that allows bind()")
                print("")
                print("summary: 0 passed, 0 failed, %d skipped (network blocked)" % total)
                return 0

    print("")
    print("summary: %d passed, %d failed, %d skipped" % (total - failed - skipped, failed, skipped))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

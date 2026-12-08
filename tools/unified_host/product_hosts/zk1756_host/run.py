"""zk1756 主控替身测试入口。

    python tools/unified_host/product_hosts/zk1756_host/run.py                 # 全量（TCP 端到端）
    python tools/unified_host/product_hosts/zk1756_host/run.py --filter menu   # 只跑名字含 menu 的用例
    python tools/unified_host/product_hosts/zk1756_host/run.py --update-baseline
    python tools/unified_host/product_hosts/zk1756_host/run.py --list          # 列出用例
"""

import argparse
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
_RG26C_HOST = os.path.abspath(os.path.join(HERE, "..", "rg26c_host"))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
if _RG26C_HOST not in sys.path:
    sys.path.append(_RG26C_HOST)

import _kit          # noqa: E402
import simproc       # noqa: E402

CASES_DIR = os.path.join(HERE, "cases")
BASELINE_DIR = os.path.join(HERE, "baseline")
DEFAULT_EXE = os.path.join("cmake-build", "sim", "zk1756", "Release", "bin",
                           "zk1756lcUiAarch64V01c01Glibc.exe")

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
        spec = importlib.util.spec_from_file_location("zk_case_" + name[:-3], path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        out.append(module)
    return out


def run_case(module, exe, variant, args_ns, sim_cwd=None, sim_extra_args=()):
    label = module.NAME + ((" [" + variant["suffix"] + "]") if variant.get("suffix") else "")
    v_args = list(variant.get("args") or [])
    cw, ch, fb_w, fb_h = _parse_canvas_from_args(v_args)
    launch_args = ([] if ("-W" in v_args or "--width" in v_args) else ["-W", "1024", "-H", "768"])
    launch_args += list(sim_extra_args) + ["--host-port", str(args_ns.port)] + v_args

    sim = simproc.SimProc(exe, launch_args, cwd=sim_cwd, headless=not args_ns.show_window)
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


def run_suite(cases=None, exe=DEFAULT_EXE, port=29351, product="zk1756", filter_name="",
              update_baseline=False, show_window=False, progress_cb=None,
              sim_cwd=None, sim_extra_args=(), headless=True):
    """Programmatic, Tk-free suite entry used by the unified Qt worker."""
    cases = load_cases() if cases is None else list(cases)
    selected = [case for case in cases if filter_name in case.NAME]
    args_ns = argparse.Namespace(
        product=product, port=int(port), update_baseline=bool(update_baseline),
        show_window=bool(show_window or not headless),
    )
    results = []
    units = [(case, variant) for case in selected
             for variant in getattr(case, "VARIANTS", [{"suffix": "", "args": []}])]
    for index, (case, variant) in enumerate(units, start=1):
        label = case.NAME + ((" [" + variant["suffix"] + "]") if variant.get("suffix") else "")
        if progress_cb:
            progress_cb({"type": "case_started", "name": label,
                         "index": index, "total": len(units)})
        label, status, checks, extra = run_case(case, exe, variant, args_ns,
                                               sim_cwd=sim_cwd,
                                               sim_extra_args=sim_extra_args)
        item = {"name": label, "status": status, "checks": checks, "error": extra}
        results.append(item)
        if progress_cb:
            progress_cb({"type": "case_finished", "index": index,
                         "total": len(units), **item})
    return results


def main(argv):
    parser = argparse.ArgumentParser(description="zk1756 host simulator test suite")
    parser.add_argument("--exe", default=DEFAULT_EXE)
    parser.add_argument("--product", default="zk1756")
    parser.add_argument("--port", type=int, default=29351)
    parser.add_argument("--filter", default="", help="only run cases whose name contains this substring")
    parser.add_argument("--update-baseline", action="store_true")
    parser.add_argument("--show-window", action="store_true")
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

    selected = [case for case in cases if args_ns.filter in case.NAME]
    if not selected:
        print("no cases matched filter %r" % args_ns.filter)
        return 2

    results = run_suite(
        cases=selected, exe=args_ns.exe, port=args_ns.port, product=args_ns.product,
        update_baseline=args_ns.update_baseline, show_window=args_ns.show_window,
    )
    total = len(results)
    failed = sum(1 for item in results if item["status"] == RED)
    skipped = sum(1 for item in results if item["status"] == YELLOW)
    for item in results:
        print("[%s] %s%s" % (item["status"], item["name"],
                              ("  <- " + item["error"]) if item["error"] else ""))
        for check in item["checks"]:
            if not check["ok"] or args_ns.verbose:
                print("       %s %s  %s" % ("ok  " if check["ok"] else "FAIL",
                                            check["name"], check["detail"]))
        if item["status"] == YELLOW:
            print("       loopback unavailable here; run this suite on a host that allows bind()")
            print("")
            print("summary: 0 passed, 0 failed, %d skipped (network blocked)" % total)
            return 0

    print("")
    print("summary: %d passed, %d failed, %d skipped" % (total - failed - skipped, failed, skipped))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

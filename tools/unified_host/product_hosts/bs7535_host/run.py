"""BS7535 主控替身自动化测试入口（无头 SDL2 dummy 驱动）。"""

import argparse
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
RG_HOST = os.path.abspath(os.path.join(HERE, "..", "rg26c_host"))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
if RG_HOST not in sys.path:
    sys.path.append(RG_HOST)

import _kit       # noqa: E402
import simproc    # noqa: E402

CASES_DIR = os.path.join(HERE, "cases")
DEFAULT_EXE = os.path.join("cmake-build", "sim", "bs7535", "Release", "bin",
                           "bs7535UiAarch64V01c01Glibc.exe")
# 模拟器资源相对路径（ui/products/bs7535/lang、mock_thumbs 等）须相对仓库根解析，
# 与 GUI/打包版一致；SimProc 默认 cwd 是 tools/，会让语言包/缩略图加载不到。
PROJECT_ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))


def _emit(text):
    """直接写 UTF-8 字节，避免 Windows GBK 控制台对 ▶ 等字符抛 UnicodeEncodeError。"""
    data = (text + "\n").encode("utf-8")
    stream = getattr(sys.stdout, "buffer", None)
    if stream is not None:
        stream.write(data)
        stream.flush()
    else:
        os.write(1, data)


def load_cases():
    out = []
    for name in sorted(os.listdir(CASES_DIR)):
        if not name.endswith(".py") or name.startswith("_"):
            continue
        path = os.path.join(CASES_DIR, name)
        spec = importlib.util.spec_from_file_location("bs_case_" + name[:-3], path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        out.append(module)
    return out


def run_suite(cases=None, exe=DEFAULT_EXE, port=29342, filter_name="", progress_cb=None,
              sim_cwd=None, sim_extra_args=(), headless=True):
    """Programmatic, Tk-free suite entry used by the unified Qt worker."""
    cases = load_cases() if cases is None else list(cases)
    selected = [(idx, mod) for idx, mod in enumerate(cases)
                if not filter_name or filter_name.lower() in mod.NAME.lower()]
    results = []

    for progress_index, (idx, mod) in enumerate(selected, start=1):
        case_port = int(port) + idx
        launch = ["-W", "1280", "-H", "1024", "-l", "0"]
        launch += list(sim_extra_args)
        launch += ["--host-port", str(case_port)]
        sim = simproc.SimProc(exe, launch, cwd=sim_cwd, headless=headless)
        result = {"name": mod.NAME, "port": case_port, "status": "FAIL", "checks": [], "error": ""}
        if progress_cb:
            progress_cb({"type": "case_started", "name": mod.NAME,
                         "index": progress_index, "total": len(selected), "port": case_port})
        try:
            sim.start_and_connect()
        except simproc.HostUnavailable as exc:
            sim.kill()
            result.update(status="SKIP", error=str(exc))
            results.append(result)
            if progress_cb:
                progress_cb({"type": "case_finished", "index": progress_index,
                             "total": len(selected), **result})
            continue
        except simproc.SimDied as exc:
            sim.kill()
            result.update(error=str(exc))
            results.append(result)
            if progress_cb:
                progress_cb({"type": "case_finished", "index": progress_index,
                             "total": len(selected), **result})
            continue

        env = _kit.BsEnv(sim)
        env.model.attach(sim)
        try:
            mod.run(env)
        except Exception as exc:
            env.check("case raised", False, "%s: %s" % (type(exc).__name__, exc))
        finally:
            sim.stop(graceful=True)

        fails = env.failures()
        result["checks"] = list(env.checks)
        result["status"] = "FAIL" if fails else "PASS"
        if fails:
            result["error"] = "; ".join("%s: %s" % (f["name"], f["detail"]) for f in fails[:10])
        results.append(result)
        if progress_cb:
            progress_cb({"type": "case_finished", "index": progress_index,
                         "total": len(selected), **result})
    return results


def main(argv):
    parser = argparse.ArgumentParser(description="bs7535 host simulator test suite")
    parser.add_argument("--exe", default=DEFAULT_EXE)
    parser.add_argument("--port", type=int, default=29342)
    parser.add_argument("--filter", default="")
    args_ns = parser.parse_args(argv)

    if not os.path.isfile(args_ns.exe):
        _emit("missing simulator executable: %s" % args_ns.exe)
        return 2

    results = run_suite(exe=args_ns.exe, port=args_ns.port, filter_name=args_ns.filter,
                        sim_cwd=PROJECT_ROOT)
    if not results:
        _emit("No cases matched filter %r" % args_ns.filter)
        return 2
    passed = sum(1 for item in results if item["status"] == "PASS")
    failed = sum(1 for item in results if item["status"] == "FAIL")
    skipped = sum(1 for item in results if item["status"] == "SKIP")
    for item in results:
        _emit("[%s] %s%s" % (item["status"], item["name"],
                             (" (%s)" % item["error"]) if item["error"] else ""))
        if item["status"] == "FAIL":
            for check in item["checks"]:
                if not check["ok"]:
                    _emit("   - %s: %s" % (check["name"], check["detail"]))
        elif item["status"] == "PASS":
            _emit("   %d/%d checks" % (len(item["checks"]), len(item["checks"])))
    _emit("Summary: %d PASS, %d FAIL, %d SKIP" % (passed, failed, skipped))
    return 1 if failed or not passed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

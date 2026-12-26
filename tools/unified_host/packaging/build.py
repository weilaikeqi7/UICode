"""Build the relocatable UnifiedBSHost Windows directory.

The PyInstaller bundle contains only the Qt front end.  Product host modules,
simulators, DLLs, assets and baselines are copied into the portable layout so
that each product remains isolated in its own worker process.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
import shutil
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

PACKAGE_ROOT = Path(__file__).resolve().parents[1]
PROJECT_ROOT = PACKAGE_ROOT.parents[1]
SPEC_FILE = Path(__file__).resolve().parent / "unified_host.spec"
PRODUCT_KEYS = ("bs7535", "rg26c", "zk1756")
SIMULATORS = {
    "bs7535": "bs7535UiAarch64V01c01Glibc.exe",
    "rg26c": "rg26cUiAarch64V01c01Glibc.exe",
    "zk1756": "zk1756lcUiAarch64V01c01Glibc.exe",
}
ASSET_DIRS = ("fonts", "images", "lang", "mock_thumbs")
OPTIONAL_ASSET_DIRS = ("images",)
# SDL2 dynamically loads SDL3 on this build, and SDL3 depends on iconv.
# They are not copied by CMake into Release/bin, so stage the matching MSYS2
# runtime explicitly instead of relying on the build machine's PATH.
RUNTIME_DLLS = ("SDL3.dll", "libiconv-2.dll")
IGNORE = shutil.ignore_patterns("__pycache__", "*.pyc", "*.pyo", ".pytest_cache")


def run(command: list[str], cwd: Path) -> None:
    print("+", " ".join(command), flush=True)
    subprocess.run(command, cwd=str(cwd), check=True)


def copy_tree(source: Path, target: Path) -> None:
    if not source.is_dir():
        raise FileNotFoundError("required directory not found: %s" % source)
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copytree(source, target, ignore=IGNORE, dirs_exist_ok=True)


def _file_hash(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def matching_runtime(sim_bin: Path) -> Path:
    """Find the runtime tree that matches the simulator's pthread DLL."""
    if all((sim_bin / name).is_file() for name in RUNTIME_DLLS):
        return sim_bin
    reference = sim_bin / "libwinpthread-1.dll"
    if not reference.is_file():
        raise FileNotFoundError("simulator runtime reference not found: %s" % reference)
    expected = _file_hash(reference)
    for entry in os.environ.get("PATH", "").split(os.pathsep):
        if not entry:
            continue
        candidate = Path(entry).expanduser()
        pthread = candidate / "libwinpthread-1.dll"
        if (pthread.is_file() and _file_hash(pthread) == expected
                and all((candidate / name).is_file() for name in RUNTIME_DLLS)):
            return candidate.resolve()
    raise RuntimeError(
        "matching simulator runtime not found; stage %s beside the simulator "
        "or put the matching MSYS2 ucrt64/bin on PATH" % ", ".join(RUNTIME_DLLS))


def validate_inputs() -> None:
    if importlib.util.find_spec("PyInstaller") is None:
        raise RuntimeError("PyInstaller is not installed; run pip install -r tools/unified_host/requirements.txt")
    if importlib.util.find_spec("PySide6") is None:
        raise RuntimeError("PySide6 is not installed; run pip install -r tools/unified_host/requirements.txt")
    for key in PRODUCT_KEYS:
        exe = PROJECT_ROOT / "cmake-build" / "sim" / key / "Release" / "bin" / SIMULATORS[key]
        if not exe.is_file():
            raise FileNotFoundError("simulator not found: %s (run tools/cmake_win_sim.ps1 first)" % exe)
        for name in ASSET_DIRS:
            path = PROJECT_ROOT / "ui" / "products" / key / name
            if not path.is_dir() and name not in OPTIONAL_ASSET_DIRS:
                raise FileNotFoundError("asset directory not found: %s" % path)
        host = PACKAGE_ROOT / "product_hosts" / (key + "_host")
        if not host.is_dir():
            raise FileNotFoundError("host sources not found: %s" % host)
        matching_runtime(exe.parent)


def _remove_readonly(func, path, exc):
    """Retry deletion of a read-only file copied into the Windows bundle."""
    if not isinstance(exc, PermissionError):
        raise exc
    mode = os.stat(path, follow_symlinks=False).st_mode
    if not stat.S_ISREG(mode) or mode & stat.S_IWRITE:
        raise exc
    os.chmod(path, mode | stat.S_IWRITE)
    func(path)


def replace_bundle(built: Path, output: Path, clean: bool) -> None:
    """Install a validated bundle and retain the old one if installation fails."""
    if not output.exists():
        built.rename(output)
        return
    if not clean or not output.is_dir():
        raise RuntimeError("cannot replace existing output: %s" % output)

    backup_root = Path(tempfile.mkdtemp(
        prefix=output.name + ".previous-", dir=str(output.parent)))
    backup = backup_root / output.name
    try:
        output.rename(backup)
    except OSError as exc:
        backup_root.rmdir()
        raise RuntimeError(
            "cannot move existing output: %s. Close UnifiedBSHost and its "
            "simulators, then retry. (%s)" % (output, exc)) from exc

    try:
        built.rename(output)
    except OSError:
        # The destination was renamed as a whole, so the old bundle is intact.
        try:
            backup.rename(output)
        except OSError as exc:
            raise RuntimeError(
                "cannot restore previous output; it is preserved at %s (%s)"
                % (backup, exc)) from exc
        backup_root.rmdir()
        raise

    print("Removing previous output:", backup, flush=True)
    try:
        shutil.rmtree(backup_root, onexc=_remove_readonly)
    except OSError as exc:
        print("Warning: new bundle installed, but previous output could not "
              "be fully removed: %s (%s)" % (backup_root, exc),
              file=sys.stderr, flush=True)


def build_bundle(output: Path, clean: bool) -> Path:
    output = output.resolve()
    if output.exists() and not clean:
        raise RuntimeError("output already exists: %s (pass --clean to replace it)" % output)
    if output.exists() and not output.is_dir():
        raise RuntimeError("output is not a directory: %s" % output)
    output.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="unified-host-build-", dir=str(output.parent)) as temp_name:
        temp = Path(temp_name)
        dist = temp / "dist"
        work = temp / "work"
        run([
            sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean",
            "--distpath", str(dist), "--workpath", str(work), str(SPEC_FILE),
        ], PROJECT_ROOT)
        built = dist / "UnifiedBSHost"
        if not (built / "UnifiedBSHost.exe").is_file():
            raise RuntimeError("PyInstaller did not produce UnifiedBSHost.exe")
        stage_resources(built)
        verify_layout(built)
        replace_bundle(built, output, clean)
    return output


def stage_resources(output: Path) -> None:
    internal = output / "_internal"
    products = internal / "unified_host" / "products"
    copy_tree(PACKAGE_ROOT / "products", products)

    vendor = internal / "vendor"
    for key in PRODUCT_KEYS:
        copy_tree(PACKAGE_ROOT / "product_hosts" / (key + "_host"), vendor / (key + "_host"))
    # All products reuse the RG26C link/simproc implementation.  Copying it
    # separately also covers BS7535 and ZK1756 without importing their peers.
    copy_tree(PACKAGE_ROOT / "product_hosts" / "rg26c_host", vendor / "rg26c_host")

    for key in PRODUCT_KEYS:
        sim_bin = PROJECT_ROOT / "cmake-build" / "sim" / key / "Release" / "bin"
        runtime = matching_runtime(sim_bin)
        target_bin = output / "simulators" / key / "bin"
        copy_tree(sim_bin, target_bin)
        for name in RUNTIME_DLLS:
            shutil.copy2(runtime / name, target_bin / name)
        asset_root = PROJECT_ROOT / "ui" / "products" / key
        for name in ASSET_DIRS:
            src_dir = asset_root / name
            dst_dir = output / "assets" / "ui" / "products" / key / name
            if src_dir.is_dir():
                copy_tree(src_dir, dst_dir)
            else:
                dst_dir.mkdir(parents=True, exist_ok=True)
        baseline = PACKAGE_ROOT / "product_hosts" / (key + "_host") / "baseline"
        if baseline.is_dir():
            copy_tree(baseline, output / "baselines" / key)

    config = {
        "version": 1,
        "products": {
            key: {
                "title": key.upper(),
                "simulator": "simulators/%s/bin/%s" % (key, SIMULATORS[key]),
                "assets": "assets/ui/products/%s" % key,
                "baselines": "baselines/%s" % key,
                "vendor": "_internal/vendor/%s_host" % key,
            }
            for key in PRODUCT_KEYS
        },
    }
    config_dir = output / "config"
    config_dir.mkdir(parents=True, exist_ok=True)
    (config_dir / "products.json").write_text(
        json.dumps(config, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    readme = output / "README.txt"
    readme.write_text(
        "UnifiedBSHost 三产品统一主机工具\n"
        "================================\n\n"
        "双击 UnifiedBSHost.exe 启动。\n"
        "在顶部选择 BS7535、RG26C 或 ZK1756。\n"
        "左侧为启动参数与遥控方向键，中间为实景/体检/控件树，\n"
        "右侧为产品控件分页，底部为协议日志与自动走查。\n"
        "方向键 = 遥控上/下，Enter = 确认，Esc = 返回/关闭菜单。\n\n"
        "命令行离线自检：\n"
        "  UnifiedBSHost.exe --selftest --all\n"
        "完整模拟器回归：\n"
        "  UnifiedBSHost.exe --suite --all\n\n"
        "模拟器依赖已放在 simulators\\<product>\\bin：SDL2.dll、SDL3.dll、\n"
        "libiconv-2.dll、libwinpthread-1.dll。无需安装 MSYS2。\n\n"
        "可写日志与报告默认位于 %%LOCALAPPDATA%%\\UnifiedBSHost。\n"
        "如该目录不可写，可设置 UNIFIED_BS_HOST_DATA 环境变量。\n",
        encoding="utf-8",
    )


def verify_layout(output: Path) -> None:
    required = [output / "UnifiedBSHost.exe", output / "_internal" / "unified_host" / "products"]
    for key in PRODUCT_KEYS:
        required.extend([
            output / "simulators" / key / "bin" / SIMULATORS[key],
            output / "simulators" / key / "bin" / "SDL2.dll",
            output / "simulators" / key / "bin" / "SDL3.dll",
            output / "simulators" / key / "bin" / "libiconv-2.dll",
            output / "simulators" / key / "bin" / "libwinpthread-1.dll",
            output / "assets" / "ui" / "products" / key / "fonts",
            output / "assets" / "ui" / "products" / key / "images",
            output / "assets" / "ui" / "products" / key / "lang",
            output / "assets" / "ui" / "products" / key / "mock_thumbs",
            output / "_internal" / "vendor" / (key + "_host") / "host_model.py",
        ])
    missing = [str(path) for path in required if not path.exists()]
    if missing:
        raise RuntimeError("portable layout is incomplete:\n  " + "\n  ".join(missing))


def directory_size(path: Path) -> int:
    total = 0
    for root, _dirs, files in os.walk(path):
        for name in files:
            total += (Path(root) / name).stat().st_size
    return total


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description="Build the UnifiedBSHost portable Windows directory")
    parser.add_argument("--output", type=Path, default=PROJECT_ROOT / "dist" / "UnifiedBSHost")
    parser.add_argument("--clean", action="store_true", help="replace an existing output directory")
    parser.add_argument("--skip-build", action="store_true", help="stage resources into an existing PyInstaller output")
    args = parser.parse_args(argv)

    validate_inputs()
    output = args.output.resolve()
    if args.skip_build:
        if not (output / "UnifiedBSHost.exe").is_file():
            raise RuntimeError("--skip-build requires an existing UnifiedBSHost.exe in --output")
        stage_resources(output)
        verify_layout(output)
    else:
        output = build_bundle(output, args.clean)
    print("Portable build ready: %s" % output)
    print("Size: %.1f MiB" % (directory_size(output) / (1024 * 1024)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

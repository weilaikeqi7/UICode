#!/usr/bin/env python3
"""
三产品模拟器 Headless 端到端回归测试 (tools/tests/sim_regression/run.py)：
自动驱动 zk1756、bs7535、rg26c 三个产品的 Windows 模拟器执行：
  1. IPC 合成报文全链路自检 (--ipc-selftest --auto-exit)：断言 0 条 [IPC][DROP]
  2. 菜单键盘导航与跨页/子菜单返回焦点不变量 (--ipc-menu --keys ... --auto-exit)
  3. 动态外设裁剪 (--no-gnss / --no-compass) 焦点不变量
  4. 双画布模式 (rg26c 1024x768 全屏 vs 960x720@1280x720 带边条)
  5. 回放页缩略图视图 (--mock) 与表格视图 (--mock --playview 0)
"""

import os
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
BIN_DIR = ROOT / "bin"

ZK_EXE = BIN_DIR / "zk1756" / "zk1756lcUiAarch64V01c01Glibc.exe"
BS_EXE = BIN_DIR / "bs7535" / "bs7535UiAarch64V01c01Glibc.exe"
RG_EXE = BIN_DIR / "rg26c" / "rg26cUiAarch64V01c01Glibc.exe"


def run_sim(exe: pathlib.Path, args: list[str], must_contain: list[str]) -> None:
    assert exe.is_file(), f"Simulator binary not found: {exe}"
    env = os.environ.copy()
    env["SDL_VIDEODRIVER"] = "dummy"
    env["SDL_RENDER_DRIVER"] = "software"
    if r"D:\msys64\ucrt64\bin" not in env.get("PATH", ""):
        env["PATH"] = r"D:\msys64\ucrt64\bin;" + env.get("PATH", "")

    cmd = [str(exe)] + args + ["--auto-exit"]
    proc = subprocess.run(
        cmd,
        cwd=str(ROOT),
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=30,
    )
    out = proc.stdout
    assert proc.returncode == 0, f"Command failed ({proc.returncode}): {' '.join(cmd)}\n{out}"
    assert "[IPC][DROP]" not in out, f"Unexpected [IPC][DROP] in output of {' '.join(cmd)}:\n{out}"
    for needle in must_contain:
        assert needle in out, f"Expected '{needle}' in output of {' '.join(cmd)}:\n{out}"


def main() -> int:
    # 1. ZK1756
    run_sim(ZK_EXE, ["--ipc-selftest"], ["product:ZK1756", "canvas:1024x768"])
    run_sim(
        ZK_EXE,
        ["--ipc-menu", "--keys", "0,0,0,0,0,0,0,0,1"],
        ["[SIM][INVARIANT] top_open:1 focused:1 top_idx:8 title:'Bluetooth'"],
    )
    run_sim(ZK_EXE, ["--mock"], ["count=24 ok=1", "pb_active:1"])
    run_sim(ZK_EXE, ["--mock", "--playview", "0"], ["count=22 ok=1", "pb_active:1"])
    print("[PASS] sim_regression (zk1756): IPC selftest, menu paging, thumbnail & table playback passed.")

    # 2. BS7535
    run_sim(BS_EXE, ["--ipc-selftest"], ["product:BS7535", "canvas:1280x1024"])
    run_sim(
        BS_EXE,
        ["--ipc-menu", "--keys", "0,0,0,0,0,0,0,0,1"],
        ["[SIM][INVARIANT] top_open:1 focused:1 top_idx:8 title:'Bluetooth'"],
    )
    run_sim(BS_EXE, ["--mock"], ["count=24 ok=1", "pb_active:1"])
    run_sim(BS_EXE, ["--mock", "--playview", "0"], ["count=22 ok=1", "pb_active:1"])
    print("[PASS] sim_regression (bs7535): IPC selftest, 1.25x menu paging, thumbnail & table playback passed.")

    # 3. RG26C
    run_sim(
        RG_EXE,
        ["--ipc-selftest"],
        ["product:RG26C", "thumbnail dir: /mnt/sdcard/DCIM/.thumbs"],
    )
    run_sim(
        RG_EXE,
        ["--ipc-menu", "--keys", "2,2,2,0,2,2,2,2,2,0"],
        ["[SIM][FOCUS] menu_state:0 focused:1 hot_icons:1 last_hot:4"],
    )
    run_sim(
        RG_EXE,
        ["--ipc-menu", "--no-gnss", "--keys", "2,2,0,2,2,2,2,2,0"],
        ["[SIM][FOCUS] menu_state:0 focused:1 hot_icons:1 last_hot:3"],
    )
    run_sim(
        RG_EXE,
        ["--ipc-menu", "--no-compass", "--keys", "2,2,0,2,2,2,2,2,2,2,0"],
        ["[SIM][FOCUS] menu_state:0 focused:1 hot_icons:1 last_hot:3"],
    )
    run_sim(
        RG_EXE,
        ["-W", "960", "-H", "720", "--fb", "1280x720", "--mock"],
        ["canvas:960x720 fb:1280x720 view:thumbnail", "pb_active:1"],
    )
    run_sim(
        RG_EXE,
        ["--mock", "--playview", "0"],
        ["canvas:1024x768 fb:1024x768 view:table", "pb_active:1"],
    )
    print("[PASS] sim_regression (rg26c): IPC selftest, 3-key menu ring, --no-gnss/--no-compass focus invariants, dual canvas & playback passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""
构建产物路径解析（tools/tests/build_paths.py），供 sim_regression / ui_kit 两套测试共用。

可执行文件名与静态库位置都由构建轨决定，历史上把绝对路径硬编码进测试脚本，
在产物目录收敛为 cmake-build/{sim,arm}/<product>/<BUILD_TYPE>/ 后全部失效。
本模块改为按“磁盘上实际存在”反查，并从 ui/products/<P>/product.mk 读取
PRODUCT_TARGET（构建元数据单一真源），不再维护第二份产品名与路径清单。

两条构建轨的落位差异：
  CMake 轨  cmake-build/sim/<product>/<BUILD_TYPE>/bin/<TARGET>[.exe]
            cmake-build/sim/<product>/<BUILD_TYPE>/{lvgl,freetype}/lib*.a
  Make 轨   make-build/sim/<product>/<BUILD_TYPE>/bin/<TARGET>[.exe]
            make-build/sim/<product>/<BUILD_TYPE>/lib/lib*.a

搜索优先级：CMake 轨（主轨，VSCode 任务与 tools/*_win_sim.ps1 均用它）先于 Make 轨；
同轨内 Release 先于 Debug。
"""

import os
import pathlib
import re

_BUILD_TYPE_ORDER = ("Release", "Debug")


def products(repo: pathlib.Path) -> list[str]:
    """列出 ui/products/ 下全部产品名（以 product.mk 存在为准，顺序稳定）。"""
    base = repo / "ui" / "products"
    return sorted(p.parent.name for p in base.glob("*/product.mk"))


def product_target(repo: pathlib.Path, product: str) -> str:
    """从产品 product.mk 取 PRODUCT_TARGET，即构建出的可执行文件名（不含后缀）。"""
    mk = repo / "ui" / "products" / product / "product.mk"
    if not mk.is_file():
        raise FileNotFoundError(f"missing product manifest: {mk}")
    for raw in mk.read_text(encoding="utf-8").splitlines():
        match = re.match(r"^PRODUCT_TARGET\s*=\s*(.+)$", raw.split("#", 1)[0].strip())
        if match:
            return match.group(1).strip()
    raise ValueError(f"{mk} declares no PRODUCT_TARGET")


def _build_roots(repo: pathlib.Path, product: str):
    """按优先级产出该产品实际存在的模拟器构建根目录（构建类型目录本身）。"""
    for track in ("cmake-build", "make-build"):
        base = repo / track / "sim" / product
        if not base.is_dir():
            continue
        present = {p.name: p for p in base.iterdir() if p.is_dir()}
        ordered = list(_BUILD_TYPE_ORDER) + sorted(set(present) - set(_BUILD_TYPE_ORDER))
        for build_type in ordered:
            if build_type in present:
                yield present[build_type]


def _exe_suffix() -> str:
    return ".exe" if os.name == "nt" else ""


def find_sim_exe(repo: pathlib.Path, product: str) -> pathlib.Path:
    """定位某产品已构建的模拟器可执行文件；未构建时报出可直接执行的补救命令。"""
    exe = product_target(repo, product) + _exe_suffix()
    for root in _build_roots(repo, product):
        candidate = root / "bin" / exe
        if candidate.is_file():
            return candidate
    raise FileNotFoundError(
        f"未找到 {product} 的模拟器可执行文件 {exe}。\n"
        f"请先构建：powershell -ExecutionPolicy Bypass -File "
        f"tools/cmake_win_sim.ps1 -Product {product} -NoRun"
    )


def find_prebuilt_libs(repo: pathlib.Path) -> tuple[pathlib.Path, pathlib.Path]:
    """取任意一对已构建的 lvgl / freetype 静态库（三产品共用同一份上游源码，取首个命中）。

    返回 (liblvgl.a, libfreetype.a)。
    """
    for product in products(repo):
        for root in _build_roots(repo, product):
            for pair in (
                (root / "lvgl" / "liblvgl.a", root / "freetype" / "libfreetype.a"),
                (root / "lib" / "liblvgl.a", root / "lib" / "libfreetype.a"),
            ):
                if all(p.is_file() for p in pair):
                    return pair
    raise FileNotFoundError(
        "未找到已构建的 lvgl/freetype 静态库。\n"
        "请先构建任一产品：powershell -ExecutionPolicy Bypass -File "
        "tools/cmake_win_sim.ps1 -Product zk1756 -NoRun"
    )

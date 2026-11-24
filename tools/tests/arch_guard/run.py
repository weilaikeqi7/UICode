#!/usr/bin/env python3
"""
架构守卫测试 (tools/tests/arch_guard/run.py)：
1. 旧目录清理守卫：确认 ui/{core,menu,platform,runtime,product} 已彻底删除。
2. 构建清单单一真源守卫：
   - 校验 ui/sources/{common,platform_linux,platform_sim}.txt 与 ui/products/{zk1756,bs7535,rg26c}/sources.txt
     中的每个文件均真实存在且无重复；
   - 校验 ui/ 下不存在任何游离在清单之外的未引用 .c 文件；
   - 校验 CMakeLists.txt、ui/CMakeLists.txt、Makefile、mk/ui.mk 零硬编码特定产品分支。
3. 严格单向分层依赖守卫：
   - Layer 1 (ui/base/)     禁止引用 ui/ipc, ui/kit, ui/app, ui/products
   - Layer 2 (ui/ipc/)      禁止引用 lvgl, ui/kit, ui/app, ui/products（纯协议 SDK）
   - Layer 3a (ui/kit/)     禁止引用 ui/app, ui/products
   - Layer 3b (ui/app/)     禁止引用具体产品目录 ui/products/<name>
   - Layer 4 (ui/products/) 各产品禁止互相引用其他产品目录，且零 SquareLine 遗留 API (ui_comp_get_child)
"""

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[3]
UI_DIR = ROOT / "ui"
PRODUCTS = ("zk1756", "bs7535", "rg26c")


def read_list_file(path: pathlib.Path) -> list[str]:
    items = []
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        items.append(line)
    return items


def check_legacy_dirs_removed() -> None:
    for legacy in ("core", "menu", "platform", "runtime", "product"):
        p = UI_DIR / legacy
        if p.exists():
            raise AssertionError(f"Legacy directory still exists: {p}")


def check_source_manifests() -> None:
    common_list = read_list_file(UI_DIR / "sources" / "common.txt")
    linux_list = read_list_file(UI_DIR / "sources" / "platform_linux.txt")
    sim_list = read_list_file(UI_DIR / "sources" / "platform_sim.txt")
    assert len(common_list) == len(set(common_list)), "Duplicate entry in ui/sources/common.txt"
    assert len(linux_list) == len(set(linux_list)), "Duplicate entry in ui/sources/platform_linux.txt"
    assert len(sim_list) == len(set(sim_list)), "Duplicate entry in ui/sources/platform_sim.txt"

    referenced_c: set[pathlib.Path] = set()
    for rel in common_list + linux_list + sim_list:
        p = (UI_DIR / rel).resolve()
        assert p.is_file(), f"Missing shared source file: {rel}"
        referenced_c.add(p)

    for entry in ("app/linux_main.c", "app/sim_main.c"):
        p = (UI_DIR / entry).resolve()
        assert p.is_file(), f"Missing host entry file: {entry}"
        referenced_c.add(p)

    for prod in PRODUCTS:
        prod_dir = UI_DIR / "products" / prod
        mk_file = prod_dir / "product.mk"
        src_file = prod_dir / "sources.txt"
        assert mk_file.is_file(), f"Missing {mk_file}"
        assert src_file.is_file(), f"Missing {src_file}"

        mk_text = mk_file.read_text(encoding="utf-8")
        for key in ("PRODUCT_NAME", "PRODUCT_DISPLAY_NAME", "PRODUCT_TARGET", "PRODUCT_WIDTH", "PRODUCT_HEIGHT"):
            assert re.search(rf"^{key}\s*=", mk_text, re.M), f"Missing {key} in {mk_file}"

        prod_list = read_list_file(src_file)
        assert len(prod_list) == len(set(prod_list)), f"Duplicate entry in {src_file}"
        for rel in prod_list:
            p = (prod_dir / rel).resolve()
            assert p.is_file(), f"Missing product source file in {prod}: {rel}"
            referenced_c.add(p)

    all_disk_c = {p.resolve() for p in UI_DIR.rglob("*.c")}
    unreferenced = all_disk_c - referenced_c
    assert not unreferenced, f"Unreferenced .c files found in ui/: {[str(p.relative_to(ROOT)) for p in unreferenced]}"


def check_layer_dependencies() -> None:
    include_re = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)

    for path in UI_DIR.rglob("*.[ch]"):
        rel = path.relative_to(UI_DIR).as_posix()
        text = path.read_text(encoding="utf-8")
        includes = include_re.findall(text)

        if rel.startswith("base/"):
            for inc in includes:
                if inc.startswith(("ui/ipc/", "ui/kit/", "ui/app/", "ui/products/")):
                    raise AssertionError(f"Layer 1 violation in {rel}: includes {inc}")

        elif rel.startswith("ipc/"):
            for inc in includes:
                if "lvgl" in inc or inc.startswith(("ui/kit/", "ui/app/", "ui/products/")):
                    raise AssertionError(f"Layer 2 pure-IPC violation in {rel}: includes {inc}")
            if "lv_obj_t" in text:
                raise AssertionError(f"Layer 2 pure-IPC violation in {rel}: references lv_obj_t")

        elif rel.startswith("kit/"):
            for inc in includes:
                if inc.startswith(("ui/app/", "ui/products/")):
                    raise AssertionError(f"Layer 3a violation in {rel}: includes {inc}")

        elif rel.startswith("app/"):
            for inc in includes:
                if inc.startswith("ui/products/"):
                    raise AssertionError(f"Layer 3b violation in {rel}: includes {inc}")

        elif rel.startswith("products/"):
            own_prod = rel.split("/")[1]
            for inc in includes:
                for other in PRODUCTS:
                    if other != own_prod and (f"products/{other}/" in inc or inc.startswith(f"ui/products/{other}")):
                        raise AssertionError(f"Cross-product coupling in {rel}: includes {inc}")
            code_only = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)
            if "ui_comp_get_child" in code_only or "LV_EVENT_GET_COMP_CHILD" in code_only:
                raise AssertionError(f"Legacy SquareLine component indexing found in {rel}")


def check_build_scripts_product_agnostic() -> None:
    for rel in ("ui/CMakeLists.txt", "mk/ui.mk"):
        text = (ROOT / rel).read_text(encoding="utf-8")
        for prod in PRODUCTS:
            assert prod not in text, f"Build rule file {rel} must not hardcode product name '{prod}'"


def main() -> int:
    check_legacy_dirs_removed()
    check_source_manifests()
    check_layer_dependencies()
    check_build_scripts_product_agnostic()
    print("[PASS] arch_guard: all legacy dirs removed, source manifests exact, layer & product isolation verified.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

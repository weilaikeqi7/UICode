#!/usr/bin/env python3
import os
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]

def find_prebuilt_libs() -> Path:
    for cand in [
        REPO / "cmake-build-win-zk1756-Release",
        REPO / "cmake-build-win-bs7535-Release",
        REPO / "cmake-build-win-rg26c-Release",
    ]:
        if (cand / "lvgl/liblvgl.a").exists() and (cand / "freetype/libfreetype.a").exists():
            return cand
    raise RuntimeError("No prebuilt lvgl/freetype libs found")

def main() -> int:
    cc = os.environ.get("CC", "gcc")
    build_dir = find_prebuilt_libs()
    sources = [
        REPO / "ui/base/log.c",
        REPO / "ui/base/image_path.c",
        REPO / "ui/base/keypad_indev.c",
        REPO / "ui/kit/font_loader.c",
        REPO / "ui/kit/i18n.c",
        REPO / "ui/kit/focus_mgr.c",
        REPO / "ui/kit/popup_stack.c",
        REPO / "ui/kit/clock_timer.c",
        REPO / "ui/kit/media_browser/media_paging.c",
        REPO / "ui/kit/media_browser/thumb_loader.c",
        REPO / "tools/tests/ui_kit/ui_kit_test.c",
    ]
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / ("ui_kit_test.exe" if os.name == "nt" else "ui_kit_test")
        cmd = [
            cc,
            "-std=gnu11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-DLV_CONF_INCLUDE_SIMPLE",
            f"-I{REPO}",
            f"-I{REPO / 'lvgl'}",
            f"-I{REPO / 'lvgl/include'}",
            f"-I{REPO / 'lvgl/src'}",
            f"-I{REPO / 'lvgl/src/libs/tjpgd'}",
            f"-I{REPO / 'freetype/include'}",
            *[str(s) for s in sources],
            str(build_dir / "lvgl/liblvgl.a"),
            str(build_dir / "freetype/libfreetype.a"),
            "-lpthread",
            "-lm",
        ]
        if os.name == "nt":
            cmd.extend(["-lSDL2", "-lwinmm", "-lws2_32", "-lgdi32"])
        cmd.extend(["-o", str(exe)])
        subprocess.run(cmd, check=True)
        zk_lang = (REPO / "ui/products/zk1756/lang").as_posix()
        rg_fonts = (REPO / "ui/products/rg26c/fonts").as_posix() + "/"
        mock_dir = (REPO / "ui/products/zk1756/mock_thumbs").as_posix()
        subprocess.run([str(exe), zk_lang, rg_fonts, mock_dir], check=True)
    return 0

if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
import os
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
# 静态库位置由 build_paths 按磁盘实际情况反查（CMake 轨分置于 lvgl/ 与 freetype/
# 子目录，Make 轨统一收在 lib/），不在本脚本内维护第二份构建目录清单。
sys.path.insert(0, str(REPO / "tools" / "tests"))
from build_paths import find_prebuilt_libs  # noqa: E402

def main() -> int:
    cc = os.environ.get("CC", "gcc")
    lvgl_lib, freetype_lib = find_prebuilt_libs(REPO)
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
            str(lvgl_lib),
            str(freetype_lib),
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

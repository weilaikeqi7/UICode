#!/bin/bash
# 检查真机构建（aarch64）里是否还残留构建机绝对路径的 UI_IMAGES_PATH。
# 期望输出：IMAGES_PATH 命中 0 次（真机应沿用 view/core/ui.h 的 "A:./assets/images/"）。
set -u
cd /home/gaotao/code/uicode || exit 1
B=cmake-build-release-hi3519dv500-rg26c/build.ninja

if [ ! -f "$B" ]; then
    echo "找不到 $B"
    exit 1
fi

echo "=== aarch64 构建里 IMAGES_PATH 命中次数 ==="
grep -c 'IMAGES_PATH' "$B" || true

echo "=== 若有命中，内容如下 ==="
grep -o 'UI_IMAGES_PATH=[^ ]*' "$B" | sort -u || true

echo "=== 模拟器构建对照（Windows 侧应仍为绝对路径）==="
grep -o 'UI_IMAGES_PATH=[^ ]*' /mnt/d/gt/BS7535/UiCode/cmake-build-debug-mingw-rg26c/build.ninja 2>/dev/null | sort -u || echo "(wsl 侧无法读取 Windows 构建目录，跳过)"

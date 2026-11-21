#!/usr/bin/env bash
# 播放列表删除后的分页算术回归测试。纯算术，不连 LVGL、不连消息队列。
set -u
cd "$(dirname "$0")/../../.."

TMP_ROOT="${TMPDIR:-/tmp}/playlist_delete_index_$$"
trap 'rm -rf "$TMP_ROOT"' EXIT
mkdir -p "$TMP_ROOT"

# 编译器：优先 $CC，其次 PATH 里的 gcc/cc，最后找 MSYS2 UCRT64 的固定位置。
if [ -z "${CC:-}" ]; then
    for c in gcc cc x86_64-w64-mingw32-gcc /d/msys64/ucrt64/bin/gcc /c/msys64/ucrt64/bin/gcc; do
        command -v "$c" >/dev/null 2>&1 && { CC="$c"; break; }
    done
fi
[ -n "${CC:-}" ] || { echo "找不到 C 编译器：装 mingw-w64-ucrt-x86_64-gcc，或用 CC=... 指定"; exit 1; }
# cc1.exe 要加载同目录下的 libmpc/libisl 等 DLL，把编译器目录放进 PATH，
# 否则只有 --version 能跑，真正编译时 cc1 以 0xC0000135（找不到 DLL）静默退出。
case "$CC" in */*) PATH="$(cd "$(dirname "$CC")" && pwd):$PATH"; export PATH;; esac

"$CC" -std=c11 -Wall -Wextra -Werror \
    -I. -Iui -Iui/core -Iui/product/rg26c/business/app \
    "tools/tests/playlist_delete_index/delete_index_test.c" \
    ui/product/rg26c/business/app/playlist_paging.c \
    -o "$TMP_ROOT/delete_index_test" || exit 1

"$TMP_ROOT/delete_index_test" || exit 1

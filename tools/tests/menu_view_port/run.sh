#!/usr/bin/env bash
# 菜单共享层端口回归：包装函数在 未注册 / 完整 / 部分 三种端口下的行为。
# 只编译 ui/menu/menu_view_port.c，用最小 lvgl / roe_types 桩，不连 LVGL、不连消息队列。
set -u
cd "$(dirname "$0")/../../.."

TMP_ROOT="${TMPDIR:-/tmp}/menu_view_port_$$"
trap 'rm -rf "$TMP_ROOT"' EXIT
mkdir -p "$TMP_ROOT/stub"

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

# 桩：只要 lv_obj_t 的 hidden 字段和 lv_obj_is_hidden 声明；布尔类型由 lvgl.h 带出，
# 与真实环境一致（真实 lvgl.h 也把 stdbool 拉进来）。
cat > "$TMP_ROOT/stub/lvgl.h" <<'EOF'
#ifndef LVGL_H_STUB
#define LVGL_H_STUB
#include <stdbool.h>
struct lv_obj_s {
    int hidden;
};
typedef struct lv_obj_s lv_obj_t;
bool lv_obj_is_hidden(lv_obj_t * obj);
#endif
EOF
cat > "$TMP_ROOT/stub/roe_types.h" <<'EOF'
#ifndef ROE_TYPES_H_STUB
#define ROE_TYPES_H_STUB
#include <stddef.h>
typedef unsigned char ROE_U8;
#endif
EOF

"$CC" -std=c11 -Wall -Wextra -Werror \
    -I"$TMP_ROOT/stub" -Iui/menu \
    "tools/tests/menu_view_port/menu_view_port_test.c" \
    ui/menu/menu_view_port.c \
    -o "$TMP_ROOT/menu_view_port_test" || exit 1

"$TMP_ROOT/menu_view_port_test" || exit 1

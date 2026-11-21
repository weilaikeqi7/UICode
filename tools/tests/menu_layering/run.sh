#!/usr/bin/env bash
# 共享菜单层分层守卫：ui/menu/ 下不许出现产品符号，产品目录不许再留已迁走的文件。
# 只读 grep，不编译。注释里的示例名会先被剔掉，只看真正的代码行。
set -u
cd "$(dirname "$0")/../../.."

fail=0
say() { printf '%s\n' "$*"; }
bad() { fail=1; printf 'FAIL %s\n' "$*"; }

TMP_ROOT="${TMPDIR:-/tmp}/menu_layering_$$"
trap 'rm -rf "$TMP_ROOT"' EXIT
mkdir -p "$TMP_ROOT"

SHARED_FILES=$(find ui/menu -name '*.c' -o -name '*.h' | sort)
[ -n "$SHARED_FILES" ] || { bad "ui/menu 下没有源文件"; exit 1; }

# 去掉行注释，再去掉整行的块注释/续行星号，只留代码。
strip_comments() {
    sed -e 's@//.*@@' "$1" | sed -e '/^[[:space:]]*\/\*/d' -e '/^[[:space:]]*\*/d' -e '/^[[:space:]]*\*\//d'
}

# 1. 不许碰产品 generated 头与产品控件符号。
PATTERN='#include[[:space:]]*"generated/|#include[[:space:]]*"business/|#include[[:space:]]*"ui_comp_|UI_COMP_|ui_rowbrightness|ui_rowcontrast|ui_rowsharpness|ui_rowswitch|ui_menu_page1_title|ui_menu_page2_title|ui_attitude_(roll|pitch|yaw) *[;)]|ui_status_bar|keypad_group|playback_bridge_enter|ui_app_set_title|UI_STATE_|lv_group_focus'
hits=""
for f in $SHARED_FILES; do
    n=$(basename "$f")
    out=$(strip_comments "$f" | grep -nE "$PATTERN" | sed "s@^@$n:@")
    [ -n "$out" ] && hits="$hits$out
"
done
if [ -n "$hits" ]; then
    bad "共享菜单层引用了产品符号（应走 menu_view_port）："
    printf '%s' "$hits" | sed 's/^/  /'
else
    say "shared symbols: ok"
fi

# 2. 每个共享 .c 都要 include 端口头，否则它多半又在直接摸产品控件。
for f in $(echo "$SHARED_FILES" | grep '\.c$'); do
    grep -qE '#include[[:space:]]*"(menu/)?menu_view_port\.h"' "$f" || bad "$f 没有 include menu_view_port.h"
done
say "port include: ok"

# 3. 视频域已迁走：产品目录不该再有 business/menu/video，清单也不该再列它。
for p in zk1756 bs7535; do
    [ -d "ui/product/$p/business/menu/video" ] && bad "ui/product/$p/business/menu/video 仍存在"
    grep -q 'business/menu/video/' ui/sources/menu.txt && bad "ui/sources/menu.txt 仍列 business/menu/video/"
done
say "video migrated: ok"

# 4. shared 清单一列一行，且列的文件都真在 ui/ 下。
while IFS= read -r line; do
    entry=$(printf '%s' "$line" | sed -e 's/[[:space:]]*#.*$//' -e 's/[[:space:]]*$//')
    [ -n "$entry" ] || continue
    [ -f "ui/$entry" ] || bad "ui/sources/menu_shared.txt 列了不存在的文件：ui/$entry"
done < ui/sources/menu_shared.txt
say "shared manifest: ok"

if [ "$fail" -ne 0 ]; then
    say "menu_layering: failed"
    exit 1
fi
say "menu_layering: ok"

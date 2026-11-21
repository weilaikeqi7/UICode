#!/usr/bin/env bash
# 构建清单一致性检查。清单只维护一份文本，Make 与 CMake 都读它；
# 本脚本保证：文件存在、没有重复登记、两个构建系统确实在读同一份清单、
# 谁都没有再抄一份路径表。
set -u
cd "$(dirname "$0")/../../.."

fail=0

check_list() {
    txt="$1"; shift
    n=0
    while IFS= read -r raw || [ -n "$raw" ]; do
        line="${raw%%#*}"
        line="$(printf %s "$line" | tr -d "[:space:]")"
        [ -z "$line" ] && continue
        # CMake 侧只认 ^[A-Za-z0-9_./-]+\.c$，对不上的条目会被静默丢掉。
        case "$line" in
            *.c) ;;
            *) echo "NOT_A_C_FILE $txt: $line"; fail=1 ;;
        esac
        if printf %s "$line" | grep -qvE "^[A-Za-z0-9_./-]+$"; then
            echo "BAD_CHARS $txt: $line（CMake 解析会丢弃）"; fail=1
        fi
        n=$((n + 1))
        for d in "$@"; do
            [ -f "$d/$line" ] || { echo "MISSING $d/$line  (清单 $txt)"; fail=1; }
        done
    done < "$txt"
    echo "$txt: $n 条"
}

check_list ui/sources/menu.txt ui/product/zk1756 ui/product/bs7535
check_list ui/product/rg26c/sources.txt ui/product/rg26c
check_list ui/sources/menu_shared.txt ui

dups() {
    grep -v "^[[:space:]]*#" "$1" | grep -v "^[[:space:]]*$" | sort | uniq -d
}
dup="$(dups ui/sources/menu.txt)"
[ -z "$dup" ] || { echo "DUPLICATE in ui/sources/menu.txt: $dup"; fail=1; }
dup="$(dups ui/product/rg26c/sources.txt)"
[ -z "$dup" ] || { echo "DUPLICATE in ui/product/rg26c/sources.txt: $dup"; fail=1; }
dup="$(dups ui/sources/menu_shared.txt)"
[ -z "$dup" ] || { echo "DUPLICATE in ui/sources/menu_shared.txt: $dup"; fail=1; }

grep -q "ui/sources/menu.txt" mk/ui.mk || { echo "mk/ui.mk 没有读 ui/sources/menu.txt"; fail=1; }
grep -q "ui/product/rg26c/sources.txt" mk/ui.mk || { echo "mk/ui.mk 没有读 rg26c/sources.txt"; fail=1; }
grep -q "sources/menu.txt" ui/CMakeLists.txt || { echo "ui/CMakeLists.txt 没有读 sources/menu.txt"; fail=1; }
grep -q "ui/sources/menu_shared.txt" mk/ui.mk || { echo "mk/ui.mk 没有读 ui/sources/menu_shared.txt"; fail=1; }
grep -q "sources/menu_shared.txt" ui/CMakeLists.txt || { echo "ui/CMakeLists.txt 没有读 sources/menu_shared.txt"; fail=1; }
grep -q "sources.txt" ui/product/rg26c/sources.cmake || { echo "rg26c/sources.cmake 没有读 sources.txt"; fail=1; }

# Make 侧不应再出现清单里的路径，出现即说明又抄回了一份路径表。
# 逐个路径比对，比按目录猜准：platform/font.c 这类产品文件也能抓到。
while IFS= read -r row || [ -n "$row" ]; do
    entry="${row%%#*}"
    entry="$(printf %s "$entry" | tr -d "[:space:]")"
    [ -z "$entry" ] && continue
    pat="$(printf %s "$entry" | sed "s/[.]/\\./g")"
    if grep -Eq "^[[:space:]]+$pat[[:space:]]*\\\\?$" mk/ui.mk; then
        echo "mk/ui.mk 又抄了一份：$entry"
        fail=1
    fi
done < <(cat ui/sources/menu.txt ui/product/rg26c/sources.txt)

if [ "$fail" -ne 0 ]; then
    echo "build_manifest: FAILED"
    exit 1
fi
echo "build_manifest: ok"
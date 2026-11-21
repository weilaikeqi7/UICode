#!/usr/bin/env bash
#
# 复制型共用文件守卫：ui/sources/mirror.txt 里列出的文件，
# ZK1756 与 BS7535 两侧必须逐字节一致。
#
# 背景：BS7535 的产品树是从 ZK1756 复制的，两个产品各有一份同名文件。
# 版式差异（1.25 倍的那几个像素值）已收进 menu_metrics.h，
# 因此文件本体应当完全相同；一旦有人只改一侧，这里就会报出来。
# 真要分道扬镳时，把该文件从 mirror.txt 移出即可，不要把清单改成"忽略差异"。
#
set -euo pipefail

cd "$(dirname "$0")/../../.."

list="ui/sources/mirror.txt"
[ -f "$list" ] || { echo "$list: missing" >&2; exit 1; }

fail=0
count=0
seen=" "
while IFS= read -r line || [ -n "$line" ]; do
    rel="$(printf '%s' "$line" | sed -e 's/\r$//' -e 's/#.*//' -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//')"
    [ -n "$rel" ] || continue

    case "$rel" in
        *.c|*.h) ;;
        *) echo "mirror.txt: '$rel': only .c/.h may be listed" >&2; fail=1; continue ;;
    esac
    case "$seen" in
        *" $rel "*) echo "mirror.txt: '$rel': duplicate entry" >&2; fail=1; continue ;;
    esac
    seen="$seen$rel "

    count=$((count + 1))
    a="ui/product/zk1756/$rel"
    b="ui/product/bs7535/$rel"
    for f in "$a" "$b"; do
        [ -f "$f" ] || { echo "missing: $f" >&2; fail=1; }
    done
    [ -f "$a" ] && [ -f "$b" ] || continue

    if ! cmp -s "$a" "$b"; then
        echo "drift: $rel" >&2
        diff -u "$a" "$b" | head -40 >&2 || true
        fail=1
    fi
done < "$list"

[ "$count" -gt 0 ] || { echo "mirror.txt: empty" >&2; exit 1; }

if [ "$fail" -ne 0 ]; then
    echo "product_mirror: FAILED" >&2
    exit 1
fi
echo "product_mirror: ok ($count files)"

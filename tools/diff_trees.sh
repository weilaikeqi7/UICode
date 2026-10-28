#!/bin/bash
# 对比 Windows 树 (/mnt/d) 与 WSL 树 (/home/gaotao) 的 rg26c 目录，找出差异文件。
set -u
A=/mnt/d/gt/BS7535/zk1756UiCode/ui/product/rg26c
B=/home/gaotao/code/bs7535/ui/product/rg26c

echo "=== 仅 Windows 有的文件 ==="
( cd "$A" && find . -type f | sort ) > /tmp/a.list
( cd "$B" && find . -type f | sort ) > /tmp/b.list
comm -23 /tmp/a.list /tmp/b.list

echo
echo "=== 仅 WSL 有的文件 ==="
comm -13 /tmp/a.list /tmp/b.list

echo
echo "=== 内容不同的文件 ==="
while IFS= read -r f; do
    if ! cmp -s "$A/$f" "$B/$f"; then
        printf '  %-55s D=%-7s W=%-7s\n' "$f" "$(stat -c%s "$A/$f")" "$(stat -c%s "$B/$f")"
    fi
done < <(comm -12 /tmp/a.list /tmp/b.list)

echo
echo "=== 汇总 ==="
printf 'Windows: %s 个文件\n' "$(wc -l < /tmp/a.list)"
printf 'WSL    : %s 个文件\n' "$(wc -l < /tmp/b.list)"

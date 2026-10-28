#!/bin/bash
# 核对 sources.cmake 里的每个 .c 是否都有对应的 .o（且是最近生成的）。
# 注意：仓库文件是 CRLF，读取前必须先 tr -d '\r'，否则 grep 的 $ 锚点匹配不上。
set -u
cd /home/gaotao/code/bs7535 || exit 1
B=cmake-build-release-hi3519dv500-rg26c/ui/CMakeFiles/ui_app.dir/product/rg26c

mapfile -t SRCS < <(tr -d '\r' < ui/product/rg26c/sources.cmake \
    | grep -oE '^[[:space:]]*\$\{PRODUCT_DIR\}/[^ ]*\.c$' \
    | grep -oE '\$\{PRODUCT_DIR\}/[^ ]*\.c$')

echo "=== sources.cmake 里列出的 .c 数量 ==="
echo "${#SRCS[@]}"

echo
echo "=== 实际存在的 obj 数量 ==="
find "$B" -name '*.o' | wc -l

echo
echo "=== 最近 20 分钟内重编的 obj 数量 ==="
find "$B" -name '*.o' -newermt '-20 minutes' | wc -l

echo
echo "=== 缺少 obj 的源文件（空 = 全都有）==="
missing=0
for src in "${SRCS[@]}"; do
    rel=${src#\$\{PRODUCT_DIR\}/}
    obj="$B/$rel.o"          # CMake 产物名是 xxx.c.o，不是 xxx.o
    if [ ! -f "$obj" ]; then
        echo "  MISSING: $rel"
        missing=$((missing + 1))
    fi
done
echo "  缺失总数: $missing"

echo
echo "=== obj 多于源文件的情况（旧路径残留）==="
find "$B" -name '*.o' | sed "s|$B/||" | sed 's|/[^/]*\.o$||' | sort | uniq -c | sort -rn

#!/bin/bash
# 交叉编译检查：对 zk1756 / bs7535 / rg26c 三个产品各做一次干净配置 + 构建。
set -u
cd /home/gaotao/code/uicode || exit 1
CC=/opt/linux/x86-arm/aarch64-v01c01-linux-gnu-gcc/bin/aarch64-v01c01-linux-gnu-gcc
for p in "$@"; do
  dir=/tmp/cross-$p
  rm -rf "$dir"
  cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$CC" -DPRODUCT="$p" -S . -B "$dir" >/tmp/cfg-$p.log 2>&1
  ninja -C "$dir" >/tmp/build-$p.log 2>&1
  rc=$?
  echo "=== $p rc=$rc ==="
  grep -E 'error:|undefined reference' /tmp/build-$p.log | sort -u | head -5
  ls -l "$dir/bin/$p" 2>/dev/null | awk '{print $5, $9}'
done

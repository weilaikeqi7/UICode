#!/bin/bash
# 把交叉编译的 aarch64 产物拷回 Windows 侧的 bin/<product>/ 目录。
set -u
src=/home/gaotao/code/bs7535/bin
dst=/mnt/d/gt/BS7535/zk1756UiCode/bin
for p in zk1756 bs7535 rg26c; do
  f=$(find "$src/$p" -maxdepth 1 -type f -name '*V01c01Glibc' 2>/dev/null | head -1)
  if [ -n "$f" ]; then
    cp -f "$f" "$dst/$p/" && echo "copied $p -> $(basename "$f")"
  else
    echo "missing $p binary"
  fi
done

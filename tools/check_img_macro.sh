#!/bin/bash
# 检查资源路径是否「只有一处默认定义」。
#
# 现在 IMAGES_PATH 统一定义在 ui/platform/image_path.h（默认 A:./assets/images/），
# CMake 不再按产品/平台下发 UI_IMAGES_PATH；模拟器改由 app_args.images_path 在
# 启动时覆盖成产品目录（UI_SIMULATOR_IMAGE_PATH），真机不传参就是相对路径。
# 期望：UI_IMAGES_PATH 在 aarch64 与模拟器的 build.ninja 里都命中 0 次；
#       UI_SIMULATOR_*_PATH 只出现在模拟器构建里。
set -u
cd /home/gaotao/code/uicode || exit 1
B=cmake-build-release-hi3519dv500-rg26c/build.ninja
SIM=/mnt/d/gt/BS7535/07_工程代码/UiCode/cmake-build-debug-mingw-rg26c/build.ninja

if [ ! -f "$B" ]; then
    echo "找不到 $B"
    exit 1
fi

rc=0

echo "=== aarch64 构建里 UI_IMAGES_PATH 命中次数（期望 0）==="
n=$(grep -c 'UI_IMAGES_PATH' "$B" || true)
echo "$n"
[ "$n" -eq 0 ] || rc=1
grep -o 'UI_IMAGES_PATH=[^ ]*' "$B" | sort -u || true

echo
echo "=== aarch64 构建里 UI_SIMULATOR_*_PATH 命中次数（期望 0）==="
n=$(grep -cE 'UI_SIMULATOR_(FONT|IMAGE)_PATH' "$B" || true)
echo "$n"
[ "$n" -eq 0 ] || rc=1
grep -oE 'UI_SIMULATOR_(FONT|IMAGE)_PATH=[^ ]*' "$B" | sort -u || true

echo
echo "=== 模拟器构建对照（UI_IMAGES_PATH 期望 0；SIMULATOR 宏应指向产品目录）==="
if [ -f "$SIM" ]; then
    n=$(grep -c 'UI_IMAGES_PATH' "$SIM" || true)
    echo "UI_IMAGES_PATH 命中 $n"
    [ "$n" -eq 0 ] || rc=1
    grep -oE 'UI_SIMULATOR_(FONT|IMAGE)_PATH=[^ ]*' "$SIM" | sort -u || true
else
    echo "(wsl 侧读不到 Windows 构建目录，跳过)"
fi

echo
echo "=== 二进制里残留的 A: 路径（应全部是 A:./assets/...）==="
if [ -f bin/rg26c/rg26cUiAarch64V01c01Glibc ]; then
    # 只看像路径的串：A: 后面必须跟 . / ~ 或盘符，滤掉反汇编里的噪声（如 A:a"）。
    strings bin/rg26c/rg26cUiAarch64V01c01Glibc |
        grep -oE 'A:(\.|/|~|[A-Za-z]:)[^ ]*' | sort -u |
        awk '{ if ($0 ~ /^A:\.\/assets\//) ok++; else { bad++; print "  可疑: " $0 } }
             END { printf "  相对路径 %d 条，可疑 %d 条\n", ok + 0, bad + 0;
                   if (bad > 0) exit 1 }' || rc=1
else
    echo "  (产物不存在，先跑 warn_report.sh)"
fi

exit $rc

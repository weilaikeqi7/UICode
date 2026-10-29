#!/bin/bash
# 检查真机（aarch64）构建里是否混进了构建机绝对路径的资源宏。
#
# 三个产品现在都把图片/字体放在 ui/product/<name>/ 下，真机一律走产品头文件里的
# 相对路径 A:./assets/images/、A:./assets/fonts/；绝对路径只给 Windows 模拟器。
# 期望：下面两个宏在 aarch64 的 build.ninja 里命中 0 次。
set -u
cd /home/gaotao/code/uicode || exit 1
B=cmake-build-release-hi3519dv500-rg26c/build.ninja
SIM=/mnt/d/gt/BS7535/UiCode/cmake-build-debug-mingw-rg26c/build.ninja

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
echo "=== aarch64 构建里 UI_SIMULATOR_FONT_PATH 命中次数（期望 0）==="
n=$(grep -c 'UI_SIMULATOR_FONT_PATH' "$B" || true)
echo "$n"
[ "$n" -eq 0 ] || rc=1
grep -o 'UI_SIMULATOR_FONT_PATH=[^ ]*' "$B" | sort -u || true

echo
echo "=== 模拟器构建对照（应指向产品自己的目录）==="
grep -o 'UI_IMAGES_PATH=[^ ]*' "$SIM" 2>/dev/null | sort -u ||
    echo "(wsl 侧读不到 Windows 构建目录，跳过)"
grep -o 'UI_SIMULATOR_FONT_PATH=[^ ]*' "$SIM" 2>/dev/null | sort -u || true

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

#!/bin/bash
# 按告警类别统计 rg26c 的 hi3519(aarch64) 构建输出。
# 用法: bash tools/warn_report.sh [build-dir]
set -u
cd /home/gaotao/code/uicode || exit 1
B=${1:-cmake-build-release-hi3519dv500-rg26c}
LOG=/tmp/warn-rg26c.log

/usr/bin/cmake --build "$B" --target rg26cUiAarch64V01c01Glibc -j 6 >"$LOG" 2>&1
rc=$?
echo "build rc=$rc"

echo
echo "=== 告警总数 ==="
grep -c 'warning:' "$LOG" || true

echo
echo "=== 按类别 ==="
grep -o '\[-W[a-z0-9=+-]*\]' "$LOG" | sort | uniq -c | sort -rn || true
grep -c 'warning: #warning' "$LOG" | sed 's/^/  (#warning 指令: /;s/$/)/' || true

echo
echo "=== 剩余明细（去重后，最多 30 条） ==="
grep 'warning:' "$LOG" | sed 's|/home/gaotao/code/uicode/||' | sort -u | head -30

echo
echo "=== 产物 ==="
ls -l bin/rg26c/rg26cUiAarch64V01c01Glibc 2>/dev/null | awk '{print $5, $9}'
exit $rc

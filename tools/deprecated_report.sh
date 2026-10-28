#!/bin/bash
# 统计 rg26c 里 LVGL 弃用 API 的用法分布（按 flag 常量 / API 族）。
set -u
cd /home/gaotao/code/bs7535/ui/product/rg26c || exit 1

echo "=== lv_obj_add_flag / remove_flag / has_flag 用到的 flag ==="
for api in add_flag remove_flag has_flag; do
    echo "--- $api ---"
    grep -rho "lv_obj_${api}([^;]*" --include=*.c . 2>/dev/null \
        | grep -o 'LV_OBJ_FLAG_[A-Z_0-9]*' \
        | sort | uniq -c | sort -rn
done

echo
echo "=== 只传 HIDDEN 的调用 vs 传其它 flag 的调用 ==="
total=0
hidden=0
for api in add_flag remove_flag has_flag; do
    t=$(grep -rho "lv_obj_${api}([^;]*" --include=*.c . 2>/dev/null | wc -l)
    h=$(grep -rho "lv_obj_${api}([^;]*" --include=*.c . 2>/dev/null | grep -c 'LV_OBJ_FLAG_HIDDEN')
    printf '  %-12s total=%-4s hidden-only=%s\n' "$api" "$t" "$h"
    total=$((total + t))
    hidden=$((hidden + h))
done
echo "  合计 total=$total  hidden=$hidden  非 hidden=$((total - hidden))"

echo
echo "=== lv_scale_section_set_style 用法 ==="
grep -rn 'lv_scale_section_set_style\|lv_scale_set_section_style' --include=*.c . 2>/dev/null | sed 's|^\./||'

echo
echo "=== 其它 deprecated（非上述两族） ==="
grep -rh 'warning: .*is deprecated' /tmp/warn-rg26c.log 2>/dev/null \
    | sed "s/.*warning: ‘\([a-zA-Z_0-9]*\)’ is deprecated.*/\1/" \
    | sort | uniq -c | sort -rn

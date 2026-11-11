#!/bin/bash
# 对比 Windows 仓与 WSL 镜像里 rg26c 的关键文件，确认同步到位。
set -u
A=/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c
B=/home/gaotao/code/uicode/ui/product/rg26c

# 相对路径：必须用数组，避免 basename 判断把层级关系丢掉
FILES=(
    business/app/msgNotify.h
    business/app/msgNotify.c
    business/app/msgRes.c
    business/app/ui_playlist.h
    business/app/ui_playlist.c
    business/app/ui_playlist_thumb.h
    business/app/ui_playlist_thumb.c
    view/screens/ui_Playback_list.c
    main.c
    simulator.c
    sources.cmake
)

echo "=== 逐文件比对（D=Windows 树, W=WSL 镜像）==="
diffcount=0
for f in "${FILES[@]}"; do
    if [ ! -f "$A/$f" ]; then echo "  D 缺失: $f"; diffcount=$((diffcount+1)); continue; fi
    if [ ! -f "$B/$f" ]; then echo "  W 缺失: $f"; diffcount=$((diffcount+1)); continue; fi
    if ! cmp -s "$A/$f" "$B/$f"; then
        echo "  不同: $f"
        diffcount=$((diffcount+1))
    fi
done
echo "  不一致文件数: $diffcount"

echo
echo "=== mock_thumbs 数量 ==="
printf '  D: %s\n' "$(ls "$A/mock_thumbs" 2>/dev/null | wc -l)"
printf '  W: %s\n' "$(ls "$B/mock_thumbs" 2>/dev/null | wc -l)"

#!/bin/bash
# 强制全量重编 rg26c 产品源码，确认 0 告警不是增量构建的假象。
set -u
cd /home/gaotao/code/uicode || exit 1
T=cmake-build-release-hi3519dv500-rg26c/ui/CMakeFiles/ui_app.dir/product/rg26c

echo "=== 目标绝对路径 ==="
realpath "$T" || exit 1

# 安全校验：必须落在本仓库构建目录内、且以 /product/rg26c 结尾
case "$T" in
    */product/rg26c) ;;
    *) echo "路径不合预期，终止"; exit 1 ;;
esac

echo "=== 删除前 obj 数 ==="
find "$T" -name '*.o' | wc -l
rm -rf -- "$T"
echo "=== 已清空 ==="

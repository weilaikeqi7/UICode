#
# 产品：ZK1756（4 键热瞄，1024x768）
#
# 只描述「这个产品是什么」，不含编译规则。
# 新增产品时复制本文件到 ui/product/<name>/product.cmake 后修改。
#

set(PRODUCT_TARGET        zk1756lcUiAarch64V01c01Glibc)
set(PRODUCT_DISPLAY_NAME  "ZK1756")

# 设计基准分辨率。目标板上 fbdev 以 /dev/fb0 上报为准，
# 这里的值只作为模拟器默认窗口尺寸和界面布局依据。
set(PRODUCT_WIDTH   1024)
set(PRODUCT_HEIGHT  768)

# 界面缩放系数（相对设计稿）。两产品共用一套组件时用于换算。
set(PRODUCT_UI_SCALE  1.0)

# 真机缩略图源图尺寸（4:3）。卡片图片区按此比例设计，
# 模拟器 --mock 也按此尺寸生成假图。
set(PRODUCT_THUMB_SRC_W 160)
set(PRODUCT_THUMB_SRC_H 120)

#
# 产品：BS7535（1280x1024）
#
# 只描述「这个产品是什么」，不含编译规则。
#
# 与 ZK1756 的关系：
#   共享层（ui/core ui/ipc ui/platform ui/runtime）完全复用。
#   界面为 1280x1024 重新设计，像素密度与 ZK1756 相同（方形点距），
#   因此所有视觉元素相对 1024x768 设计稿等比放大 1.25 倍。
#

set(PRODUCT_TARGET        bs7535UiAarch64V01c01Glibc)
set(PRODUCT_DISPLAY_NAME  "BS7535")

# 设计基准分辨率。目标板上 fbdev 以 /dev/fb0 上报为准，
# 这里的值只作为模拟器默认窗口尺寸和界面布局依据。
set(PRODUCT_WIDTH   1280)
set(PRODUCT_HEIGHT  1024)

# 界面缩放系数（相对 1024x768 设计稿）。
# 方形点距 + 屏体尺寸相同 => 所有长度、字号、图标统一乘此系数。
set(PRODUCT_UI_SCALE  1.25)

# 真机缩略图源图尺寸（4:3）。ZK1756 为 160x120，BS7535 按 1.25 倍为 200x150。
set(PRODUCT_THUMB_SRC_W 200)
set(PRODUCT_THUMB_SRC_H 150)

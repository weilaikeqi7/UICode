#
# 产品：RG26C
#
# 由独立老工程 rg26cUi 整体迁入（原工程：LVGL 9.2.2 + 平铺 SquareLine 导出 + 私有 message/ 层）。
#
# 与 ZK1756 / BS7535 的关系：
#   共享：lvgl / freetype / ui/core / ui/ipc（传输、校验、事件队列、共享强类型 handler）/ ui/runtime。
#   不共享：界面（SquareLine 生成于 rg26c 自己的设计）、菜单结构、播放页、分划板。
#   协议：与共享层是同一份 9341 协议（MSG_4_* 枚举值与报文布局完全一致），
#         语义分发已全部收敛到共享强类型 handler（ui/ipc/notifications、ui/ipc/responses），
#         产品侧不持有枚举副本、解析代码或队列管理，只通过端口注册
#         （ui_ipc_product_port 等）把语义事件接回 business/app/ui_ipc_adapter.c。
#
# 注意：本文件在 project() 之前被 include，只能用 CMAKE_SOURCE_DIR
# （此时 PROJECT_SOURCE_DIR 仍为空，用了会得到 "//..." 这种路径）。
#
set(PRODUCT_TARGET        rg26cUiAarch64V01c01Glibc)
set(PRODUCT_DISPLAY_NAME  "RG26C")

# 设计基准分辨率 = 默认画布。是否启用「带外部硬件按键」接法只看传入的画布尺寸：
#   传  960x720（底层 fb 1280x720）-> 界面按 960x720 布局，多出的 320px
#      全在左右两条竖边（各 160）；垂直没有多余，底部 48px 按键条由
#      ui_top_button 叠在画布最下方，各页面内容区高 720-48=672；
#   传其它分辨率（含默认 1024x768）-> 一律按默认全屏处理，不画按键边条。
# 运行期由 args.res_is_same 选择走哪条分支（ui_app.c，只比对 960x720）；
# 这里的值只作为模拟器默认窗口与参数缺省。
set(PRODUCT_WIDTH   1024)
set(PRODUCT_HEIGHT  768)

# 界面缩放系数（相对设计稿本身，不做跨产品换算）。
set(PRODUCT_UI_SCALE  1.0)

# 缩略图 / 文件列表缩略图源图尺寸（沿用老工程 4:3 规格）。
set(PRODUCT_THUMB_SRC_W 160)
set(PRODUCT_THUMB_SRC_H 120)

# 资源目录：图片在 ui/product/rg26c/images、字体在 ui/product/rg26c/fonts。
# 与 ZK1756 / BS7535 一样不定义 PRODUCT_IMAGES_DIR / PRODUCT_FONTS_DIR，
# 由 ui/CMakeLists.txt 与顶层 CMakeLists.txt 统一回落到 ${PRODUCT_DIR}/images、
# ${PRODUCT_DIR}/fonts —— 三个产品的目录形态至此完全一致。
#
# 注意：这里说的只是**源码树**里的位置。真机上的部署路径不变，仍是
#   A:./assets/images/  （view/core/ui.h 的默认值）
#   A:./assets/fonts/   （platform/font.c 的默认值，可被 -f 覆盖）
# 所以搬目录不影响固件运行期路径。

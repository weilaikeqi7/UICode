#
# RG26C 产品源码清单。
#
# ui/CMakeLists.txt 检测到本文件存在时，会以「产品自带清单」模式编译：
#   UI_PRODUCT_SOURCES / UI_PRODUCT_HEADERS / UI_PRODUCT_INCLUDE_DIRS / UI_PRODUCT_DEFINES
# 由本文件提供，共享层（core / ipc / runtime）仍由 ui/CMakeLists.txt 统一加入。
#
# 新产品的目录约定：
#   view/core|components|screens  —— SquareLine 生成代码，只放控件创建
#   business/app                       —— 业务装配与界面逻辑
#   ipc                                —— 协议适配（发送封装 / 语义分发）
#   platform                           —— 字体、输入、定时器等移植层
#   protocol                           —— 产品侧协议视图（与共享层同一份报文格式）
#

# 本产品自带 3 键 indev（g_my_keypad_btn_points[3]，键序：0=ENTER 1=UP 2=DOWN），
# 与共享 ui/platform/lv_port_indev.c 的 4 键语义不同，故不复用。
set(UI_USE_SHARED_INDEV OFF)

set(UI_PRODUCT_SOURCES
        # ---- SquareLine 生成：核心 ----
        ${PRODUCT_DIR}/view/core/ui.c
        ${PRODUCT_DIR}/view/core/ui_helpers.c
        ${PRODUCT_DIR}/view/core/ui_theme_manager.c
        ${PRODUCT_DIR}/view/core/ui_themes.c
        # ---- SquareLine 生成：屏幕 ----
        ${PRODUCT_DIR}/view/screens/ui_Initial_interface.c
        ${PRODUCT_DIR}/view/screens/ui_Playback_list.c
        ${PRODUCT_DIR}/view/screens/ui_Video_playback.c
        ${PRODUCT_DIR}/view/screens/ui_self.c
        ${PRODUCT_DIR}/view/screens/ui_top_button.c
        # ---- SquareLine 生成：组件 ----
        ${PRODUCT_DIR}/view/components/ui_comp.c
        ${PRODUCT_DIR}/view/components/ui_comp_btn.c
        ${PRODUCT_DIR}/view/components/ui_comp_dateitem.c
        ${PRODUCT_DIR}/view/components/ui_comp_hook.c
        ${PRODUCT_DIR}/view/components/ui_comp_listitem.c
        ${PRODUCT_DIR}/view/components/ui_comp_listlabel.c
        ${PRODUCT_DIR}/view/components/ui_comp_mcitem.c
        ${PRODUCT_DIR}/view/components/ui_comp_videolist.c
        # ---- 业务层 ----
        ${PRODUCT_DIR}/business/app/ui_app.c
        ${PRODUCT_DIR}/business/app/ui_ipc_adapter.c
        ${PRODUCT_DIR}/business/app/msgNotify.c
        ${PRODUCT_DIR}/business/app/msgRes.c
        ${PRODUCT_DIR}/business/app/ui_MenuContent.c
        ${PRODUCT_DIR}/business/app/ui_Hint.c
        ${PRODUCT_DIR}/business/app/ui_playlist.c
        ${PRODUCT_DIR}/business/app/ui_playlist_thumb.c
        # ---- 协议适配 ----
        # ---- 移植层 ----
        ${PRODUCT_DIR}/platform/font.c
        ${PRODUCT_DIR}/platform/indev.c
        # ---- 多语言（rg26c 独有，共享层没有 lv_i18n）----
        ${PRODUCT_DIR}/translations/lv_i18n.c
)

set(UI_PRODUCT_HEADERS
        ${PRODUCT_DIR}/view/core/ui.h
        ${PRODUCT_DIR}/view/core/ui_helpers.h
        ${PRODUCT_DIR}/view/core/ui_events.h
        ${PRODUCT_DIR}/view/core/ui_theme_manager.h
        ${PRODUCT_DIR}/view/core/ui_themes.h
        ${PRODUCT_DIR}/view/screens/ui_Initial_interface.h
        ${PRODUCT_DIR}/view/screens/ui_Playback_list.h
        ${PRODUCT_DIR}/view/screens/ui_Video_playback.h
        ${PRODUCT_DIR}/view/screens/ui_self.h
        ${PRODUCT_DIR}/view/screens/ui_top_button.h
        ${PRODUCT_DIR}/business/app/ui_app.h
        ${PRODUCT_DIR}/business/app/ui_ipc_adapter.h
        ${PRODUCT_DIR}/business/app/msgNotify.h
        ${PRODUCT_DIR}/business/app/msgRes.h
        ${PRODUCT_DIR}/business/app/ui_MenuContent.h
        ${PRODUCT_DIR}/business/app/ui_Hint.h
        ${PRODUCT_DIR}/business/app/ui_playlist.h
        ${PRODUCT_DIR}/business/app/ui_playlist_thumb.h
        ${PRODUCT_DIR}/platform/font.h
        ${PRODUCT_DIR}/platform/indev.h
        ${PRODUCT_DIR}/translations/lv_i18n.h
)

set(UI_PRODUCT_INCLUDE_DIRS
        ${PRODUCT_DIR}
        ${PRODUCT_DIR}/view
        ${PRODUCT_DIR}/view/core
        ${PRODUCT_DIR}/view/components
        ${PRODUCT_DIR}/view/screens
        ${PRODUCT_DIR}/business/app
        ${PRODUCT_DIR}/platform
        ${PRODUCT_DIR}/translations
        # TJPGD 头文件：播放列表把缩略图整图解码到内存后再缩放。
        ${PROJECT_SOURCE_DIR}/lvgl/src/libs/tjpgd
)

# 图片路径的两个宏都不要在这里定义：
#   IMAGES_PATH          —— 唯一定义在 ui/platform/image_path.h，真机与模拟器共用
#                          默认 "A:./assets/images/"；CMake 已不再下发 UI_IMAGES_PATH。
#   UI_SIMULATOR_IMAGE_PATH —— 顶层 CMakeLists.txt 给 ${PROJECT_NAME} 定义，模拟器
#                          启动时经 app_args.images_path 覆盖成产品目录。
# 在这里无条件定义绝对路径会把构建机目录（如 /home/xxx/uicode/.../images/）
# 编进固件，真机上所有图片都会 File open failed: 13。
#
# UI_SIMULATOR_FONT_PATH 同理不要在这里定义：顶层 CMakeLists.txt 已经给
# ${PROJECT_NAME} 定义了 UI_SIM_FONT_DIR（无 PRODUCT_FONTS_DIR 时回落
# ${PRODUCT_DIR}/fonts），模拟器读的就是那一个。
# 两处都定义既重复，又会在 PRODUCT_FONTS_DIR 不再定义时展开成 "/"。
#
# 因此本产品与 ZK1756 / BS7535 一样，不再需要 UI_PRODUCT_DEFINES。

# ---------------------------------------------------------------------------
# 本产品全部手工维护
#
# view/ 原来是 SquareLine Studio 1.5.3 按 LVGL 9.2.2 导出的代码，现已转为手工
# 维护（不再从 SquareLine 重新导出），所以不再用编译开关屏蔽「生成代码改不动」
# 那一类告警，LVGL 9.6 的弃用 API 已经就地迁移：
#
#   lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN)     -> lv_obj_set_hidden(o, true)
#   lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN)  -> lv_obj_set_hidden(o, false)
#   lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)     -> lv_obj_is_hidden(o)
#   lv_scale_section_set_style(sec, PART, ...) -> lv_scale_set_section_style_main/
#                                                 indicator/items(scale, sec)
#
# 其它标志位（SCROLLABLE / CLICKABLE / ...）用 lv_obj_add_flag 仍是合法写法，
# 不是弃用 API，保持原样。
# ---------------------------------------------------------------------------

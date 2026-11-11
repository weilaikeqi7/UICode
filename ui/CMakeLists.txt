cmake_minimum_required(VERSION 3.16)

# 产品目录由根 CMakeLists 通过 -DPRODUCT= 选定，这里只做校验。
if(NOT DEFINED PRODUCT_DIR)
    message(FATAL_ERROR "PRODUCT_DIR is not set. Configure with -DPRODUCT=<name>.")
endif()

add_library(ui_app STATIC)

# ---------------------------------------------------------------------------
# 产品源码清单的两种来源：
#   1) 产品自带 ${PRODUCT_DIR}/sources.cmake  —— 目录形态与共享菜单架构不同的产品
#      （目前是 RG26C：自有 SquareLine 界面 + 自有语义分发）；
#   2) 否则走下面「共享菜单架构」的固定清单 —— ZK1756 / BS7535。
# 共享层（core / ipc / runtime）在任何情况下都由本文件加入。
# ---------------------------------------------------------------------------
set(UI_PRODUCT_HAS_SOURCES_CMAKE FALSE)
if(EXISTS ${PRODUCT_DIR}/sources.cmake)
    set(UI_PRODUCT_HAS_SOURCES_CMAKE TRUE)
    include(${PRODUCT_DIR}/sources.cmake)
endif()

if(NOT DEFINED UI_USE_SHARED_INDEV)
    set(UI_USE_SHARED_INDEV ON)
endif()

# ---------------- 共享层：core / ipc / runtime ----------------
set(UI_CORE_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/core/app_state.c
        ${CMAKE_CURRENT_SOURCE_DIR}/core/language_manager.c
        ${CMAKE_CURRENT_SOURCE_DIR}/core/language_catalog.c
        ${CMAKE_CURRENT_SOURCE_DIR}/core/popup_stack.c
        ${CMAKE_CURRENT_SOURCE_DIR}/core/ui_focus_manager.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/product_port.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/media_response_port.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/reticle_response_port.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/raw_dispatch.c
)

set(UI_IPC_REQUEST_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_definitions.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_table.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_media.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_queries_operations.c
)

set(UI_IPC_TRANSPORT_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/transport/event_queue.c
)

# receiver.c 使用 POSIX 消息队列 API，仅在 Linux/ARM 目标平台编译
if(NOT WIN32)
    list(APPEND UI_IPC_TRANSPORT_SOURCES
            ${CMAKE_CURRENT_SOURCE_DIR}/ipc/transport/receiver.c
    )
endif()

set(UI_RUNTIME_SOURCES)

# ui_runtime.c 使用 POSIX 信号处理和 pthread，仅在 Linux/ARM 目标平台编译
if(NOT WIN32)
    list(APPEND UI_RUNTIME_SOURCES
            ${CMAKE_CURRENT_SOURCE_DIR}/runtime/ui_runtime.c
    )
endif()

set(UI_IPC_VALIDATION_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/validation/message_validator.c
)

set(UI_IPC_DISPATCH_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/dispatch/event_processor.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/dispatch/notification_dispatch.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/dispatch/response_dispatch.c
)

set(UI_IPC_NOTIFICATION_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/notifications/notification_system_device_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/notifications/notification_video_media_handler.c
)

set(UI_IPC_RESPONSE_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_system_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_system_ui_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_video_input_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_video_output_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_compass_gnss_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_network_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_range_finder_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_pan_tilt_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_infrared_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_media_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_query_operation_handler.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_user_config_handler.c
)

set(UI_IPC_LINUX_SOURCES
        ${UI_IPC_TRANSPORT_SOURCES}
        ${UI_RUNTIME_SOURCES}
        ${UI_IPC_VALIDATION_SOURCES}
        ${UI_IPC_DISPATCH_SOURCES}
        ${UI_IPC_NOTIFICATION_SOURCES}
        ${UI_IPC_RESPONSE_SOURCES}
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_sender.c
)

# 共享层平台代码（输入设备按产品选择是否复用）
set(UI_PLATFORM_SHARED_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/platform/image_path.c)
if(UI_USE_SHARED_INDEV)
    list(APPEND UI_PLATFORM_SHARED_SOURCES
            ${CMAKE_CURRENT_SOURCE_DIR}/platform/lv_port_indev.c)
endif()

if(WIN32)
    list(APPEND UI_PLATFORM_SHARED_SOURCES
            ${CMAKE_CURRENT_SOURCE_DIR}/platform/windows/windows_ipc_stub.c)
else()
    list(APPEND UI_PLATFORM_SHARED_SOURCES ${UI_IPC_LINUX_SOURCES})
endif()

set(UI_CORE_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/core/app_state.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/language_manager.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/language_catalog.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/popup_stack.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/roe_types.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/types.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/ui_focus_manager.h
)

set(UI_IPC_PROTOCOL_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/protocol/protocol.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/protocol/message.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/protocol/request_types.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/protocol/response_types.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/protocol/notification_types.h
)

set(UI_IPC_TRANSPORT_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/transport/event_queue.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/transport/receiver.h
)

set(UI_IPC_VALIDATION_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/validation/message_validator.h
)

set(UI_IPC_DISPATCH_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/dispatch/dispatch.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/dispatch/dispatch_internal.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/raw_dispatch.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/media_response_port.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/reticle_response_port.h
)

set(UI_IPC_REQUEST_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_internal.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_list.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_sender.h
)

set(UI_IPC_NOTIFICATION_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/notifications/notification_handler.h
)

set(UI_IPC_RESPONSE_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_handler.h
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_helpers.h
)

set(UI_IPC_HEADERS
        ${UI_IPC_PROTOCOL_HEADERS}
        ${UI_IPC_TRANSPORT_HEADERS}
        ${UI_IPC_VALIDATION_HEADERS}
        ${UI_IPC_DISPATCH_HEADERS}
        ${UI_IPC_REQUEST_HEADERS}
        ${UI_IPC_NOTIFICATION_HEADERS}
        ${UI_IPC_RESPONSE_HEADERS}
)

set(UI_RUNTIME_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/runtime/ui_runtime.h
)

set(UI_SHARED_SOURCES
        ${UI_CORE_SOURCES}
        ${UI_IPC_REQUEST_SOURCES}
        ${UI_IPC_TRANSPORT_SOURCES}
        ${UI_IPC_VALIDATION_SOURCES}
        ${UI_IPC_DISPATCH_SOURCES}
        ${UI_IPC_NOTIFICATION_SOURCES}
        ${UI_IPC_RESPONSE_SOURCES}
        ${UI_RUNTIME_SOURCES}
        ${UI_PLATFORM_SHARED_SOURCES}
)

# 共享层 include 目录（产品目录由各分支追加）
set(UI_SHARED_INCLUDE_DIRS
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/core
        ${CMAKE_CURRENT_SOURCE_DIR}/platform
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/protocol
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/transport
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/validation
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/dispatch
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/notifications
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses
        ${CMAKE_CURRENT_SOURCE_DIR}/runtime
        ${PROJECT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/lvgl
)

# ===========================================================================
# 分支 1：共享菜单架构产品（ZK1756 / BS7535）
# ===========================================================================
if(NOT UI_PRODUCT_HAS_SOURCES_CMAKE)

    set(UI_GENERATED_SOURCES
            ${PRODUCT_DIR}/generated/core/ui.c
            ${PRODUCT_DIR}/generated/core/ui_helpers.c
            ${PRODUCT_DIR}/generated/core/ui_theme_manager.c
            ${PRODUCT_DIR}/generated/core/ui_themes.c
            ${PRODUCT_DIR}/generated/screens/ui_MainPage.c
            ${PRODUCT_DIR}/generated/screens/ui_PlayBar.c
            ${PRODUCT_DIR}/generated/screens/ui_Temp.c
            ${PRODUCT_DIR}/generated/screens/ui_Self.c
            ${PRODUCT_DIR}/generated/components/ui_comp.c
            ${PRODUCT_DIR}/generated/components/ui_comp_cmpdatetimebar.c
            ${PRODUCT_DIR}/generated/components/ui_comp_cmpfocuscell.c
            ${PRODUCT_DIR}/generated/components/ui_comp_cmpmodetoggle.c
            ${PRODUCT_DIR}/generated/components/ui_comp_cmptableheader.c
            ${PRODUCT_DIR}/generated/components/ui_comp_cmptablerow4col.c
            ${PRODUCT_DIR}/generated/components/ui_comp_dialogeg.c
            ${PRODUCT_DIR}/generated/components/ui_comp_distance.c
            ${PRODUCT_DIR}/generated/components/ui_comp_distancelabel.c
            ${PRODUCT_DIR}/generated/components/ui_comp_div_.c
            ${PRODUCT_DIR}/generated/components/ui_comp_hook.c
            ${PRODUCT_DIR}/generated/components/ui_comp_num.c
            ${PRODUCT_DIR}/generated/components/ui_comp_paneleg.c
            ${PRODUCT_DIR}/generated/components/ui_comp_rowenter.c
            ${PRODUCT_DIR}/generated/components/ui_comp_rowitem.c
            ${PRODUCT_DIR}/generated/components/ui_comp_rowitem1.c
            ${PRODUCT_DIR}/generated/components/ui_comp_rowlabel.c
            ${PRODUCT_DIR}/generated/components/ui_comp_rowswitch.c
            ${PRODUCT_DIR}/generated/components/ui_comp_mcitem.c
    )

    set(UI_APP_SOURCES
            ${PRODUCT_DIR}/business/app/ui_app.c
            ${PRODUCT_DIR}/business/app/ui_ipc_adapter.c
            ${PRODUCT_DIR}/business/app/ui_keymap.c
    )

    set(UI_PLATFORM_SOURCES
            ${PRODUCT_DIR}/platform/font.c
            ${PRODUCT_DIR}/platform/timer_handle.c
    )

    set(UI_DISPLAY_SOURCES
            ${PRODUCT_DIR}/business/display/ui_attitude_scale.c
    )

    set(UI_MENU_MODEL_SOURCES
            ${PRODUCT_DIR}/business/menu/model/pages.c
            ${PRODUCT_DIR}/business/menu/builder/builder.c
            ${PRODUCT_DIR}/business/menu/model/subpages.c
            ${PRODUCT_DIR}/business/menu/builder/subuilder.c
            ${PRODUCT_DIR}/business/menu/layout/layout.c
    )

    set(UI_MENU_NAVIGATION_SOURCES
            ${PRODUCT_DIR}/business/menu/navigation/event_registry.c
            ${PRODUCT_DIR}/business/menu/navigation/main_rows.c
            ${PRODUCT_DIR}/business/menu/navigation/visibility.c
            ${PRODUCT_DIR}/business/menu/navigation/dialogs_visibility.c
    )

    set(UI_MENU_VIDEO_SOURCES
            ${PRODUCT_DIR}/business/menu/video/video_tools.c
            ${PRODUCT_DIR}/business/menu/video/video_image.c
            ${PRODUCT_DIR}/business/menu/video/video_adjust.c
            ${PRODUCT_DIR}/business/menu/video/video_mode.c
            ${PRODUCT_DIR}/business/menu/video/video_device.c
    )

    set(UI_MENU_SETTINGS_SOURCES
            ${PRODUCT_DIR}/business/menu/settings/settings_user.c
            ${PRODUCT_DIR}/business/menu/settings/settings_user_events.c
            ${PRODUCT_DIR}/business/menu/settings/datetime/settings_datetime.c
            ${PRODUCT_DIR}/business/menu/settings/declination/settings_declination.c
            ${PRODUCT_DIR}/business/menu/settings/declination/settings_declination_digits.c
            ${PRODUCT_DIR}/business/menu/settings/declination/settings_declination_editor.c
    )

    set(UI_MENU_DIALOG_SOURCES
            ${PRODUCT_DIR}/business/menu/dialogs/dialog_events.c
    )

    set(UI_MENU_SOURCES
            ${UI_MENU_MODEL_SOURCES}
            ${UI_MENU_NAVIGATION_SOURCES}
            ${UI_MENU_VIDEO_SOURCES}
            ${UI_MENU_SETTINGS_SOURCES}
            ${UI_MENU_DIALOG_SOURCES}
    )

    set(UI_PLAYBACK_MODEL_SOURCES
            ${PRODUCT_DIR}/business/playback/model/playback_model.c
    )

    set(UI_PLAYBACK_WIDGET_SOURCES
            ${PRODUCT_DIR}/business/playback/widgets/playback_widgets.c
    )

    set(UI_PLAYBACK_CORE_SOURCES
            ${PRODUCT_DIR}/business/playback/playback_state.c
            ${PRODUCT_DIR}/business/playback/playback_page.c
            ${PRODUCT_DIR}/business/playback/playback_handlers.c
            ${PRODUCT_DIR}/business/playback/playback_bridge.c
    )

    # 模拟器专用的假数据。真机构建不编译。
    if(WIN32)
        list(APPEND UI_PLAYBACK_CORE_SOURCES
                ${PRODUCT_DIR}/business/playback/playback_mock.c
        )
        # mock 编译在 ui_app 目标里，宏也要给这一层。
        target_compile_definitions(ui_app
                PRIVATE
                UI_SIMULATOR_MOCK_DIR="${PRODUCT_DIR}/mock_thumbs"
        )
    endif()

    set(UI_PLAYBACK_SOURCES
            ${UI_PLAYBACK_MODEL_SOURCES}
            ${UI_PLAYBACK_WIDGET_SOURCES}
            ${UI_PLAYBACK_CORE_SOURCES}
    )

    set(UI_RETICLE_MODEL_SOURCES
            ${PRODUCT_DIR}/business/reticle/reticle_model.c
            ${PRODUCT_DIR}/business/reticle/reticle_distance_mgr.c
    )

    set(UI_RETICLE_UI_SOURCES
            ${PRODUCT_DIR}/business/reticle/distance_editor.c
            ${PRODUCT_DIR}/business/reticle/reticle_distance_mgr_ui.c
            ${PRODUCT_DIR}/business/reticle/reticle_feature.c
            ${PRODUCT_DIR}/business/reticle/reticle_feature_dialog.c
            ${PRODUCT_DIR}/business/reticle/reticle_feature_level2.c
            ${PRODUCT_DIR}/business/reticle/reticle_feature_level34.c
    )

    set(UI_RETICLE_SOURCES
            ${UI_RETICLE_MODEL_SOURCES}
            ${UI_RETICLE_UI_SOURCES}
    )

    # 本产品的分划板响应适配器：共享层通过 ui_ipc_reticle_response_register()
    # 拿到它，因此这里作为产品源加入（UI_SHARED_SOURCES 已在上方定型，不能再追加）。
    list(APPEND UI_PRODUCT_SOURCES_EXTRA
            ${PRODUCT_DIR}/business/ipc/reticle_response_adapter.c)

    set(UI_PLATFORM_HEADERS
            ${PRODUCT_DIR}/platform/font.h
            ${PRODUCT_DIR}/platform/timer_handle.h
    )

    set(UI_DISPLAY_HEADERS
            ${PRODUCT_DIR}/business/display/ui_attitude_scale.h
    )

    set(UI_GENERATED_HEADERS
            ${PRODUCT_DIR}/generated/core/ui.h
            ${PRODUCT_DIR}/generated/core/ui_helpers.h
            ${PRODUCT_DIR}/generated/core/ui_events.h
            ${PRODUCT_DIR}/generated/core/ui_theme_manager.h
            ${PRODUCT_DIR}/generated/core/ui_themes.h
            ${PRODUCT_DIR}/generated/components/ui_comp.h
            ${PRODUCT_DIR}/generated/components/ui_comp_cmpdatetimebar.h
            ${PRODUCT_DIR}/generated/components/ui_comp_cmpfocuscell.h
            ${PRODUCT_DIR}/generated/components/ui_comp_cmpmodetoggle.h
            ${PRODUCT_DIR}/generated/components/ui_comp_cmptableheader.h
            ${PRODUCT_DIR}/generated/components/ui_comp_cmptablerow4col.h
            ${PRODUCT_DIR}/generated/components/ui_comp_dialogeg.h
            ${PRODUCT_DIR}/generated/components/ui_comp_distance.h
            ${PRODUCT_DIR}/generated/components/ui_comp_distancelabel.h
            ${PRODUCT_DIR}/generated/components/ui_comp_div_.h
            ${PRODUCT_DIR}/generated/components/ui_comp_hook.h
            ${PRODUCT_DIR}/generated/components/ui_comp_mcitem.h
            ${PRODUCT_DIR}/generated/components/ui_comp_num.h
            ${PRODUCT_DIR}/generated/components/ui_comp_paneleg.h
            ${PRODUCT_DIR}/generated/components/ui_comp_rowenter.h
            ${PRODUCT_DIR}/generated/components/ui_comp_rowitem.h
            ${PRODUCT_DIR}/generated/components/ui_comp_rowitem1.h
            ${PRODUCT_DIR}/generated/components/ui_comp_rowlabel.h
            ${PRODUCT_DIR}/generated/components/ui_comp_rowswitch.h
            ${PRODUCT_DIR}/generated/screens/ui_MainPage.h
            ${PRODUCT_DIR}/generated/screens/ui_PlayBar.h
            ${PRODUCT_DIR}/generated/screens/ui_Self.h
            ${PRODUCT_DIR}/generated/screens/ui_Temp.h
    )

    set(UI_MENU_HEADERS
            ${PRODUCT_DIR}/business/menu/navigation/event_registry.h
            ${PRODUCT_DIR}/business/menu/navigation/visibility.h
            ${PRODUCT_DIR}/business/menu/events/event_internal.h
            ${PRODUCT_DIR}/business/menu/events/event_bind.h
            ${PRODUCT_DIR}/business/menu/internal/user_settings_internal.h
            ${PRODUCT_DIR}/business/menu/layout/layout.h
            ${PRODUCT_DIR}/business/menu/model/model.h
            ${PRODUCT_DIR}/business/menu/model/submodel.h
            ${PRODUCT_DIR}/business/menu/builder/builder.h
    )

    set(UI_PLAYBACK_HEADERS
            ${PRODUCT_DIR}/business/playback/model/playback_model.h
            ${PRODUCT_DIR}/business/playback/widgets/playback_widgets.h
            ${PRODUCT_DIR}/business/playback/playback_state.h
            ${PRODUCT_DIR}/business/playback/playback_page.h
            ${PRODUCT_DIR}/business/playback/playback_handlers.h
            ${PRODUCT_DIR}/business/playback/playback_bridge.h
    )

    set(UI_RETICLE_HEADERS
            ${PRODUCT_DIR}/business/reticle/distance_editor.h
            ${PRODUCT_DIR}/business/reticle/reticle_distance_mgr.h
            ${PRODUCT_DIR}/business/reticle/reticle_feature.h
            ${PRODUCT_DIR}/business/reticle/reticle_feature_internal.h
            ${PRODUCT_DIR}/business/reticle/reticle_model.h
            ${PRODUCT_DIR}/business/reticle/reticle_types.h
    )

    set(UI_PRODUCT_SOURCES
            ${UI_PRODUCT_SOURCES_EXTRA}
            ${UI_GENERATED_SOURCES}
            ${UI_APP_SOURCES}
            ${UI_PLATFORM_SOURCES}
            ${UI_DISPLAY_SOURCES}
            ${UI_MENU_SOURCES}
            ${UI_PLAYBACK_SOURCES}
            ${UI_RETICLE_SOURCES}
    )

    set(UI_PRODUCT_HEADERS
            ${UI_GENERATED_HEADERS}
            ${UI_PLATFORM_HEADERS}
            ${UI_DISPLAY_HEADERS}
            ${UI_MENU_HEADERS}
            ${UI_PLAYBACK_HEADERS}
            ${UI_RETICLE_HEADERS}
    )

    set(UI_PRODUCT_INCLUDE_DIRS
            ${PRODUCT_DIR}/generated/core
            ${PRODUCT_DIR}/generated/components
            ${PRODUCT_DIR}/generated/screens
            ${PRODUCT_DIR}
            ${PRODUCT_DIR}/business/menu
            ${PRODUCT_DIR}/business/menu/model
            ${PRODUCT_DIR}/business/menu/builder
            ${PRODUCT_DIR}/business/menu/navigation
            ${PRODUCT_DIR}/business/menu/video
            ${PRODUCT_DIR}/business/menu/settings
            ${PRODUCT_DIR}/business/menu/settings/declination
            ${PRODUCT_DIR}/business/menu/settings/datetime
            ${PRODUCT_DIR}/business/menu/dialogs
            ${PRODUCT_DIR}/business/menu/internal
            ${PRODUCT_DIR}/business/menu/layout
            ${PRODUCT_DIR}/business/menu/events
            ${PRODUCT_DIR}/business/playback
            ${PRODUCT_DIR}/business/playback/model
            ${PRODUCT_DIR}/business/playback/widgets
            # TJPGD 头文件：播放页用它整图解码缩略图以便精确缩放。
            ${PROJECT_SOURCE_DIR}/lvgl/src/libs/tjpgd
            ${PRODUCT_DIR}/business/reticle
    )

else()
    # =======================================================================
    # 分支 2：产品自带清单（sources.cmake 已 include）
    # =======================================================================
    if(NOT DEFINED UI_PRODUCT_SOURCES)
        message(FATAL_ERROR "${PRODUCT_DIR}/sources.cmake 未定义 UI_PRODUCT_SOURCES")
    endif()
endif()

target_sources(ui_app
        PRIVATE
        ${UI_SHARED_SOURCES}
        ${UI_CORE_HEADERS}
        ${UI_IPC_HEADERS}
        ${UI_RUNTIME_HEADERS}
        ${UI_PRODUCT_SOURCES}
        ${UI_PRODUCT_HEADERS}
)

target_include_directories(ui_app
        PUBLIC
        ${UI_SHARED_INCLUDE_DIRS}
        ${UI_PRODUCT_INCLUDE_DIRS}
)

target_link_libraries(ui_app
        PUBLIC
        lvgl
        freetype
)

if(NOT WIN32)
    target_link_libraries(ui_app PUBLIC m pthread)
endif()
# IMAGES_PATH 不再由 CMake 下发：唯一定义在 ui/platform/image_path.h
# （默认 "A:./assets/images/"）。模拟器靠 app_args.images_path 在启动时
# 覆盖成产品目录，见顶层 CMakeLists.txt 的 UI_SIMULATOR_IMAGE_PATH。

if(DEFINED UI_PRODUCT_DEFINES)
    target_compile_definitions(ui_app PUBLIC ${UI_PRODUCT_DEFINES})
endif()

target_compile_definitions(ui_app
        PRIVATE
        _DEFAULT_SOURCE
)

target_compile_options(ui_app
        PRIVATE
        -Wall
        -Wextra
        -Wno-unused
)

source_group(TREE ${PRODUCT_DIR} FILES
        ${UI_PRODUCT_SOURCES}
        ${UI_PRODUCT_HEADERS}
)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES
        ${UI_SHARED_SOURCES}
        ${UI_CORE_HEADERS}
        ${UI_IPC_HEADERS}
        ${UI_RUNTIME_HEADERS}
)

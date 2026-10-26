cmake_minimum_required(VERSION 3.16)

add_library(ui_app STATIC)

set(UI_GENERATED_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui_helpers.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui_theme_manager.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui_themes.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens/ui_MainPage.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens/ui_PlayBar.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens/ui_Temp.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens/ui_Self.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmpdatetimebar.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmpfocuscell.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmpmodetoggle.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmptableheader.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmptablerow4col.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_dialogeg.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_distance.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_distancelabel.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_div_.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_hook.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_num.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_paneleg.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowenter.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowitem.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowitem1.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowlabel.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowswitch.c
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_mcitem.c
)

set(UI_APP_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/app/ui_app.c
)

set(UI_CORE_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/core/app_state.c
        ${CMAKE_CURRENT_SOURCE_DIR}/core/popup_stack.c
        ${CMAKE_CURRENT_SOURCE_DIR}/core/ui_focus_manager.c
)

set(UI_PLATFORM_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/platform/font.c
        ${CMAKE_CURRENT_SOURCE_DIR}/platform/lv_port_indev.c
        ${CMAKE_CURRENT_SOURCE_DIR}/platform/timer_handle.c
)

set(UI_DISPLAY_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/display/ui_attitude_scale.c
)

set(UI_IPC_REQUEST_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_system_video_network.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_media.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_video_peripheral_system.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_queries_operations.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_user_config.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_reticle.c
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
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses/response_reticle_handler.c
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

if(WIN32)
    list(APPEND UI_PLATFORM_SOURCES
            ${CMAKE_CURRENT_SOURCE_DIR}/platform/windows/windows_ipc_stub.c
    )
else()
    list(APPEND UI_PLATFORM_SOURCES ${UI_IPC_LINUX_SOURCES})
endif()

set(UI_MENU_MODEL_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/model/pages.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/builder/builder.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/model/subpages.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/builder/subuilder.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/layout/layout.c
)

set(UI_MENU_NAVIGATION_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/navigation/event_registry.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/navigation/main_rows.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/navigation/visibility.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/navigation/dialogs_visibility.c
)

set(UI_MENU_VIDEO_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/video/video_tools.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/video/video_image.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/video/video_adjust.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/video/video_mode.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/video/video_device.c
)

set(UI_MENU_SETTINGS_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings/settings_user.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings/settings_user_events.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings/datetime/settings_datetime.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings/declination/settings_declination.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings/declination/settings_declination_digits.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings/declination/settings_declination_editor.c
)

set(UI_MENU_DIALOG_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/dialogs/dialog_events.c
)

set(UI_MENU_SOURCES
        ${UI_MENU_MODEL_SOURCES}
        ${UI_MENU_NAVIGATION_SOURCES}
        ${UI_MENU_VIDEO_SOURCES}
        ${UI_MENU_SETTINGS_SOURCES}
        ${UI_MENU_DIALOG_SOURCES}
)

set(UI_PLAYBACK_MODEL_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/model/playback_model.c
)

set(UI_PLAYBACK_WIDGET_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/widgets/playback_widgets.c
)

set(UI_PLAYBACK_CORE_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/playback_state.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/playback_page.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/playback_handlers.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/playback_bridge.c
)

set(UI_PLAYBACK_SOURCES
        ${UI_PLAYBACK_MODEL_SOURCES}
        ${UI_PLAYBACK_WIDGET_SOURCES}
        ${UI_PLAYBACK_CORE_SOURCES}
)

set(UI_RETICLE_MODEL_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_model.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_distance_mgr.c
)

set(UI_RETICLE_UI_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/distance_editor.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_distance_mgr_ui.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_feature.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_feature_dialog.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_feature_level2.c
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_feature_level34.c
)

set(UI_RETICLE_SOURCES
        ${UI_RETICLE_MODEL_SOURCES}
        ${UI_RETICLE_UI_SOURCES}
)

set(UI_CORE_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/core/app_state.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/popup_stack.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/roe_types.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/types.h
        ${CMAKE_CURRENT_SOURCE_DIR}/core/ui_focus_manager.h
)

set(UI_PLATFORM_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/platform/font.h
        ${CMAKE_CURRENT_SOURCE_DIR}/platform/lv_port_indev.h
        ${CMAKE_CURRENT_SOURCE_DIR}/platform/timer_handle.h
)

set(UI_DISPLAY_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/business/display/ui_attitude_scale.h
)

set(UI_GENERATED_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui_helpers.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui_events.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui_theme_manager.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core/ui_themes.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmpdatetimebar.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmpfocuscell.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmpmodetoggle.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmptableheader.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_cmptablerow4col.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_dialogeg.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_distance.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_distancelabel.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_div_.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_hook.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_mcitem.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_num.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_paneleg.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowenter.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowitem.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowitem1.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowlabel.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components/ui_comp_rowswitch.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens/ui_MainPage.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens/ui_PlayBar.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens/ui_Self.h
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens/ui_Temp.h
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
)

set(UI_IPC_REQUEST_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests/request_internal.h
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

set(UI_MENU_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/navigation/event_registry.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/navigation/visibility.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/events/event_internal.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/events/event_bind.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/internal/user_settings_internal.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/layout/layout.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/model/model.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/model/submodel.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/builder/builder.h
)

set(UI_PLAYBACK_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/model/playback_model.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/widgets/playback_widgets.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/playback_state.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/playback_page.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/playback_handlers.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/playback_bridge.h
)

set(UI_RETICLE_HEADERS
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/distance_editor.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_distance_mgr.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_feature.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_feature_internal.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_model.h
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle/reticle_types.h
)

set(UI_MISC_SOURCES)

target_sources(ui_app
        PRIVATE
        ${UI_GENERATED_SOURCES}
        ${UI_GENERATED_HEADERS}
        ${UI_APP_SOURCES}
        ${UI_CORE_SOURCES}
        ${UI_PLATFORM_SOURCES}
        ${UI_DISPLAY_SOURCES}
        ${UI_IPC_REQUEST_SOURCES}
        ${UI_IPC_TRANSPORT_SOURCES}
        ${UI_IPC_VALIDATION_SOURCES}
        ${UI_IPC_DISPATCH_SOURCES}
        ${UI_IPC_NOTIFICATION_SOURCES}
        ${UI_IPC_RESPONSE_SOURCES}
        ${UI_RUNTIME_SOURCES}
        ${UI_MENU_SOURCES}
        ${UI_PLAYBACK_SOURCES}
        ${UI_RETICLE_SOURCES}
        ${UI_CORE_HEADERS}
        ${UI_PLATFORM_HEADERS}
        ${UI_DISPLAY_HEADERS}
        ${UI_IPC_HEADERS}
        ${UI_RUNTIME_HEADERS}
        ${UI_MENU_HEADERS}
        ${UI_PLAYBACK_HEADERS}
        ${UI_RETICLE_HEADERS}
        ${UI_MISC_SOURCES}
)

target_include_directories(ui_app
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/core
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/components
        ${CMAKE_CURRENT_SOURCE_DIR}/generated/screens
        ${CMAKE_CURRENT_SOURCE_DIR}/core
        ${CMAKE_CURRENT_SOURCE_DIR}/platform
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/protocol
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/transport
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/validation
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/dispatch
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/requests
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/notifications
        ${CMAKE_CURRENT_SOURCE_DIR}/ipc/responses
        ${CMAKE_CURRENT_SOURCE_DIR}/runtime
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/model
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/builder
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/navigation
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/video
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings/declination
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/settings/datetime
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/dialogs
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/internal
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/layout
        ${CMAKE_CURRENT_SOURCE_DIR}/business/menu/events
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/model
        ${CMAKE_CURRENT_SOURCE_DIR}/business/playback/widgets
        # TJPGD 头文件：播放页用它整图解码缩略图以便精确缩放。
        ${PROJECT_SOURCE_DIR}/lvgl/src/libs/tjpgd
        ${CMAKE_CURRENT_SOURCE_DIR}/business/reticle
        ${PROJECT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/lvgl
)

target_link_libraries(ui_app
        PUBLIC
        lvgl
        freetype
)

if(NOT WIN32)
    target_link_libraries(ui_app PUBLIC m pthread)
else()
    target_compile_definitions(ui_app
            PUBLIC
            UI_IMAGES_PATH="A:${PROJECT_SOURCE_DIR}/ui/images/"
    )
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

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES
        ${UI_GENERATED_SOURCES}
        ${UI_GENERATED_HEADERS}
        ${UI_APP_SOURCES}
        ${UI_CORE_SOURCES}
        ${UI_PLATFORM_SOURCES}
        ${UI_DISPLAY_SOURCES}
        ${UI_IPC_REQUEST_SOURCES}
        ${UI_IPC_TRANSPORT_SOURCES}
        ${UI_RUNTIME_SOURCES}
        ${UI_IPC_VALIDATION_SOURCES}
        ${UI_IPC_DISPATCH_SOURCES}
        ${UI_IPC_NOTIFICATION_SOURCES}
        ${UI_IPC_RESPONSE_SOURCES}
        ${UI_MENU_NAVIGATION_SOURCES}
        ${UI_MENU_VIDEO_SOURCES}
        ${UI_MENU_SETTINGS_SOURCES}
        ${UI_MENU_DIALOG_SOURCES}
        ${UI_PLAYBACK_SOURCES}
        ${UI_PLAYBACK_CORE_SOURCES}
        ${UI_PLAYBACK_EVENT_SOURCES}
        ${UI_RETICLE_SOURCES}
        ${UI_RETICLE_MODEL_SOURCES}
        ${UI_RETICLE_UI_SOURCES}
        ${UI_CORE_HEADERS}
        ${UI_PLATFORM_HEADERS}
        ${UI_DISPLAY_HEADERS}
        ${UI_IPC_HEADERS}
        ${UI_RUNTIME_HEADERS}
        ${UI_MENU_HEADERS}
        ${UI_PLAYBACK_HEADERS}
        ${UI_RETICLE_HEADERS}
        ${UI_MISC_SOURCES}
)

# Standalone GNU Make source manifest. Keep in sync with the supported
# source/feature selection when adding files or changing platforms.

UI_COMMON_SOURCES := \
    core/app_state.c \
    core/language_manager.c \
    core/language_catalog.c \
    core/popup_stack.c \
    core/ui_focus_manager.c \
    ipc/product_port.c \
    ipc/media_response_port.c \
    ipc/reticle_response_port.c \
    ipc/raw_dispatch.c \
    ipc/requests/request_definitions.c \
    ipc/requests/request_table.c \
    ipc/requests/request_media.c \
    ipc/requests/request_queries_operations.c \
    ipc/transport/event_queue.c \
    ipc/validation/message_validator.c \
    ipc/dispatch/event_processor.c \
    ipc/dispatch/notification_dispatch.c \
    ipc/dispatch/response_dispatch.c \
    ipc/notifications/notification_system_device_handler.c \
    ipc/notifications/notification_video_media_handler.c \
    ipc/responses/response_system_handler.c \
    ipc/responses/response_system_ui_handler.c \
    ipc/responses/response_video_input_handler.c \
    ipc/responses/response_video_output_handler.c \
    ipc/responses/response_compass_gnss_handler.c \
    ipc/responses/response_network_handler.c \
    ipc/responses/response_range_finder_handler.c \
    ipc/responses/response_pan_tilt_handler.c \
    ipc/responses/response_infrared_handler.c \
    ipc/responses/response_media_handler.c \
    ipc/responses/response_query_operation_handler.c \
    ipc/responses/response_user_config_handler.c \
    platform/image_path.c \
    platform/lv_port_indev.c
UI_COMMON_SOURCES := $(addprefix ui/,$(UI_COMMON_SOURCES))

UI_ARM_SOURCES := \
    ipc/transport/receiver.c \
    runtime/ui_runtime.c \
    ipc/requests/request_sender.c
UI_ARM_SOURCES := $(addprefix ui/,$(UI_ARM_SOURCES))
UI_SIM_SOURCES := ui/platform/windows/windows_ipc_stub.c

UI_COMMON_INCLUDES := \
    ui \
    ui/core \
    ui/platform \
    ui/ipc \
    ui/ipc/protocol \
    ui/ipc/transport \
    ui/ipc/validation \
    ui/ipc/dispatch \
    ui/ipc/requests \
    ui/ipc/notifications \
    ui/ipc/responses \
    ui/runtime

# 共享菜单架构产品（ZK1756 / BS7535）的 .c 清单只有 ui/sources/menu.txt 一份，
# CMake 读同一个文件；这里只把它加上产品目录前缀。
MENU_SOURCES := $(addprefix $(PRODUCT_DIR)/,$(shell sed -e 's/\r$$//' -e 's/[[:space:]]*\#.*//' -e '/^$$/d' ui/sources/menu.txt))
# 共享菜单层（ui/menu/）的清单：路径相对 ui/，与产品清单分开放，因为前缀不同。
MENU_SHARED_SOURCES := $(addprefix ui/,$(shell sed -e 's/\r$$//' -e 's/[[:space:]]*\#.*//' -e '/^$$/d' ui/sources/menu_shared.txt))
MENU_SIM_SOURCE := $(PRODUCT_DIR)/business/playback/playback_mock.c

MENU_INCLUDE_SUBDIRS := \
    generated/core \
    generated/components \
    generated/screens \
    business/menu \
    business/menu/model \
    business/menu/builder \
    business/menu/navigation \
    business/menu/video \
    business/menu/settings \
    business/menu/settings/declination \
    business/menu/settings/datetime \
    business/menu/dialogs \
    business/menu/internal \
    business/menu/layout \
    business/menu/events \
    business/playback \
    business/playback/model \
    business/playback/widgets \
    business/reticle

# RG26C 的 .c 清单只有 ui/product/rg26c/sources.txt 一份，CMake 读同一个文件。
RG26C_SOURCES := $(addprefix $(PRODUCT_DIR)/,$(shell sed -e 's/\r$$//' -e 's/[[:space:]]*\#.*//' -e '/^$$/d' ui/product/rg26c/sources.txt))

RG26C_INCLUDE_SUBDIRS := \
    view \
    view/core \
    view/components \
    view/screens \
    view/screens/initial \
    business/app \
    business/menu \
    platform \
    translations

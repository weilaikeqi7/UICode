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

MENU_SOURCES := \
    generated/core/ui.c \
    generated/core/ui_helpers.c \
    generated/core/ui_theme_manager.c \
    generated/core/ui_themes.c \
    generated/screens/ui_MainPage.c \
    generated/screens/ui_PlayBar.c \
    generated/screens/ui_Temp.c \
    generated/screens/ui_Self.c \
    generated/components/ui_comp.c \
    generated/components/ui_comp_cmpdatetimebar.c \
    generated/components/ui_comp_cmpfocuscell.c \
    generated/components/ui_comp_cmpmodetoggle.c \
    generated/components/ui_comp_cmptableheader.c \
    generated/components/ui_comp_cmptablerow4col.c \
    generated/components/ui_comp_dialogeg.c \
    generated/components/ui_comp_distance.c \
    generated/components/ui_comp_distancelabel.c \
    generated/components/ui_comp_div_.c \
    generated/components/ui_comp_hook.c \
    generated/components/ui_comp_num.c \
    generated/components/ui_comp_paneleg.c \
    generated/components/ui_comp_rowenter.c \
    generated/components/ui_comp_rowitem.c \
    generated/components/ui_comp_rowitem1.c \
    generated/components/ui_comp_rowlabel.c \
    generated/components/ui_comp_rowswitch.c \
    generated/components/ui_comp_mcitem.c \
    business/app/ui_app.c \
    business/app/ui_ipc_adapter.c \
    business/app/ui_keymap.c \
    platform/font.c \
    platform/timer_handle.c \
    business/display/ui_attitude_scale.c \
    business/menu/model/pages.c \
    business/menu/builder/builder.c \
    business/menu/model/subpages.c \
    business/menu/builder/subuilder.c \
    business/menu/layout/layout.c \
    business/menu/navigation/event_registry.c \
    business/menu/navigation/main_rows.c \
    business/menu/navigation/visibility.c \
    business/menu/navigation/dialogs_visibility.c \
    business/menu/video/video_tools.c \
    business/menu/video/video_image.c \
    business/menu/video/video_adjust.c \
    business/menu/video/video_mode.c \
    business/menu/video/video_device.c \
    business/menu/settings/settings_user.c \
    business/menu/settings/settings_user_events.c \
    business/menu/settings/datetime/settings_datetime.c \
    business/menu/settings/declination/settings_declination.c \
    business/menu/settings/declination/settings_declination_digits.c \
    business/menu/settings/declination/settings_declination_editor.c \
    business/menu/dialogs/dialog_events.c \
    business/playback/model/playback_model.c \
    business/playback/widgets/playback_widgets.c \
    business/playback/playback_state.c \
    business/playback/playback_page.c \
    business/playback/playback_handlers.c \
    business/playback/playback_bridge.c \
    business/reticle/reticle_model.c \
    business/reticle/reticle_distance_mgr.c \
    business/reticle/distance_editor.c \
    business/reticle/reticle_distance_mgr_ui.c \
    business/reticle/reticle_feature.c \
    business/reticle/reticle_feature_dialog.c \
    business/reticle/reticle_feature_level2.c \
    business/reticle/reticle_feature_level34.c \
    business/ipc/reticle_response_adapter.c
MENU_SOURCES := $(addprefix $(PRODUCT_DIR)/,$(MENU_SOURCES))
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

RG26C_SOURCES := \
    view/core/ui.c \
    view/core/ui_helpers.c \
    view/core/ui_theme_manager.c \
    view/core/ui_themes.c \
    view/screens/ui_Initial_interface.c \
    view/screens/initial/initial_navigation.c \
    view/screens/initial/initial_time.c \
    view/screens/initial/initial_compass.c \
    view/screens/initial/initial_screen_init.c \
    view/screens/ui_Playback_list.c \
    view/screens/ui_Video_playback.c \
    view/screens/ui_self.c \
    view/screens/ui_top_button.c \
    view/components/ui_comp.c \
    view/components/ui_comp_btn.c \
    view/components/ui_comp_dateitem.c \
    view/components/ui_comp_hook.c \
    view/components/ui_comp_listitem.c \
    view/components/ui_comp_listlabel.c \
    view/components/ui_comp_mcitem.c \
    view/components/ui_comp_videolist.c \
    business/app/ui_app.c \
    business/app/ui_ipc_adapter.c \
    business/app/ui_keymap.c \
    business/app/msgNotify.c \
    business/app/msgRes.c \
    business/app/playlist_paging.c \
    business/menu/menu_state.c \
    business/menu/menu_style.c \
    business/menu/menu_image_mode.c \
    business/menu/menu_visible.c \
    business/menu/menu_infrared.c \
    business/menu/menu_badpixel.c \
    business/menu/menu_gnss.c \
    business/menu/menu_compass.c \
    business/menu/menu_settings.c \
    business/menu/menu_pseudocolor.c \
    business/menu/menu_rangefinder.c \
    business/menu/menu_display.c \
    business/menu/menu_pantilt.c \
    business/app/ui_Hint.c \
    business/app/ui_playlist.c \
    business/app/ui_playlist_thumb.c \
    platform/font.c \
    translations/lv_i18n.c
RG26C_SOURCES := $(addprefix $(PRODUCT_DIR)/,$(RG26C_SOURCES))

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

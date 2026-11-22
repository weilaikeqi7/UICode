#include "ui/products/zk1756/ipc/zk_ipc_bridge.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/kit/i18n.h"
#include "ui/products/zk1756/features/menu_nav.h"
#include "ui/products/zk1756/features/playback_ctrl.h"
#include "ui/products/zk1756/features/reticle_ctrl.h"

#include <stdio.h>
#include <string.h>

static void self_test_auto_pass_cb(lv_timer_t * timer)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)lv_timer_get_user_data(timer);
    if(ctx == NULL) return;
    if(ctx->views.main_screen != NULL) {
        lv_screen_load(ctx->views.main_screen);
    }
    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
}

/* ---- 1. 系统与导航通知 ---- */
static void on_device_init_config(void * user_ctx, const UiNotificationDeviceInitConfig * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    int idx = ui_i18n_find_by_lang_id((int)msg->language);
    if(idx < 0) idx = (int)msg->language;
    int count = ui_i18n_pack_count();
    if(idx >= 0 && idx < count && idx != ui_i18n_current_index()) {
        if(ui_i18n_load_index(idx) == 0) {
            lv_label_set_text(ctx->views.menu.settings_language.label,
                              ui_i18n_pack_lang_name(ui_i18n_current_index()));
            ui_i18n_notify_listeners();
        }
    }
}

static void on_resource_path(void * user_ctx, const ui_ipc_resource_paths_t * paths)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || paths == NULL) return;

    ctx->state.resources = *paths;
    if(paths->translate[0] != '\0') {
        if(ui_i18n_sync_ipc_dir(paths->translate) == 0) {
            lv_label_set_text(ctx->views.menu.settings_language.label,
                              ui_i18n_pack_lang_name(ui_i18n_current_index()));
            ui_i18n_notify_listeners();
        }
    }
}

static void on_key_event(void * user_ctx, const UiNotificationKeyEventInfo * msg)
{
    (void)user_ctx;
    if(msg == NULL || msg->inMenu != 1U) return;
    ui_keypad_inject_ipc_code(msg->keyCode);
}

static void on_main_menu_operate(void * user_ctx, const UiNotificationMainMenuOperate * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    if(msg->action == 0U) {
        if(msg->option == 0U) {
            ui_keypad_simulate_slot(3U); /* ESC */
        } else if(msg->option == 1U) {
            zk_menu_hide_all(ctx);
        }
    } else if(msg->action == 1U) {
        zk_menu_show_top_page1(ctx);
    }
}

static void on_dialog_box_display(void * user_ctx, const UiNotificationDialogBoxDisplay * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ui_popup_stack_t * stack = &ctx->views.popup_stack;

    if(msg->dialogType == 0U) {
        if(msg->option == 0U) {
            if(ui_popup_stack_top(stack) == &ctx->views.self_test.popup) {
                lv_screen_load(ctx->views.main_screen);
            }
            (void)ui_popup_stack_pop(stack);
            if(ui_popup_stack_depth(stack) == 0U) {
                (void)ui_ipc_send_exit_dialog_box();
            }
        } else if(msg->option == 1U) {
            uint16_t depth = ui_popup_stack_depth(stack);
            for(uint16_t i = 0; i < depth; i++) {
                if(ui_popup_stack_top(stack) == &ctx->views.self_test.popup) {
                    lv_screen_load(ctx->views.main_screen);
                }
                (void)ui_popup_stack_pop(stack);
            }
            (void)ui_ipc_send_exit_dialog_box();
        }
    } else if(msg->dialogType == 2U) {
        (void)ui_popup_stack_push(stack, &ctx->views.dialogs.power_off_popup);
    }
}

/* ---- 2. 分划板与 OSD 通知 ---- */
static void on_reticle_overall(void * user_ctx, const UiNotificationReticleOverallInfo * msg)
{
    zk_reticle_on_notify_overall((zk_app_ctx_t *)user_ctx, msg);
}

static void on_reticle_info_update(void * user_ctx, const ui_ipc_reticle_update_t * update)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || update == NULL) return;

    for(uint8_t i = 0; i < update->count && i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        const ui_ipc_reticle_entry_t * e = &update->entries[i];
        if(e->item_index >= UI_MAX_DIVIDING_PLATES_NUM) continue;

        lv_obj_t * box = ctx->views.status_bar.reticle_overlay_boxes[e->item_index];
        lv_obj_t * img = ctx->views.status_bar.reticle_overlay_images[e->item_index];
        if(box == NULL || img == NULL) continue;

        ctx->state.reticle_overlay_state[e->item_index] = (e->state != 0) ? 1U : 0U;
        if(e->state == 0) {
            lv_obj_set_hidden(box, true);
            continue;
        }

        if(!ctx->state.in_playback_page) {
            lv_obj_set_hidden(box, false);
        }
        lv_obj_set_size(box, e->cutting_width, e->cutting_height);
        lv_obj_set_pos(box, e->display_x + e->cutting_x, e->display_y + e->cutting_y);
        lv_obj_set_pos(img, -e->cutting_x, -e->cutting_y);

        char bmp_path[64];
        snprintf(bmp_path, sizeof(bmp_path), "/run/reticleUi%u.bmp", (unsigned)e->item_index);
        if(e->name[0] != '\0') {
            (void)rename(e->name, bmp_path);
        }
        char lv_src[80];
        snprintf(lv_src, sizeof(lv_src), "A:%s", bmp_path);
        lv_image_set_src(img, lv_src);
        lv_obj_update_layout(box);
    }
}

static void on_osd_show_switch(void * user_ctx, const UiNotificationOsdShowSwitch * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.osd_all_on = (msg->all == 1);
    ctx->state.osd_datetime_on = (msg->datetime == 1);

    if(msg->all == 1) {
        lv_screen_load(ctx->views.main_screen);
    } else if(msg->all == 0) {
        lv_screen_load(ctx->views.status_bar.osd_off_screen);
    }

    if(ctx->views.status_bar.date_item != NULL) {
        lv_obj_set_hidden(ctx->views.status_bar.date_item, !ctx->state.osd_datetime_on);
    }
    if(ctx->views.status_bar.time_item != NULL) {
        lv_obj_set_hidden(ctx->views.status_bar.time_item, !ctx->state.osd_datetime_on);
    }
}

/* ---- 3. 视频 / 媒体 / 外设通知 ---- */
static void on_video_zoom(void * user_ctx, const UiNotificationVideoZoomInfo * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.zoom_value = msg->zoomValue;
    ctx->state.zoom_precision = msg->precision;
    zk_status_bar_set_zoom(&ctx->views.status_bar, msg->zoomValue, msg->precision);
    zk_reticle_refresh_calib_zoom(ctx);
}

static void on_video_freezing(void * user_ctx, const UiNotificationVideoOutputFreezing * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.freeze_on = (msg->state != 0U);
    zk_reticle_refresh_calib_freeze(ctx);
}

static void on_infrared_pseudo_color(void * user_ctx, const UiNotificationInfraredPseudoColorMode * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL || msg->mode >= 8U) return;

    ctx->state.pseudo_color = msg->mode;
    zk_menu_view_set_top_item(&ctx->views.menu,
                              ZK_TOP_IMAGE_MODE,
                              zk_pseudo_color_name(msg->mode));
    zk_status_bar_set_polarity(&ctx->views.status_bar, msg->mode);
}

static void on_capture_status(void * user_ctx, const UiNotificationCaptureStatus * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL || ctx->views.status_bar.snapshot_image == NULL) return;
    lv_obj_set_hidden(ctx->views.status_bar.snapshot_image, msg->action != 1U);
}

static void on_record_status(void * user_ctx, const UiNotificationRecordStatus * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    zk_status_bar_view_t * sb = &ctx->views.status_bar;
    if(sb->record_indicator == NULL || sb->record_time_label == NULL) return;

    if(msg->countUpTime < 0) {
        lv_obj_set_hidden(sb->record_indicator, true);
        ctx->state.recording_visible = false;
        return;
    }

    int hours = msg->countUpTime / 3600;
    int mins = (msg->countUpTime % 3600) / 60;
    int secs = msg->countUpTime % 60;
    lv_label_set_text_fmt(sb->record_time_label, "%02d:%02d:%02d", hours, mins, secs);
    if(!ctx->state.recording_visible) {
        lv_obj_set_hidden(sb->record_indicator, false);
        ctx->state.recording_visible = true;
    }
}

static void on_device_status(void * user_ctx, const UiNotificationDeviceStatus * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.wifi_on = (msg->wifi == 1U);
    ctx->state.bluetooth_on = (msg->bluetooth == 1U);
    zk_row_switch_set_checked(&ctx->views.menu.row_wifi, ctx->state.wifi_on);
    zk_row_switch_set_checked(&ctx->views.menu.row_bluetooth, ctx->state.bluetooth_on);
    zk_status_bar_set_wifi(&ctx->views.status_bar, ctx->state.wifi_on);
}

static void on_self_test(void * user_ctx, const UiNotificationPeripheralSelfTestInfo * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    for(uint32_t i = 0; i < ZK_SELF_TEST_ITEMS; i++) {
        ctx->state.self_test_items[i] = (msg->selfItem[i] < 3U) ? msg->selfItem[i] : 0U;
    }
    zk_self_test_view_apply_states(&ctx->views.self_test, ctx->state.self_test_items);

    if(msg->selfCheckState != 1U) return;

    int sum = 0;
    for(uint32_t i = 0; i < ZK_SELF_TEST_ITEMS; i++) {
        sum += (int)ctx->state.self_test_items[i];
    }

    if(sum == 7) {
        if(ctx->self_test_timer != NULL) {
            lv_timer_delete(ctx->self_test_timer);
            ctx->self_test_timer = NULL;
        }
        ctx->self_test_timer = lv_timer_create(self_test_auto_pass_cb, 1000, ctx);
    } else {
        lv_obj_set_hidden(ctx->views.self_test.confirm_label, false);
        if(lv_screen_active() != ctx->views.self_test.screen) {
            lv_screen_load(ctx->views.self_test.screen);
        }
        (void)ui_popup_stack_push(&ctx->views.popup_stack, &ctx->views.self_test.popup);
    }

    if(ctx->views.status_bar.sd_icon != NULL) {
        lv_obj_set_style_image_recolor_opa(ctx->views.status_bar.sd_icon,
                                           ctx->state.self_test_items[2] == 1U ? LV_OPA_100 : LV_OPA_0,
                                           LV_PART_MAIN);
    }
}

static void on_peripheral_realtime(void * user_ctx, const UiNotificationPeripheralRealTimeInfo * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    if(ctx->views.status_bar.sd_label != NULL) {
        lv_label_set_text_fmt(ctx->views.status_bar.sd_label, "%.1fG", (double)msg->sdAvailableGB);
    }
    zk_status_bar_set_battery(&ctx->views.status_bar, 0U, 0U, msg->batteryPercent);
}

static void on_bad_pixel_threshold(void * user_ctx, const UiNotificationInfraredBadPixelThreshold * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.bad_pixel_min = msg->minValue;
    ctx->state.bad_pixel_threshold = msg->defaultValue;
    ctx->state.bad_pixel_max = msg->maxValue;
    lv_label_set_text_fmt(ctx->views.menu.bp_threshold.value_label, "%u", (unsigned)msg->defaultValue);
}

static void on_bad_pixel_count(void * user_ctx, const UiNotificationInfraredBadPixelCount * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.bad_pixel_count = msg->badPixelCount;
    lv_label_set_text_fmt(ctx->views.menu.bp_count.value_label, "%u", (unsigned)msg->badPixelCount);
}

static void on_hot_pixel_correction(void * user_ctx, const UiNotificationInfraredHotPixelRepairCorrection * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.hot_pixel_correction = msg->value;
    lv_label_set_text_fmt(ctx->views.menu.hp_correction.value_label, "%u", (unsigned)msg->value);
}

static void on_compass_data(void * user_ctx, const UiNotificationCompassData * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    zk_attitude_update(&ctx->views.attitude, msg->yaw, msg->roll, msg->pitch);
}

static void on_magnetic_declination(void * user_ctx, const UiNotificationInitialMagneticDeclination * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    zk_declination_from_deg(&ctx->state.declination, msg->magneticDeclination, true);
    zk_dialogs_sync_declination_digits(&ctx->views.dialogs, &ctx->state.declination);
}

static void on_range_finder_status(void * user_ctx, const UiNotificationRangeFinderStatus * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    zk_status_bar_view_t * sb = &ctx->views.status_bar;

    const char * suffix = (ctx->state.distance_unit == 0U) ? "M" : "Y";
    if(msg->state == 0U) {
        ctx->state.rangefinder_on = false;
        ctx->state.range_continuous_on = false;
        zk_row_switch_set_checked(&m->lrf_switch, false);
        zk_row_switch_set_checked(&m->lrf_continuous, false);
        zk_menu_view_set_top_item(m, ZK_TOP_LRF, "OFF");
        lv_obj_set_hidden(sb->range_readout, true);
        lv_obj_set_hidden(sb->osd_off_range_box, true);
    } else if(msg->state == 1U) {
        ctx->state.rangefinder_on = true;
        zk_row_switch_set_checked(&m->lrf_switch, true);
        zk_menu_view_set_top_item(m, ZK_TOP_LRF, "ON");
        lv_label_set_text_fmt(sb->range_label, "----%s", suffix);
        lv_label_set_text_fmt(sb->osd_off_range_label, "----%s", suffix);
        lv_obj_set_hidden(sb->range_readout, false);
        lv_obj_set_hidden(sb->osd_off_range_box, false);
    }
}

static void on_range_data(void * user_ctx, const UiNotificationRangeData * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    zk_status_bar_set_range(&ctx->views.status_bar,
                            msg->targetCount,
                            msg->firstDistance,
                            ctx->state.distance_unit);
}

/* ---- 4. 响应适配 ---- */
static void on_rsp_get_app_version(void * user_ctx, const ui_ipc_version_info_t * info)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || info == NULL || info->result != 0U) return;
    zk_settings_show_app_version(ctx, info->version);
}

static void on_rsp_get_wifi_info(void * user_ctx, const ui_ipc_wifi_info_t * info)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || info == NULL || info->result != 0U) return;
    zk_settings_show_wifi_info(ctx, info);
}

static void on_rsp_get_user_common_config(void * user_ctx, const UiResponseGetUserCommonConfig * res)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || res == NULL || res->result != 0U) return;
    zk_settings_apply_user_common(ctx, res);
}

static void on_rsp_get_user_media_config(void * user_ctx, const UiResponseGetUserMediaConfig * res)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || res == NULL || res->result != 0U) return;
    zk_settings_apply_user_media(ctx, res);
}

static void on_rsp_set_reticle_common_config(void * user_ctx, const UiResponseSetReticleCommonConfig * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_common_config(res);
}

static void on_rsp_weapon_set_reticle_style(void * user_ctx, const UiResponseWeaponSetReticleStyle * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_style(res);
}

static void on_rsp_weapon_set_reticle_color(void * user_ctx, const UiResponseWeaponSetReticleColor * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_color(res);
}

static void on_rsp_weapon_set_reticle_brightness(void * user_ctx, const UiResponseWeaponSetReticleBrightness * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_brightness(res);
}

static void on_rsp_weapon_save_config(void * user_ctx, const UiResponseWeaponSaveConfig * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_save_config(res);
}

static void on_rsp_weapon_mark_config_operate(void * user_ctx, const UiResponseWeaponMarkConfigOperate * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_mark_config_operate(res);
}

static void on_rsp_weapon_set_default_shoot_distance(void * user_ctx, const UiResponseWeaponSetDefaultShootDistance * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_default_distance(res);
}

static void on_rsp_weapon_operate_shoot_distance(void * user_ctx, const UiResponseWeaponOperateShootDistance * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_operate_distance(res);
}

static void on_rsp_weapon_set_shoot_position(void * user_ctx, const UiResponseWeaponSetShootPosition * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_shoot_position(res);
}

static void on_rsp_weapon_set_shoot_zero(void * user_ctx, const UiResponseWeaponSetShootZero * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_shoot_zero(res);
}

static void on_rsp_get_media_list(void * user_ctx, const ui_ipc_media_list_t * list)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_file_list(list);
}

static void on_rsp_delete_media(void * user_ctx, const UiResponseDeleteMediaFile * res)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_delete(res);
}

static void on_rsp_play_media(void * user_ctx, const UiResponsePlayMediaFile * res)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_play(res);
}

static void on_rsp_stop_media_play(void * user_ctx, const UiResponseStopMediaFilePlay * res)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_stop(res);
}

void zk_ipc_bridge_init(zk_app_ctx_t * ctx)
{
    ui_ipc_handlers_t h;
    memset(&h, 0, sizeof(h));

    h.notify.on_device_init_config    = on_device_init_config;
    h.notify.on_resource_path         = on_resource_path;
    h.notify.on_key_event             = on_key_event;
    h.notify.on_main_menu_operate     = on_main_menu_operate;
    h.notify.on_dialog_box_display    = on_dialog_box_display;
    h.notify.on_reticle_overall       = on_reticle_overall;
    h.notify.on_reticle_info_update   = on_reticle_info_update;
    h.notify.on_osd_show_switch       = on_osd_show_switch;
    h.notify.on_video_zoom            = on_video_zoom;
    h.notify.on_video_freezing        = on_video_freezing;
    h.notify.on_infrared_pseudo_color = on_infrared_pseudo_color;
    h.notify.on_capture_status        = on_capture_status;
    h.notify.on_record_status         = on_record_status;
    h.notify.on_device_status         = on_device_status;
    h.notify.on_self_test             = on_self_test;
    h.notify.on_peripheral_realtime   = on_peripheral_realtime;
    h.notify.on_bad_pixel_threshold   = on_bad_pixel_threshold;
    h.notify.on_bad_pixel_count       = on_bad_pixel_count;
    h.notify.on_hot_pixel_correction  = on_hot_pixel_correction;
    h.notify.on_compass_data          = on_compass_data;
    h.notify.on_magnetic_declination  = on_magnetic_declination;
    h.notify.on_range_finder_status   = on_range_finder_status;
    h.notify.on_range_data            = on_range_data;

    h.response.on_get_app_version                   = on_rsp_get_app_version;
    h.response.on_get_wifi_info                     = on_rsp_get_wifi_info;
    h.response.on_get_user_common_config            = on_rsp_get_user_common_config;
    h.response.on_get_user_media_config             = on_rsp_get_user_media_config;
    h.response.on_set_reticle_common_config         = on_rsp_set_reticle_common_config;
    h.response.on_weapon_set_reticle_style          = on_rsp_weapon_set_reticle_style;
    h.response.on_weapon_set_reticle_color          = on_rsp_weapon_set_reticle_color;
    h.response.on_weapon_set_reticle_brightness     = on_rsp_weapon_set_reticle_brightness;
    h.response.on_weapon_save_config                = on_rsp_weapon_save_config;
    h.response.on_weapon_mark_config_operate        = on_rsp_weapon_mark_config_operate;
    h.response.on_weapon_set_default_shoot_distance = on_rsp_weapon_set_default_shoot_distance;
    h.response.on_weapon_operate_shoot_distance     = on_rsp_weapon_operate_shoot_distance;
    h.response.on_weapon_set_shoot_position         = on_rsp_weapon_set_shoot_position;
    h.response.on_weapon_set_shoot_zero             = on_rsp_weapon_set_shoot_zero;
    h.response.on_get_media_list                    = on_rsp_get_media_list;
    h.response.on_delete_media                      = on_rsp_delete_media;
    h.response.on_play_media                        = on_rsp_play_media;
    h.response.on_stop_media_play                   = on_rsp_stop_media_play;

    ui_ipc_register_handlers(&h, ctx);
}

void zk_ipc_bridge_deinit(zk_app_ctx_t * ctx)
{
    if(ctx != NULL && ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    ui_ipc_register_handlers(NULL, NULL);
}

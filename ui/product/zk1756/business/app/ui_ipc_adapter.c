//
// zk1756 —— IPC 产品适配器
//
// 共享 IPC 层只负责协议解析与 g_app 状态更新，然后把语义事件发到这里。
// 控件名、页面、菜单、弹窗、分划板模型都属于产品，因此全部在本文件实现。
//

#include "ui.h"
#include "ui/core/app_state.h"
#include "ui/core/language_manager.h"
#include "ui/ipc/product_port.h"

#include "business/menu/navigation/event_registry.h"
#include "business/menu/builder/builder.h"
#include "business/menu/navigation/visibility.h"
#include "business/reticle/reticle_feature.h"
#include "business/reticle/reticle_model.h"

#include <stdio.h>
#include <string.h>

#define YARDS_PER_METER 1.09361f

static lv_timer_t * s_self_timer;

static void self_timer_cb(lv_timer_t * timer)
{
    (void)timer;
    if(ui_main_page != NULL) {
        lv_disp_load_scr(ui_main_page);
    }
    if(s_self_timer != NULL) {
        lv_timer_delete(s_self_timer);
        s_self_timer = NULL;
    }
}

static void set_magnetic_digit(lv_obj_t * component, const char * text)
{
    if(component == NULL) return;
    lv_obj_t * label = ui_comp_get_child(component, UI_COMP_NUM_PANELNUM_LABEL);
    if(label != NULL) lv_label_set_text(label, text);
}

static void on_initial_declination(void)
{
    const app_magnetic_t * m = &g_app.mag_state;
    char text[8];

    lv_snprintf(text, sizeof(text), "%c", m->sign);
    set_magnetic_digit(ui_number_digit1, text);
    lv_snprintf(text, sizeof(text), "%d", m->deg_hundreds);
    set_magnetic_digit(ui_number_digit2, text);
    lv_snprintf(text, sizeof(text), "%d", m->deg_tens);
    set_magnetic_digit(ui_number_digit3, text);
    lv_snprintf(text, sizeof(text), "%d", m->deg_ones);
    set_magnetic_digit(ui_number_digit4, text);
    lv_snprintf(text, sizeof(text), "%d", m->frac_tenths);
    set_magnetic_digit(ui_number_digit5, text);
    lv_snprintf(text, sizeof(text), "%d", m->frac_hundredths);
    set_magnetic_digit(ui_number_digit6, text);
}

static void on_self_test(const UiNotificationPeripheralSelfTestInfo * self_check)
{
    if(ui_self_check_page == NULL || ui_self_check_item_labels[0] == NULL) {
        LV_LOG_WARN("[SELFTEST][DROP] self-check screen is not initialized");
        return;
    }

    for(int i = 0; i < SELF_ITEM_NUM; i++) {
        ROE_U8 state = self_check->selfItem[i];
        if(state >= 3U) state = 0;
        lv_obj_t * label = ui_self_check_item_labels[i];
        if(label == NULL) continue;
        ui_app_set_text(label, self_info[state]);
        lv_obj_set_style_text_color(label,
                                    lv_color_hex(state == 2 ? 0xFF3B30 : 0xFFFFFF),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    if(self_check->selfCheckState != 1) return;

    int sum = 0;
    for(int i = 0; i < SELF_ITEM_NUM; i++) {
        ROE_U8 state = self_check->selfItem[i];
        sum += (state < 3U) ? state : 0;
    }

    if(sum == 7) {
        if(s_self_timer != NULL) {
            lv_timer_delete(s_self_timer);
            s_self_timer = NULL;
        }
        s_self_timer = lv_timer_create(self_timer_cb, 1000, NULL);
    } else {
        if(ui_self_check_confirm_label != NULL) {
            lv_obj_set_hidden(ui_self_check_confirm_label, false);
        }
        if(lv_screen_active() != ui_self_check_page) {
            lv_screen_load(ui_self_check_page);
        }
        popup_stack_push(&g_popup_stack, &g_popup_self);
    }

    if(ui_status_sd_icon != NULL) {
        lv_obj_set_style_image_recolor_opa(ui_status_sd_icon,
                                          self_check->selfItem[2] == 1 ? LV_OPA_100 : LV_OPA_0,
                                          LV_PART_MAIN);
    }
}

static void on_peripheral_realtime(const UiNotificationPeripheralRealTimeInfo * info)
{
    if(ui_status_sd_label != NULL) {
        lv_label_set_text_fmt(ui_status_sd_label, "%.1fG", info->sdAvailableGB);
    }
    if(ui_status_battery_icon == NULL) return;

    if(info->batteryPercent >= 75) {
        lv_image_set_src(ui_status_battery_icon, IMAGES_PATH "Battery4.png");
    } else if(info->batteryPercent >= 50) {
        lv_image_set_src(ui_status_battery_icon, IMAGES_PATH "Battery3.png");
    } else if(info->batteryPercent >= 25) {
        lv_image_set_src(ui_status_battery_icon, IMAGES_PATH "Battery2.png");
    } else {
        lv_image_set_src(ui_status_battery_icon, IMAGES_PATH "Battery1.png");
    }
}

static ui_ipc_product_action_t on_dialog_display(const UiNotificationDialogBoxDisplay * dialog)
{
    if(dialog->dialogType == 0) {
        if(dialog->option == 0) {
            if(&g_popup_self == popup_stack_get_top(&g_popup_stack)) {
                lv_disp_load_scr(ui_main_page);
            }
            popup_stack_pop(&g_popup_stack);
            if(popup_stack_depth(&g_popup_stack) == 0) {
                return UI_IPC_PRODUCT_ACTION_SEND_EXIT_DIALOG;
            }
        } else if(dialog->option == 1) {
            int depth = popup_stack_depth(&g_popup_stack);
            for(int i = 0; i < depth; i++) {
                if(&g_popup_self == popup_stack_get_top(&g_popup_stack)) {
                    lv_disp_load_scr(ui_main_page);
                }
                popup_stack_pop(&g_popup_stack);
            }
            return UI_IPC_PRODUCT_ACTION_SEND_EXIT_DIALOG;
        }
    } else if(dialog->dialogType == 2) {
        popup_stack_push(&g_popup_stack, &g_popup_poweroff);
    }
    return UI_IPC_PRODUCT_ACTION_NONE;
}

static void on_main_menu(const UiNotificationMainMenuOperate * menu)
{
    if(menu->action == 0) {
        if(menu->option == 0) {
            lv_port_indev_simulate_key(3); /* ESC */
        } else if(menu->option == 1) {
            menu_hide_all();
        }
    } else if(menu->action == 1) {
        menu_show_top_page1();
    }
}

static void on_key_event(const UiNotificationKeyEventInfo * key)
{
    if(key->inMenu != 1) return;
    ui_keypad_inject_ipc(key->keyCode);
}

static void on_reticle_overall(const UiNotificationReticleOverallInfo * info)
{
    reticle_cfg_t * cfg = reticle_model_cfg();
    if(cfg == NULL) return;

    cfg->gun_count = info->weaponTypeCount ? info->weaponTypeCount : 1;
    cfg->style_count = info->reticleTypeCount ? info->reticleTypeCount : 1;
    cfg->color_count = info->colorCount ? info->colorCount : 1;
    if(cfg->gun_count > RETICLE_GUN_COUNT) cfg->gun_count = RETICLE_GUN_COUNT;
    cfg->visible = !!info->displaySwitch;
    cfg->rotate = !!info->rotateSwitch;
    cfg->ballistic = !!info->ballisticSwitch;
    ui_set_rowswitch_checked(ui_rowballistic, cfg->ballistic);

    cfg->cur_gun = (info->currentWeaponIndex > 0) ? (uint8_t)(info->currentWeaponIndex - 1) : 0;
    if(cfg->cur_gun >= RETICLE_GUN_COUNT) cfg->cur_gun = 0;
    if(ui_status_gun_label != NULL) {
        lv_label_set_text_fmt(ui_status_gun_label, "G%d", cfg->cur_gun + 1);
    }

    reticle_gun_cfg_t * gun_cfg = &cfg->guns[cfg->cur_gun];
    gun_cfg->default_idx = (info->defaultDistanceIndex > 0)
                               ? (uint8_t)(info->defaultDistanceIndex - 1)
                               : 0;
    if(gun_cfg->count == 0) gun_cfg->count = 1;
    if(gun_cfg->default_idx >= RETICLE_MAX_DISTANCE_ITEMS) gun_cfg->default_idx = 0;
    if(gun_cfg->default_idx >= gun_cfg->count) {
        gun_cfg->count = (uint8_t)(gun_cfg->default_idx + 1);
    }
    if(gun_cfg->count > RETICLE_MAX_DISTANCE_ITEMS) gun_cfg->count = RETICLE_MAX_DISTANCE_ITEMS;

    gun_cfg->items[gun_cfg->default_idx].tag_idx = gun_cfg->default_idx;
    gun_cfg->items[gun_cfg->default_idx].dist = info->defaultDistance;
    if(ui_status_distance_label != NULL) {
        lv_label_set_text_fmt(ui_status_distance_label, "%d",
                              gun_cfg->items[gun_cfg->default_idx].dist);
    }
}

static void on_reticle_entry(const ui_ipc_reticle_entry_view_t * view)
{
    if(view->item_index >= UI_MAX_DIVIDING_PLATES_NUM) return;
    if(ui_reticle_overlay_boxes[view->item_index] == NULL ||
       ui_reticle_overlay_images[view->item_index] == NULL) {
        return;
    }

    lv_obj_t * box = ui_reticle_overlay_boxes[view->item_index];
    if(view->state == 0) {
        lv_obj_set_hidden(box, true);
        return;
    }

    lv_obj_set_hidden(box, false);
    lv_obj_set_width(box, view->cutting_width);
    lv_obj_set_height(box, view->cutting_height);
    lv_obj_set_pos(box, view->display_x + view->cutting_x, view->display_y + view->cutting_y);
    lv_obj_set_pos(ui_reticle_overlay_images[view->item_index],
                   -view->cutting_x, -view->cutting_y);

    char image_name[64];
    snprintf(image_name, sizeof(image_name), "/run/reticleUi%u.bmp", (unsigned)view->item_index);
    if(view->name[0] != '\0') {
        rename(view->name, image_name);
    }
    char source[80];
    snprintf(source, sizeof(source), "A:%s", image_name);
    lv_image_set_src(ui_reticle_overlay_images[view->item_index], source);
    lv_obj_update_layout(box);
}

static void on_range_data(const UiNotificationRangeData * data)
{
    if(ui_range_readout_label == NULL || ui_temp_distance_label == NULL) return;

    if(data->targetCount != 0) {
        if(g_app.ui.distance_unit_item.index == TARGET_UNIT_METER) {
            lv_label_set_text_fmt(ui_range_readout_label, "%.1fM", data->firstDistance);
            lv_label_set_text_fmt(ui_temp_distance_label, "%.1fM", data->firstDistance);
        } else {
            float yards = data->firstDistance * YARDS_PER_METER;
            lv_label_set_text_fmt(ui_range_readout_label, "%.1fY", yards);
            lv_label_set_text_fmt(ui_temp_distance_label, "%.1fY", yards);
        }
    } else {
        const char * suffix = (g_app.ui.distance_unit_item.index == 0) ? "M" : "Y";
        lv_label_set_text_fmt(ui_range_readout_label, "----%s", suffix);
        lv_label_set_text_fmt(ui_temp_distance_label, "----%s", suffix);
    }
}

static void on_capture_status(const UiNotificationCaptureStatus * status)
{
    if(ui_snapshot_image == NULL) return;
    lv_obj_set_hidden(ui_snapshot_image, status->action != 1);
}

static void on_record_status(const UiNotificationRecordStatus * status)
{
    static int hidden_flag;
    if(ui_record_indicator == NULL || ui_record_time_label == NULL) return;

    if(status->countUpTime < 0) {
        lv_obj_set_hidden(ui_record_indicator, true);
        hidden_flag = 0;
        return;
    }

    int hours = status->countUpTime / 3600;
    int mins = status->countUpTime % 3600 / 60;
    int secs = status->countUpTime % 60;
    lv_label_set_text_fmt(ui_record_time_label, "%02d:%02d:%02d", hours, mins, secs);
    if(hidden_flag == 0) {
        lv_obj_set_hidden(ui_record_indicator, false);
        hidden_flag = 1;
    }
}

static void on_video_zoom(void)
{
    if(ui_status_zoom_label != NULL) {
        lv_label_set_text_fmt(ui_status_zoom_label, "%.*fX",
                              g_app.video.zoom.precision, g_app.video.zoom.zoomValue);
    }
    if(ui_calibration_row_digital_zoom != NULL) {
        lv_obj_t * label = ui_comp_get_child(ui_calibration_row_digital_zoom,
                                             UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
        if(label != NULL) {
            lv_label_set_text_fmt(label, "%.*f",
                                  g_app.video.zoom.precision, g_app.video.zoom.zoomValue);
        }
    }
}

static void on_video_freezing(void)
{
    if(ui_calibration_row_freeze == NULL) return;
    lv_obj_t * sw = ui_comp_get_child(ui_calibration_row_freeze, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    if(sw == NULL) return;
    if(g_app.video.freeze_on) lv_obj_add_state(sw, LV_STATE_CHECKED);
    else lv_obj_clear_state(sw, LV_STATE_CHECKED);
    lv_obj_send_event(sw, LV_EVENT_VALUE_CHANGED, NULL);
}

static void on_rangefinder(const UiNotificationRangeFinderStatus * status)
{
    if(ui_lrf_row_switch == NULL || ui_lrf_row_continuous_measure == NULL ||
       ui_rowlrf == NULL || ui_range_readout == NULL ||
       ui_temp_distance_box == NULL || ui_range_readout_label == NULL ||
       ui_temp_distance_label == NULL) {
        return;
    }

    lv_obj_t * sw = ui_comp_get_child(ui_lrf_row_switch, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    lv_obj_t * menu_sw = ui_comp_get_child(ui_lrf_row_continuous_measure,
                                           UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    lv_obj_t * label = ui_comp_get_child(ui_rowlrf, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    if(sw == NULL || menu_sw == NULL || label == NULL) return;

    const char * suffix = (g_app.ui.distance_unit_item.index == 0) ? "M" : "Y";

    if(status->state == 0) {
        lv_obj_set_state(sw, LV_STATE_CHECKED, false);
        lv_obj_send_event(sw, LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_set_state(menu_sw, LV_STATE_CHECKED, false);
        lv_obj_send_event(menu_sw, LV_EVENT_VALUE_CHANGED, NULL);
        menu_row_set_item(MENU_ID_LRF, "OFF");
        lv_obj_set_hidden(ui_range_readout, true);
        lv_obj_set_hidden(ui_temp_distance_box, true);
    } else if(status->state == 1) {
        lv_obj_set_state(sw, LV_STATE_CHECKED, true);
        lv_obj_send_event(sw, LV_EVENT_VALUE_CHANGED, NULL);
        menu_row_set_item(MENU_ID_LRF, "ON");
        lv_label_set_text_fmt(ui_range_readout_label, "----%s", suffix);
        lv_label_set_text_fmt(ui_temp_distance_label, "----%s", suffix);
        lv_obj_set_hidden(ui_range_readout, false);
        lv_obj_set_hidden(ui_temp_distance_box, false);
    }
}

static void on_osd_switch(void)
{
    if(ui_status_date_item == NULL || ui_status_time_item == NULL) return;

    if(g_app.video.osd.all == 1) lv_screen_load(ui_main_page);
    else if(g_app.video.osd.all == 0) lv_screen_load(ui_temp_page);

    bool show_datetime = (g_app.video.osd.datetime == 1);
    lv_obj_set_hidden(ui_status_date_item, !show_datetime);
    lv_obj_set_hidden(ui_status_time_item, !show_datetime);
}

static void on_device_status(void)
{
    if(ui_rowwifi != NULL && ui_status_wifi_icon != NULL) {
        lv_obj_t * sw = ui_comp_get_child(ui_rowwifi, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
        if(sw != NULL) {
            bool on = (g_app.video.device_switch.wifi == 1);
            lv_obj_set_state(sw, LV_STATE_CHECKED, on);
            lv_obj_send_event(sw, LV_EVENT_VALUE_CHANGED, NULL);
            lv_obj_set_style_image_recolor_opa(ui_status_wifi_icon,
                                              on ? LV_OPA_0 : LV_OPA_30, LV_PART_MAIN);
        }
    }

    if(ui_rowbluetooth != NULL) {
        lv_obj_t * sw = ui_comp_get_child(ui_rowbluetooth, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
        if(sw != NULL) {
            bool on = (g_app.video.device_switch.bluetooth == 1);
            lv_obj_set_state(sw, LV_STATE_CHECKED, on);
            lv_obj_send_event(sw, LV_EVENT_VALUE_CHANGED, NULL);
        }
    }
}

static void on_pseudo_color(void)
{
    if(ui_rowimagemode == NULL || ui_status_polarity_icon == NULL) return;

    lv_obj_t * label = ui_comp_get_child(ui_rowimagemode, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    if(label == NULL) return;

    static const char * const names[] = {
        "White Hot", "Black Hot", "Iron Red", "Desert Yellow",
        "Green Hot", "Red Hot", "Highlight", "Outline",
    };
    static const char * const icons[] = {
        IMAGES_PATH "HOT-W.png", IMAGES_PATH "HOT-B.png",
        IMAGES_PATH "HOT-I.png", IMAGES_PATH "HOT-Y.png",
        IMAGES_PATH "HOT-G.png", IMAGES_PATH "HOT-R.png",
        IMAGES_PATH "HOT-H.png", IMAGES_PATH "HOT-O.png",
    };

    uint8_t mode = g_app.video.mode;
    if(mode >= sizeof(names) / sizeof(names[0])) return;

    menu_row_set_item(MENU_ID_IMGMODE, names[mode]);
    lv_image_set_src(ui_status_polarity_icon, icons[mode]);
}

static void on_bad_pixel_threshold(void)
{
    if(ui_bad_pixel_threshold_row == NULL) return;
    lv_obj_t * label = ui_comp_get_child(ui_bad_pixel_threshold_row, UI_COMP_MCITEM_MCP2P1L2);
    if(label != NULL) lv_label_set_text_fmt(label, "%u", g_app.bad_point.threshold);
}

static void on_bad_pixel_count(void)
{
    if(ui_bad_pixel_count_row == NULL) return;
    lv_obj_t * label = ui_comp_get_child(ui_bad_pixel_count_row, UI_COMP_MCITEM_MCP2P1L2);
    if(label != NULL) lv_label_set_text_fmt(label, "%u", g_app.bad_point.bpnum);
}

static void on_hot_pixel_correction(const UiNotificationInfraredHotPixelRepairCorrection * correction)
{
    if(ui_hot_pixel_correction_row == NULL) return;
    lv_obj_t * label = ui_comp_get_child(ui_hot_pixel_correction_row, UI_COMP_MCITEM_MCP2P1L2);
    if(label != NULL) lv_label_set_text_fmt(label, "%u", (unsigned)correction->value);
}

static void on_wifi_info(const ui_ipc_wifi_info_t * wifi)
{
    ui_show_wifi_info_dialog(wifi->ssid, wifi->password, wifi->video_url);
}

static void on_app_version(const char * version)
{
    ui_show_app_version(version);
}

static ui_ipc_product_action_t product_event_handler(ui_ipc_product_event_t event,
                                                     const void * payload)
{
    switch(event) {
    case UI_IPC_PRODUCT_EVENT_INITIAL_DECLINATION:
        on_initial_declination();
        break;
    case UI_IPC_PRODUCT_EVENT_SELF_TEST:
        on_self_test((const UiNotificationPeripheralSelfTestInfo *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_COMPASS: {
        const UiNotificationCompassData * compass = (const UiNotificationCompassData *)payload;
        ui_attitude_scale_update(compass->yaw, compass->roll, compass->pitch);
        break;
    }
    case UI_IPC_PRODUCT_EVENT_PERIPHERAL_REALTIME:
        on_peripheral_realtime((const UiNotificationPeripheralRealTimeInfo *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_DIALOG_DISPLAY:
        return on_dialog_display((const UiNotificationDialogBoxDisplay *)payload);
    case UI_IPC_PRODUCT_EVENT_MAIN_MENU_OPERATE:
        on_main_menu((const UiNotificationMainMenuOperate *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_KEY_EVENT:
        on_key_event((const UiNotificationKeyEventInfo *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_RETICLE_OVERALL:
        on_reticle_overall((const UiNotificationReticleOverallInfo *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_BAD_PIXEL_THRESHOLD:
        on_bad_pixel_threshold();
        break;
    case UI_IPC_PRODUCT_EVENT_BAD_PIXEL_COUNT:
        on_bad_pixel_count();
        break;
    case UI_IPC_PRODUCT_EVENT_HOT_PIXEL_CORRECTION:
        on_hot_pixel_correction((const UiNotificationInfraredHotPixelRepairCorrection *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_RETICLE_ENTRY_UPDATE:
        on_reticle_entry((const ui_ipc_reticle_entry_view_t *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_RANGE_DATA:
        on_range_data((const UiNotificationRangeData *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_CAPTURE_STATUS:
        on_capture_status((const UiNotificationCaptureStatus *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_RECORD_STATUS:
        on_record_status((const UiNotificationRecordStatus *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_VIDEO_ZOOM:
        on_video_zoom();
        break;
    case UI_IPC_PRODUCT_EVENT_RANGEFINDER_STATUS:
        on_rangefinder((const UiNotificationRangeFinderStatus *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_VIDEO_FREEZING:
        on_video_freezing();
        break;
    case UI_IPC_PRODUCT_EVENT_OSD_SWITCH:
        on_osd_switch();
        break;
    case UI_IPC_PRODUCT_EVENT_DEVICE_STATUS:
        on_device_status();
        break;
    case UI_IPC_PRODUCT_EVENT_PSEUDO_COLOR:
        on_pseudo_color();
        break;
    case UI_IPC_PRODUCT_EVENT_WIFI_INFO:
        on_wifi_info((const ui_ipc_wifi_info_t *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_APP_VERSION:
        on_app_version((const char *)payload);
        break;
    case UI_IPC_PRODUCT_EVENT_RESOURCE_PATH:
    case UI_IPC_PRODUCT_EVENT_DEVICE_INIT_CONFIG:
        /* 主控可能在资源路径 / 初始化配置里下发翻译目录与语言号：
         * 仅在目录变更导致当前语言失效，或目标语言索引与当前已加载语言不一致时
         * 才重新加载并全量重译界面，避免重复通知引发无谓的磁盘 I/O 与全屏闪烁。 */
        if(LanguageManager_SyncFromResources() == 0) {
            int target = g_app.ui.language_item.index;
            if(LanguageManager_Current() != target && LanguageManager_Load(target) == 0) {
                LanguageManager_Relocalize();
            }
        }
        break;
    case UI_IPC_PRODUCT_EVENT_USER_COMMON_CONFIG:
        ui_apply_user_common_config();
        break;
    case UI_IPC_PRODUCT_EVENT_USER_MEDIA_CONFIG:
        ui_apply_user_media_config();
        break;
    default:
        break;
    }
    return UI_IPC_PRODUCT_ACTION_NONE;
}

void ui_ipc_adapter_init(void)
{
    ui_ipc_product_port_register(product_event_handler);
}

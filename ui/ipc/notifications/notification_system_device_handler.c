//
// Created by jinxing on 2026/3/2.
//

#include "ui.h"
#include "lvgl/lvgl.h"
#include "notification_handler.h"

#include "notification_types.h"
#include "request_sender.h"
#include "reticle_model.h"
#include "reticle_feature.h"
#include "event_registry.h"
#include <stdio.h>
#include <string.h>

static lv_timer_t * self_timer = NULL;

static void set_magnetic_label(lv_obj_t * component, const char * text)
{
    if(component == NULL || text == NULL) return;

    lv_obj_t * label = ui_comp_get_child(component, UI_COMP_NUM_PANELNUM_LABEL);
    if(label != NULL) {
        lv_label_set_text(label, text);
    }
}

static void
self_timer_cb(lv_timer_t * timer)
{
    (void)timer;
    if(ui_main_page != NULL) {
        lv_disp_load_scr(ui_main_page);
    }
    if(self_timer != NULL) {
        lv_timer_delete(self_timer);
        self_timer = NULL;
    }
}

ROE_S32 UiIpcHandleNotificationInitialMagneticDeclination(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationInitialMagneticDeclination * magneticDeclination =
        (UiNotificationInitialMagneticDeclination *)msgData;
    UI_STATE_DECLINATION.value_deg = magneticDeclination->magneticDeclination;
    float decl_value = UI_STATE_DECLINATION.value_deg;
    float abs_value = (decl_value < 0) ? -decl_value : decl_value;
    UI_STATE_DECLINATION.sign = (decl_value < 0) ? '-' : '+';
    UI_STATE_DECLINATION.deg_hundreds = (int)(abs_value / 100) % 10;
    UI_STATE_DECLINATION.deg_tens = (int)(abs_value / 10) % 10;
    UI_STATE_DECLINATION.deg_ones = (int)abs_value % 10;
    UI_STATE_DECLINATION.frac_tenths = (int)(abs_value * 10) % 10;
    UI_STATE_DECLINATION.frac_hundredths = (int)(abs_value * 100) % 10;
    char text[8];
    lv_snprintf(text, sizeof(text), "%c", UI_STATE_DECLINATION.sign);
    set_magnetic_label(ui_number_digit1, text);
    lv_snprintf(text, sizeof(text), "%d", UI_STATE_DECLINATION.deg_hundreds);
    set_magnetic_label(ui_number_digit2, text);
    lv_snprintf(text, sizeof(text), "%d", UI_STATE_DECLINATION.deg_tens);
    set_magnetic_label(ui_number_digit3, text);
    lv_snprintf(text, sizeof(text), "%d", UI_STATE_DECLINATION.deg_ones);
    set_magnetic_label(ui_number_digit4, text);
    lv_snprintf(text, sizeof(text), "%d", UI_STATE_DECLINATION.frac_tenths);
    set_magnetic_label(ui_number_digit5, text);
    lv_snprintf(text, sizeof(text), "%d", UI_STATE_DECLINATION.frac_hundredths);
    set_magnetic_label(ui_number_digit6, text);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationObserveMode(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[VIDEO][NTF] observe mode received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPeripheralSelfTestInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;

    UiNotificationPeripheralSelfTestInfo * self_check = (UiNotificationPeripheralSelfTestInfo *)msgData;
    if(ui_self_check_page == NULL || ui_self_check_item_labels[0] == NULL) {
        LV_LOG_WARN("[SELFTEST][DROP] self-check screen is not initialized");
        return ROE_FAILURE;
    }

    int sum = 0;
    LV_LOG_USER("selfCheck->selfCheckState = %d", self_check->selfCheckState);
    for(int item_idx = 0; item_idx < SELF_ITEM_NUM; item_idx++) {
        ROE_U8 state = self_check->selfItem[item_idx];
        if(state >= 3U) {
            LV_LOG_WARN("[SELFTEST][DROP] invalid item state index:%d value:%u", item_idx, (unsigned)state);
            state = 0;
        }
        if(ui_self_check_item_labels[item_idx] == NULL) continue;

        lv_label_set_text(ui_self_check_item_labels[item_idx], self_info[state]);
        LV_LOG_USER("selfCheck->selfItem[%d] = %d", item_idx, state);
        if(state == 2) {
            lv_obj_set_style_text_color(ui_self_check_item_labels[item_idx], lv_color_hex(0xFF3B30), LV_PART_MAIN | LV_STATE_DEFAULT);
        } else {
            lv_obj_set_style_text_color(ui_self_check_item_labels[item_idx], lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    if(self_check->selfCheckState == 1) {
        for(int item_idx = 0; item_idx < SELF_ITEM_NUM; item_idx++) {
            ROE_U8 state = self_check->selfItem[item_idx];
            sum += (state < 3U) ? state : 0;
        }

        if(sum == 7) {
            if(self_timer != NULL) {
                lv_timer_delete(self_timer);
                self_timer = NULL;
            }
            self_timer = lv_timer_create(self_timer_cb, 1000, NULL);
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
            if(self_check->selfItem[2] == 1) {
                lv_obj_set_style_image_recolor_opa(ui_status_sd_icon, LV_OPA_100, LV_PART_MAIN);
            } else {
                lv_obj_set_style_image_recolor_opa(ui_status_sd_icon, LV_OPA_0, LV_PART_MAIN);
            }
        }
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationCompassData(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationCompassData * compass = (UiNotificationCompassData *)msgData;
    ui_attitude_scale_update(compass->yaw, compass->roll, compass->pitch);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationGnssData(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[GNSS][NTF] position update received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPeripheralRealTimeInfo(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_status_sd_label == NULL || ui_status_battery_icon == NULL) return ROE_FAILURE;
    UiNotificationPeripheralRealTimeInfo * real_time_info = (UiNotificationPeripheralRealTimeInfo *)msgData;
    lv_label_set_text_fmt(ui_status_sd_label, "%.1fG", real_time_info->sdAvailableGB);

    if(real_time_info->batteryPercent >= 75) {
        lv_image_set_src(ui_status_battery_icon, IMAGES_PATH "Battery4.png");
    } else if(real_time_info->batteryPercent >= 50) {
        lv_image_set_src(ui_status_battery_icon, IMAGES_PATH "Battery3.png");
    } else if(real_time_info->batteryPercent >= 25) {
        lv_image_set_src(ui_status_battery_icon, IMAGES_PATH "Battery2.png");
    } else {
        lv_image_set_src(ui_status_battery_icon, IMAGES_PATH "Battery1.png");
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationCompassCalibrationScore(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[COMPASS][NTF] calibration score received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDialogBoxDisplay(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationDialogBoxDisplay * dialog = (UiNotificationDialogBoxDisplay *)msgData;
    LV_LOG_USER("dialog->dialogType:%d, dialog->option:%d", dialog->dialogType, dialog->option);
    if(dialog->dialogType == 0) {
        if(dialog->option == 0) {
            if(&g_popup_self == popup_stack_get_top(&g_popup_stack)) {
                lv_disp_load_scr(ui_main_page);
            }
            popup_stack_pop(&g_popup_stack);
            if(popup_stack_depth(&g_popup_stack) == 0) {
                UiIpcSendExitDialogBoxRequest(global_parameters.send_msg_queue_id);
            }
        } else if(dialog->option == 1) {
            int depth = popup_stack_depth(&g_popup_stack);
            for(int item_idx = 0; item_idx < depth; item_idx++) {
                if(&g_popup_self == popup_stack_get_top(&g_popup_stack)) {
                    lv_disp_load_scr(ui_main_page);
                }
                popup_stack_pop(&g_popup_stack);
            }
            UiIpcSendExitDialogBoxRequest(global_parameters.send_msg_queue_id);
        }
    } else if(dialog->dialogType == 2) {
        popup_stack_push(&g_popup_stack, &g_popup_poweroff);
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationMainMenuOperate(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationMainMenuOperate * menu = (UiNotificationMainMenuOperate *)msgData;
    LV_LOG_USER("menu->action:%d, menu->option:%d", menu->action, menu->option);
    if(menu->action == 0) {
        if(menu->option == 0) {
            g_my_keypad_btn_points[3] = 1;
        } else if(menu->option == 1) {
            menu_hide_all();
        }
    } else if(menu->action == 1) {
        menu_show_top_page1();
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationKeyEventInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationKeyEventInfo * menu_key = (UiNotificationKeyEventInfo *)msgData;
    if(menu_key->inMenu == 1) {
        // LV_LOG_USER("menuKey->keyCode:%d, menuKey->keyEvent:%d", menuKey->keyCode, menuKey->keyEvent);
        switch(menu_key->keyCode) {
        case 0:
            g_my_keypad_btn_points[2] = 1;
            break;
        case 1:
            g_my_keypad_btn_points[0] = 1;
            break;
        case 4:
            g_my_keypad_btn_points[1] = 1;
            break;
        default:
            break;
        }
    }
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationResourcePathInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationResourcePathInfo * path = (UiNotificationResourcePathInfo *)msgData;
    const ROE_U8 * data = path->pathData;
    char path_text[4][256] = {{0}};

    for(ROE_U8 item_idx = 0; item_idx < 4; item_idx++) {
        ROE_U8 path_len = *data++;
        ROE_SIZE copy_len = path_len;
        if(copy_len >= sizeof(path_text[item_idx])) {
            copy_len = sizeof(path_text[item_idx]) - 1U;
        }
        memcpy(path_text[item_idx], data, copy_len);
        path_text[item_idx][copy_len] = '\0';
        data += path_len;
    }
    LV_LOG_USER("resource paths: media=%s bitmap=%s handheld=%s calibration=%s",
                path_text[0],
                path_text[1],
                path_text[2],
                path_text[3]);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationReticleOverallInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationReticleOverallInfo * reticle_info = (UiNotificationReticleOverallInfo *)msgData;
    LV_LOG_USER(
        "[RETICLE][NTF][2.18 overall] gunCount=%u styleCount=%u colorCount=%u display=%u rotate=%u ballistic=%u curGun=%u maxDist=%u defaultDistanceIndex=%u defaultDistance=%u",
        (unsigned)reticle_info->weaponTypeCount,
        (unsigned)reticle_info->reticleTypeCount,
        (unsigned)reticle_info->colorCount,
        (unsigned)reticle_info->displaySwitch,
        (unsigned)reticle_info->rotateSwitch,
        (unsigned)reticle_info->ballisticSwitch,
        (unsigned)reticle_info->currentWeaponIndex,
        (unsigned)reticle_info->maxDistanceCount,
        (unsigned)reticle_info->defaultDistanceIndex,
        (unsigned)reticle_info->defaultDistance);
    reticle_cfg_t * cfg = reticle_model_cfg();
    if(!cfg) return ROE_FAILURE;

    cfg->gun_count = reticle_info->weaponTypeCount ? reticle_info->weaponTypeCount : 1;
    cfg->style_count = reticle_info->reticleTypeCount ? reticle_info->reticleTypeCount : 1;
    cfg->color_count = reticle_info->colorCount ? reticle_info->colorCount : 1;
    if(cfg->gun_count > RETICLE_GUN_COUNT) cfg->gun_count = RETICLE_GUN_COUNT;
    cfg->visible = !!reticle_info->displaySwitch;
    cfg->rotate = !!reticle_info->rotateSwitch;
    cfg->ballistic = !!reticle_info->ballisticSwitch;
    ui_set_rowswitch_checked(ui_rowballistic, cfg->ballistic);
    cfg->cur_gun = (reticle_info->currentWeaponIndex > 0) ? (uint8_t)(reticle_info->currentWeaponIndex - 1) : 0;
    if(cfg->cur_gun >= RETICLE_GUN_COUNT) cfg->cur_gun = 0;
    if(ui_status_gun_label != NULL) {
        lv_label_set_text_fmt(ui_status_gun_label, "G%d", cfg->cur_gun + 1);
    }
    reticle_gun_cfg_t * gun_cfg = &cfg->guns[cfg->cur_gun];
    if(reticle_info->defaultDistanceIndex > 0)
        gun_cfg->default_idx = (uint8_t)(reticle_info->defaultDistanceIndex - 1);
    else
        gun_cfg->default_idx = 0;

    if(gun_cfg->count == 0) gun_cfg->count = 1;
    if(gun_cfg->default_idx >= RETICLE_MAX_DISTANCE_ITEMS) gun_cfg->default_idx = 0;
    if(gun_cfg->default_idx >= gun_cfg->count) gun_cfg->count = (uint8_t)(gun_cfg->default_idx + 1);
    if(gun_cfg->count > RETICLE_MAX_DISTANCE_ITEMS) gun_cfg->count = RETICLE_MAX_DISTANCE_ITEMS;

    gun_cfg->items[gun_cfg->default_idx].tag_idx = gun_cfg->default_idx;
    gun_cfg->items[gun_cfg->default_idx].dist = reticle_info->defaultDistance;
    if(ui_status_distance_label != NULL) {
        lv_label_set_text_fmt(ui_status_distance_label, "%d", gun_cfg->items[gun_cfg->default_idx].dist);
    }
    /* 2.18 只更新概览模型，不在通知后立刻查询 3.62/3.66。 */
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPanTiltHorizontalAngle(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[PANTILT][NTF] horizontal angle received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPanTiltVerticalAngle(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[PANTILT][NTF] vertical angle received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPanTiltHorizontalRunningStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[PANTILT][NTF] horizontal running status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPanTiltVerticalRunningStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[PANTILT][NTF] vertical running status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDeviceAbility(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[DEVICE][NTF] capability received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredBadPixelThreshold(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_bad_pixel_threshold_row == NULL) return ROE_FAILURE;
    UiNotificationInfraredBadPixelThreshold * bad_pixel_threshold = (UiNotificationInfraredBadPixelThreshold *)msgData;
    g_app.bad_point.threshold = bad_pixel_threshold->defaultValue;
    g_app.bad_point.threshold_max = bad_pixel_threshold->maxValue;
    g_app.bad_point.threshold_min = bad_pixel_threshold->minValue;

    lv_obj_t * threshold_label = ui_comp_get_child(ui_bad_pixel_threshold_row, UI_COMP_MCITEM_MCP2P1L2);
    if(threshold_label == NULL) {
        LV_LOG_WARN("[INFRARED][NTF] bad-pixel threshold control is not initialized");
        return ROE_FAILURE;
    }
    lv_label_set_text_fmt(threshold_label, "%u", g_app.bad_point.threshold);
    LV_LOG_USER("[INFRARED][NTF] threshold:%u, threshold_max:%u, threshold_min:%u",
                g_app.bad_point.threshold,
                g_app.bad_point.threshold_max,
                g_app.bad_point.threshold_min);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredBadPixelCount(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_bad_pixel_count_row == NULL) return ROE_FAILURE;
    UiNotificationInfraredBadPixelCount * badPixelCount = (UiNotificationInfraredBadPixelCount *)msgData;
    g_app.bad_point.bpnum = badPixelCount->badPixelCount;
    lv_obj_t * count_label = ui_comp_get_child(ui_bad_pixel_count_row, UI_COMP_MCITEM_MCP2P1L2);
    if(count_label == NULL) {
        LV_LOG_WARN("[INFRARED][NTF] bad-pixel count control is not initialized");
        return ROE_FAILURE;
    }
    lv_label_set_text_fmt(count_label, "%u", g_app.bad_point.bpnum);
    LV_LOG_USER("bpnum:%d", g_app.bad_point.bpnum);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationDeviceInitConfig(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationDeviceInitConfig * init_config = (UiNotificationDeviceInitConfig *)msgData;
    if(init_config->language >= (ROE_U8)g_app.ui.language_item.count) return ROE_FAILURE;
    g_app.ui.language_item.index = init_config->language;
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPeripheralBatteryInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[DEVICE][NTF] battery status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationPanTiltOperateInfo(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[PANTILT][NTF] control status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationMainDisplayStatus(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    LV_LOG_USER("[DISPLAY][NTF] OLED status received");
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationInfraredHotPixelRepairCorrection(ROE_U8 * msgData)
{
    if(msgData == NULL || ui_hot_pixel_correction_row == NULL) return ROE_FAILURE;
    UiNotificationInfraredHotPixelRepairCorrection * correction =
        (UiNotificationInfraredHotPixelRepairCorrection *)msgData;
    lv_obj_t * label = ui_comp_get_child(ui_hot_pixel_correction_row, UI_COMP_MCITEM_MCP2P1L2);
    if(label == NULL) {
        LV_LOG_WARN("[INFRARED][NTF] hot-pixel correction control is not initialized");
        return ROE_FAILURE;
    }
    lv_label_set_text_fmt(label, "%u", (unsigned)correction->value);
    LV_LOG_USER("[INFRARED][NTF] hot pixel correction value:%u", (unsigned)correction->value);
    return ROE_SUCCESS;
}

ROE_S32 UiIpcHandleNotificationReticleInfoUpdate(ROE_U8 * msgData)
{
    if(msgData == NULL) return ROE_FAILURE;
    UiNotificationReticleInfoUpdate * reticle_update = (UiNotificationReticleInfoUpdate *)msgData;
    UiReticleEntry * reticle_entries[UI_MAX_DIVIDING_PLATES_NUM];

    ROE_S8 reticleCount = reticle_update->reticleCount;
    ROE_U8 * data_ptr = reticle_update->reticleData;
    const char * image_name[UI_MAX_DIVIDING_PLATES_NUM] = {
        "/run/reticleUi0.bmp", "/run/reticleUi1.bmp", "/run/reticleUi2.bmp"
    };
    char name[256];
    char log_name[256];

    if(reticleCount < 0) {
        LV_LOG_WARN("[RETICLE][NTF] invalid reticle count:%d", reticleCount);
        return ROE_FAILURE;
    }
    if(reticleCount > UI_MAX_DIVIDING_PLATES_NUM) {
        reticleCount = UI_MAX_DIVIDING_PLATES_NUM;
    }

    for(ROE_S8 item_idx = 0; item_idx < reticleCount; item_idx++) {
        reticle_entries[item_idx] = (UiReticleEntry *)data_ptr;
        data_ptr += sizeof(UiReticleEntry) + reticle_entries[item_idx]->nameLength;

        ROE_SIZE log_nameLen = reticle_entries[item_idx]->nameLength;
        if(log_nameLen >= sizeof(log_name)) {
            log_nameLen = sizeof(log_name) - 1U;
        }
        memcpy(log_name, reticle_entries[item_idx]->name, log_nameLen);
        log_name[log_nameLen] = '\0';

        LV_LOG_USER(
            "state:%d, width:%d, height:%d, displayX:%d, displayY:%d, cuttingX:%d, cuttingY:%d, cuttingWidth:%d, cuttingHeight:%d, nameLength:%d, name:%s",
            reticle_entries[item_idx]->state,
            reticle_entries[item_idx]->width,
            reticle_entries[item_idx]->height,
            reticle_entries[item_idx]->displayX,
            reticle_entries[item_idx]->displayY,
            reticle_entries[item_idx]->cuttingX,
            reticle_entries[item_idx]->cuttingY,
            reticle_entries[item_idx]->cuttingWidth,
            reticle_entries[item_idx]->cuttingHeight,
            reticle_entries[item_idx]->nameLength,
            log_name);

        /* -1 means unchanged. Do not resize or reload its image. */
        if(reticle_entries[item_idx]->state == -1) {
            continue;
        }
        if(reticle_entries[item_idx]->state != 0 && reticle_entries[item_idx]->state != 1) {
            continue;
        }

        /* Keep the latest state while the playback page is active. */
        g_app.reticle_state[item_idx] = reticle_entries[item_idx]->state;
        if(g_app.play_page_flag != 0) {
            continue;
        }

        if(ui_reticle_overlay_boxes[item_idx] == NULL || ui_reticle_overlay_images[item_idx] == NULL) {
            LV_LOG_WARN("[RETICLE][NTF] reticle controls are not initialized index:%d", item_idx);
            continue;
        }

        if(reticle_entries[item_idx]->state == 0) {
            lv_obj_set_hidden(ui_reticle_overlay_boxes[item_idx], true);
            continue;
        }

        lv_obj_set_hidden(ui_reticle_overlay_boxes[item_idx], false);
        lv_obj_set_width(ui_reticle_overlay_boxes[item_idx], reticle_entries[item_idx]->cuttingWidth);
        lv_obj_set_height(ui_reticle_overlay_boxes[item_idx], reticle_entries[item_idx]->cuttingHeight);
        lv_obj_set_pos(ui_reticle_overlay_boxes[item_idx],
                       reticle_entries[item_idx]->displayX + reticle_entries[item_idx]->cuttingX,
                       reticle_entries[item_idx]->displayY + reticle_entries[item_idx]->cuttingY);
        lv_obj_set_pos(ui_reticle_overlay_images[item_idx],
                       -reticle_entries[item_idx]->cuttingX,
                       -reticle_entries[item_idx]->cuttingY);
        char source_name[256] = {0};
        ROE_SIZE nameLength = reticle_entries[item_idx]->nameLength;
        if(nameLength >= sizeof(source_name)) {
            nameLength = sizeof(source_name) - 1U;
        }
        memcpy(source_name, reticle_entries[item_idx]->name, nameLength);
        source_name[nameLength] = '\0';
        if(source_name[0] != '\0') {
            rename(source_name, image_name[item_idx]);
        }
        lv_memset(name, 0, 256);
        snprintf(name, sizeof(name), "A:%s", image_name[item_idx]);
        lv_image_set_src(ui_reticle_overlay_images[item_idx], name);
        lv_obj_update_layout(ui_reticle_overlay_boxes[item_idx]);
    }

    return ROE_SUCCESS;
}

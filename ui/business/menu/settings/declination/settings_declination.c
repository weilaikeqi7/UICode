//
// Created by jinxing on 2026/1/8.
//

#include "menu_event_registry.h"
#include "menu_event_internal.h"
#include "ui_ipc_request_sender.h"
#include "reticle_model.h"
#include "menu_event_bind.h"
#include "menu_layout.h"

static UiRequestInfraredBadPixelOperate infrared_bad_pixel_operate;

void ui_event_standby_return(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_standby_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_standby_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_compass_calib_start(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
            menu_show_compass_calib_dialog();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_compass_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_compass_calib_declination(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
            menu_show_declination_editor();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_compass_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_compass_calib_return(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_compass_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_compass_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_bad_pixel_open(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
            menu_show_bad_pixel_panel();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_bad_pixel_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_bad_pixel_menu_return(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_bad_pixel_submenu();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_bad_pixel_submenu();
            break;
        default:
            break;
        }
    }
}

void ui_event_bad_pixel_threshold(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            } else {
                g_app.bad_point.threshold += 1;
                if(g_app.bad_point.threshold > g_app.bad_point.threshold_max) {
                    g_app.bad_point.threshold = g_app.bad_point.threshold_max;
                }
                lv_label_set_text_fmt(
                    ui_comp_get_child(obj, UI_COMP_MCITEM_MCP2P1L2),
                    "%u",
                    g_app.bad_point.threshold);
                UiRequestInfraredSetBadPixelThreshold threshold_request;
                threshold_request.threshold = g_app.bad_point.threshold;
                UiIpcSendInfraredSetBadPixelThresholdRequest(global_parameters.send_msg_queue_id, &threshold_request);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            } else {
                if(g_app.bad_point.threshold != 0) {
                    g_app.bad_point.threshold -= 1;
                }
                if(g_app.bad_point.threshold < g_app.bad_point.threshold_min) {
                    g_app.bad_point.threshold = g_app.bad_point.threshold_min;
                }
                lv_label_set_text_fmt(
                    ui_comp_get_child(obj, UI_COMP_MCITEM_MCP2P1L2),
                    "%u",
                    g_app.bad_point.threshold);
                UiRequestInfraredSetBadPixelThreshold threshold_request;
                threshold_request.threshold = g_app.bad_point.threshold;
                UiIpcSendInfraredSetBadPixelThresholdRequest(global_parameters.send_msg_queue_id, &threshold_request);
            }
            break;
        case LV_KEY_ENTER:
            if(lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_obj_set_state(obj, LV_STATE_USER_1, false);
            } else {
                lv_obj_set_state(obj, LV_STATE_USER_1, true);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_bad_pixel_panel();
            break;
        default:
            break;
        }
    }
}

void ui_event_bad_pixel_clear(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            /*
             * 需求：Clear 不再弹确认框，按下即执行清除。
             * 与 Restore / Save 保持一致，直接下发操作请求。
             */
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            infrared_bad_pixel_operate.opType = 0;
            UiIpcSendInfraredBadPixelOperateRequest(global_parameters.send_msg_queue_id, &infrared_bad_pixel_operate);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_bad_pixel_panel();
            break;
        default:
            break;
        }
    }
}

void ui_event_bad_pixel_restore(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            lv_group_focus_next(keypad_group);
            break;
        case LV_KEY_DOWN:
            lv_group_focus_prev(keypad_group);
            break;
        case LV_KEY_ENTER:
            infrared_bad_pixel_operate.opType = 1;
            UiIpcSendInfraredBadPixelOperateRequest(global_parameters.send_msg_queue_id, &infrared_bad_pixel_operate);
            break;
        case LV_KEY_ESC:
            menu_hide_bad_pixel_panel();
            break;
        default:
            break;
        }
    }
}

void ui_event_bad_pixel_save(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            lv_group_focus_next(keypad_group);
            break;
        case LV_KEY_DOWN:
            lv_group_focus_prev(keypad_group);
            break;
        case LV_KEY_ENTER:
            infrared_bad_pixel_operate.opType = 2;
            UiIpcSendInfraredBadPixelOperateRequest(global_parameters.send_msg_queue_id, &infrared_bad_pixel_operate);
            break;
        case LV_KEY_ESC:
            menu_hide_bad_pixel_panel();
            break;
        default:
            break;
        }
    }
}

void ui_event_bad_pixel_return(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            menu_hide_bad_pixel_panel();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_bad_pixel_panel();
            break;
        default:
            break;
        }
    }
}

static int state1 = 0;
static int state2 = 0;

void ui_event_compass_start(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            lv_group_focus_next(keypad_group);
            break;
        case LV_KEY_DOWN:
            lv_group_focus_prev(keypad_group);
            break;
        case LV_KEY_ENTER:
            if(state1 == 1 && state2 == 0) {
                state1 = 0;
                UiRequestStopCompassCalibration compass_calibration;
                compass_calibration.saveFlag = 0;
                UiIpcSendStopCompassCalibrationRequest(global_parameters.send_msg_queue_id, &compass_calibration);
                lv_label_set_text(ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGTEXT_LABEL),
                                  "Confirm saving the result?");
                lv_label_set_text(ui_comp_get_child(obj, UI_COMP_ROWITEM_LABEL), "Ok");
                state2 = 1;
            } else if(state1 == 0 && state2 == 0) {
                state1 = 1;
                UiRequestStartCompassCalibration compass_calibration;
                compass_calibration.method = 0;
                compass_calibration.number = -1;
                UiIpcSendStartCompassCalibrationRequest(global_parameters.send_msg_queue_id, &compass_calibration);
                lv_label_set_text(ui_comp_get_child(obj, UI_COMP_ROWITEM_LABEL), "Stop");
            } else if(state1 == 0 && state2 == 1) {
                state2 = 0;
                UiRequestStopCompassCalibration compass_calibration;
                compass_calibration.saveFlag = 1;
                UiIpcSendStopCompassCalibrationRequest(global_parameters.send_msg_queue_id, &compass_calibration);
                lv_label_set_text(ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGOK_LABEL),
                                  "Start");
                lv_label_set_text(ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGTEXT_LABEL),
                                  "Rotate 360° around the three \naxes(X, Y, Z) for three times each.");
                menu_hide_compass_calib_dialog();
            }
            break;
        case LV_KEY_ESC:
            menu_hide_compass_calib_dialog();
            break;
        default:
            break;
        }
    }
}

void ui_event_compass_cancel(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_FOCUSED) {
    }
    if(event_code == LV_EVENT_DEFOCUSED) {
    }

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            lv_group_focus_next(keypad_group);
            break;
        case LV_KEY_DOWN:
            lv_group_focus_prev(keypad_group);
            break;
        case LV_KEY_ENTER: {
            if(state1 == 1) {
                UiRequestStopCompassCalibration compass_calibration;
                compass_calibration.saveFlag = 0;
                UiIpcSendStopCompassCalibrationRequest(global_parameters.send_msg_queue_id, &compass_calibration);
            }
            lv_label_set_text(ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGOK_LABEL),
                              "Start");
            lv_label_set_text(ui_comp_get_child(ui_dialog_compass_calib, UI_COMP_DIALOGEG_DIALOGTEXT_LABEL),
                              "Rotate 360° around the three \naxes(X, Y, Z) for three times each.");
            menu_hide_compass_calib_dialog();
            state1 = 0;
            state2 = 0;
            break;
        }
        case LV_KEY_ESC:
            menu_hide_compass_calib_dialog();
            break;
        default:
            break;
        }
    }
}

/* ============================ 事件自注册 ============================ */

void bad_pixel_bind_events(void)
{
    lv_obj_t * objects[] = {
        ui_bad_pixel_repair_row,
        ui_hot_pixel_repair_row,
        ui_bad_pixel_menu_return,
        ui_bad_pixel_threshold_row,
        ui_bad_pixel_clear_row,
        ui_bad_pixel_restore_row,
        ui_bad_pixel_save_row,
        ui_bad_pixel_return_row,
        ui_hot_pixel_clear_row,
        ui_hot_pixel_restore_row,
        ui_hot_pixel_save_row,
        ui_hot_pixel_return_row,
    };
    lv_event_cb_t handlers[] = {
        ui_event_bad_pixel_open,
        ui_event_hot_pixel_open,
        ui_event_bad_pixel_menu_return,
        ui_event_bad_pixel_threshold,
        ui_event_bad_pixel_clear,
        ui_event_bad_pixel_restore,
        ui_event_bad_pixel_save,
        ui_event_bad_pixel_return,
        ui_event_hot_pixel_clear,
        ui_event_hot_pixel_restore,
        ui_event_hot_pixel_save,
        ui_event_hot_pixel_return,
    };

    for(uint32_t i = 0; i < sizeof(objects) / sizeof(objects[0]); i++) {
        if(objects[i] == NULL) continue;
        lv_obj_add_event_cb(objects[i], handlers[i], LV_EVENT_ALL, objects[i]);
    }
}

/* ============================ 热像素修复（第三层） ============================ */

static UiRequestInfraredHotPixelRepair s_hot_pixel_repair;

/* 第二层：Hot Pixel Repair 行 -> 打开第三层面板 */
void ui_event_hot_pixel_open(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_next(keypad_group);
            }
            break;
        case LV_KEY_DOWN:
            if(!lv_obj_has_state(obj, LV_STATE_USER_1)) {
                lv_group_focus_prev(keypad_group);
            }
            break;
        case LV_KEY_ENTER:
            /* 进入第三层时标记本行为编辑态，与 Bad Pixel Repair 行保持一致 */
            lv_obj_set_state(obj, LV_STATE_USER_1, true);
            lv_obj_set_hidden(ui_hot_pixel_panel, false);
            bad_pixel_unify_row_width();
            menu_layout_apply();

            /* Correction 行只显示数值、不参与操作，故不加入焦点组；
             * 默认聚焦 Clear。 */
            {
                lv_obj_t * objects[] = {
                    ui_hot_pixel_clear_row, ui_hot_pixel_restore_row,
                    ui_hot_pixel_save_row, ui_hot_pixel_return_row,
                };
                ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
                ui_focus_group_focus(ui_hot_pixel_clear_row);
            }
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            menu_hide_bad_pixel_submenu();
            break;
        default:
            break;
        }
    }
}

/* 从第三层（热像素面板）返回第二层，并恢复焦点 */
static void hot_pixel_back_to_menu(void)
{
    lv_obj_set_hidden(ui_hot_pixel_panel, true);
    lv_obj_set_hidden(ui_bad_pixel_menu, false);
    lv_obj_set_state(ui_hot_pixel_repair_row, LV_STATE_USER_1, false);

    lv_obj_t * objects[] = {ui_bad_pixel_repair_row, ui_hot_pixel_repair_row, ui_bad_pixel_menu_return};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(ui_hot_pixel_repair_row);
    menu_layout_apply();
}

/* 第三层：Clear / Restore / Save 分别对应 opType 0/1/2 */
static void hot_pixel_operate(lv_event_t * e, ROE_U8 op_type)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    switch(key) {
    case LV_KEY_UP:
        lv_group_focus_next(keypad_group);
        break;
    case LV_KEY_DOWN:
        lv_group_focus_prev(keypad_group);
        break;
    case LV_KEY_ENTER:
        s_hot_pixel_repair.opType = op_type;
        UiIpcSendInfraredHotPixelRepairRequest(global_parameters.send_msg_queue_id, &s_hot_pixel_repair);
        break;
    case LV_KEY_ESC:
        hot_pixel_back_to_menu();
        break;
    default:
        break;
    }
}

void ui_event_hot_pixel_clear(lv_event_t * e)   { hot_pixel_operate(e, 0); }
void ui_event_hot_pixel_restore(lv_event_t * e) { hot_pixel_operate(e, 1); }
void ui_event_hot_pixel_save(lv_event_t * e)    { hot_pixel_operate(e, 2); }

/* 第三层：return -> 回到第二层 */
void ui_event_hot_pixel_return(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    switch(key) {
    case LV_KEY_UP:
        lv_group_focus_next(keypad_group);
        break;
    case LV_KEY_DOWN:
        lv_group_focus_prev(keypad_group);
        break;
    case LV_KEY_ENTER:
    case LV_KEY_ESC:
        hot_pixel_back_to_menu();
        break;
    default:
        break;
    }
}

/* ============================ 面板行宽统一 ============================ */

/*
 * 坏点/热像素面板里，Threshold 行带左右箭头图标，自然宽度最大。
 * 以它的实际宽度为基准，把面板内其余行统一成同宽，
 * 避免各行右边参差不齐。需在布局完成（控件已创建且已知宽度）后调用。
 */
static void unify_panel_row_width(lv_obj_t * panel, lv_obj_t * const * rows, uint32_t count, lv_obj_t * width_ref)
{
    if(panel == NULL || width_ref == NULL) return;

    lv_obj_update_layout(panel);
    lv_coord_t width = lv_obj_get_width(width_ref);
    if(width <= 0) return;

    for(uint32_t i = 0; i < count; i++) {
        if(rows[i] == NULL || rows[i] == width_ref) continue;
        lv_obj_set_width(rows[i], width);
    }
}

void bad_pixel_unify_row_width(void)
{
    /* Bad Pixel 面板：以 Threshold 行为宽 */
    lv_obj_t * const bad_rows[] = {
        ui_bad_pixel_count_row, ui_bad_pixel_threshold_row, ui_bad_pixel_clear_row,
        ui_bad_pixel_restore_row, ui_bad_pixel_save_row, ui_bad_pixel_return_row,
    };
    unify_panel_row_width(ui_bad_pixel_panel, bad_rows,
                          (uint32_t)(sizeof(bad_rows) / sizeof(bad_rows[0])),
                          ui_bad_pixel_threshold_row);

    /* Hot Pixel 面板：以 Clear 行为宽（该面板没有带箭头的行，取任一即可） */
    lv_obj_t * const hot_rows[] = {
        ui_hot_pixel_correction_row, ui_hot_pixel_clear_row, ui_hot_pixel_restore_row,
        ui_hot_pixel_save_row, ui_hot_pixel_return_row,
    };
    unify_panel_row_width(ui_hot_pixel_panel, hot_rows,
                          (uint32_t)(sizeof(hot_rows) / sizeof(hot_rows[0])),
                          ui_hot_pixel_clear_row);
}

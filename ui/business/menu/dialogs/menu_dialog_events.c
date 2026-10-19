//
// Created by jinxing on 2026/1/8.
//

#include "menu_event_registry.h"
#include "menu_event_internal.h"
#include "ui_ipc_request_sender.h"
#include "reticle_model.h"
#include "menu_event_bind.h"

void ui_event_dialog_factory_reset_ok(lv_event_t * e)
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
            hidden_menu_page3_item6_item4();
            UiIpcSendRestoreFactoryRequest(global_parameters.send_msg_queue_id);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page3_item6_item4();
            break;
        default:
            break;
        }
    }
}

void ui_event_dialog_factory_reset_cancel(lv_event_t * e)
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
            hidden_menu_page3_item6_item4();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page3_item6_item4();
            break;
        default:
            break;
        }
    }
}

void ui_event_dialog_info_ok(lv_event_t * e)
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
            hidden_menu_page3_item6_item5();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page3_item6_item5();
            break;
        default:
            break;
        }
    }
}

void ui_event_dialog_format_sd_ok(lv_event_t * e)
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
            hidden_menu_page3_item6_item6();
            UiIpcSendFormatDiskRequest(global_parameters.send_msg_queue_id);
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page3_item6_item6();
            break;
        default:
            break;
        }
    }
}

void ui_event_dialog_format_sd_cancel(lv_event_t * e)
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
            hidden_menu_page3_item6_item6();
            break;
        case LV_KEY_ESC:
            lv_obj_set_state(obj, LV_STATE_USER_1, false);
            hidden_menu_page3_item6_item6();
            break;
        default:
            break;
        }
    }
}

void ui_event_dialog_power_off_ok(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            lv_group_focus_next(g_popup_poweroff.group);
            break;
        case LV_KEY_DOWN:
            lv_group_focus_prev(g_popup_poweroff.group);
            break;
        case LV_KEY_ENTER:
            UiIpcSendShutdownRequest(global_parameters.send_msg_queue_id);
            popup_stack_pop(&g_popup_stack);
            if(popup_stack_depth(&g_popup_stack) == 0) {
                UiIpcSendExitDialogBoxRequest(global_parameters.send_msg_queue_id);
            }
            break;
        case LV_KEY_ESC:
            popup_stack_pop(&g_popup_stack);
            if(popup_stack_depth(&g_popup_stack) == 0) {
                UiIpcSendExitDialogBoxRequest(global_parameters.send_msg_queue_id);
            }
            break;
        default:
            break;
        }
    }
}

void ui_event_dialog_power_off_cancel(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        switch(key) {
        case LV_KEY_UP:
            lv_group_focus_next(g_popup_poweroff.group);
            break;
        case LV_KEY_DOWN:
            lv_group_focus_prev(g_popup_poweroff.group);
            break;
        case LV_KEY_ENTER:
        case LV_KEY_ESC:
            popup_stack_pop(&g_popup_stack);
            if(popup_stack_depth(&g_popup_stack) == 0) {
                UiIpcSendExitDialogBoxRequest(global_parameters.send_msg_queue_id);
            }
            break;
        default:
            break;
        }
    }
}

void ui_event_self_check_confirm(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    if(event_code == LV_EVENT_KEY) {
        uint32_t key = lv_indev_get_key(lv_indev_active());

        if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
            popup_stack_pop(&g_popup_stack);
            if(popup_stack_depth(&g_popup_stack) == 0) {
                UiIpcSendExitDialogBoxRequest(global_parameters.send_msg_queue_id);
            }
            lv_disp_load_scr(ui_main_page);
        }
    }
}

/* ============================ 事件自注册 ============================ */

/*
 * 绑定 dialogeg 组件的 OK/Cancel 两个按钮。
 * user_data 默认传按钮自身（部分回调用它修改按钮文字）；需要别的上下文时
 * 可分别指定。
 */
static void bind_dialog_buttons(lv_obj_t * dialog,
                                lv_event_cb_t on_ok, void * ok_user_data,
                                lv_event_cb_t on_cancel, void * cancel_user_data)
{
    if(dialog == NULL) return;

    lv_obj_t * ok = ui_comp_get_child(dialog, UI_COMP_DIALOGEG_DIALOGOK);
    lv_obj_t * cancel = ui_comp_get_child(dialog, UI_COMP_DIALOGEG_DIALOGCANCEL);
    if(ok != NULL && on_ok != NULL) {
        lv_obj_add_event_cb(ok, on_ok, LV_EVENT_ALL, ok_user_data != NULL ? ok_user_data : ok);
    }
    if(cancel != NULL && on_cancel != NULL) {
        lv_obj_add_event_cb(cancel, on_cancel, LV_EVENT_ALL, cancel_user_data != NULL ? cancel_user_data : cancel);
    }
}

void menu_dialogs_bind_events(void)
{
    if(ui_dialog_factory_reset_ok != NULL) {
        lv_obj_add_event_cb(ui_dialog_factory_reset_ok, ui_event_dialog_factory_reset_ok, LV_EVENT_ALL, ui_dialog_factory_reset_ok);
    }
    if(ui_dialog_factory_reset_cancel != NULL) {
        lv_obj_add_event_cb(ui_dialog_factory_reset_cancel, ui_event_dialog_factory_reset_cancel, LV_EVENT_ALL, ui_dialog_factory_reset_cancel);
    }
    if(ui_dialog_info_ok != NULL) {
        lv_obj_add_event_cb(ui_dialog_info_ok, ui_event_dialog_info_ok, LV_EVENT_ALL, ui_dialog_info_ok);
    }

    /* 以下弹框的按钮在组件内部，user_data 按原逻辑分别为按钮本身 / NULL。 */
    lv_obj_t * ok = ui_comp_get_child(ui_dialog_format_sd, UI_COMP_DIALOGEG_DIALOGOK);
    lv_obj_t * cancel = ui_comp_get_child(ui_dialog_format_sd, UI_COMP_DIALOGEG_DIALOGCANCEL);
    if(ok != NULL) lv_obj_add_event_cb(ok, ui_event_dialog_format_sd_ok, LV_EVENT_ALL, ok);
    if(cancel != NULL) lv_obj_add_event_cb(cancel, ui_event_dialog_format_sd_cancel, LV_EVENT_ALL, cancel);

    /* 关机弹框：回调不读 user_data。 */
    bind_dialog_buttons(ui_dialog_power_off,
                        ui_event_dialog_power_off_ok, NULL,
                        ui_event_dialog_power_off_cancel, NULL);
    /* 罗盘校准：ui_event_compass_start 会把 OK 按钮文字改成 Stop/Ok。 */
    bind_dialog_buttons(ui_dialog_compass_calib,
                        ui_event_compass_start, NULL,
                        ui_event_compass_cancel, NULL);
    /* 坏点清除确认框。 */
    bind_dialog_buttons(ui_dialog_pixel_clear,
                        ui_event_dialog_pixel_clear_ok, NULL,
                        ui_event_dialog_pixel_clear_cancel, NULL);
}

void self_check_bind_events(void)
{
    if(ui_self_check_confirm_label == NULL) return;
    lv_obj_add_event_cb(ui_self_check_confirm_label,
                        ui_event_self_check_confirm,
                        LV_EVENT_ALL,
                        ui_self_check_confirm_label);
}

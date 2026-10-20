// reticle_feature_level34.c
// 分划板三级 / 四级菜单事件处理

#include "reticle_feature_internal.h"
#include "menu_layout.h"

void ev_level3(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        if(obj == ui_distance_row_calibration) {
            lv_label_set_text(ui_menu_distance_title, "Zeroing profile");
        }
        if(obj == ui_distance_row_set_primary) {
            lv_label_set_text(ui_menu_distance_title, "Set Primacy Distance");
        }
        if(obj == ui_distance_row_modify) {
            lv_label_set_text(ui_menu_distance_title, "Modify Distance");
        }
        if(obj == ui_distance_row_delete) {
            lv_label_set_text(ui_menu_distance_title, "Delete Distance");
        }
    }

    if(event_code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    /* 需求：UP 向后(下一个)，DOWN 向前(上一个) */
    if(key == LV_KEY_UP) {
        ui_focus_group_next();
        return;
    }
    if(key == LV_KEY_DOWN) {
        ui_focus_group_prev();
        return;
    }

    if(key == LV_KEY_ESC) {
        // 返回二级
        clear_reticle_edit_states();
        lv_obj_set_hidden(ui_menu_distance, true);
        lv_obj_set_hidden(ui_menu_calibration, true);
        menu_layout_apply();
        // 退出距离编辑：清除距离条目 USER_1（若为优先距离则保留 USER_2）
        set_selected_distance_editing(false);
        focus_level2_reticle();
        if(reticle_distance_mgr_count() > 0)
            ui_focus_group_focus(reticle_distance_mgr_obj(reticle_distance_mgr_get_selected()));
        else
            ui_focus_group_focus(ui_reticle_row_add_distance);
        return;
    }

    if(key != LV_KEY_ENTER) return;

    reticle_feature_sync_selected_to_active_tag();
    uint8_t sel = reticle_distance_mgr_get_selected();
    reticle_distance_entry_t * en = reticle_distance_mgr_entry_by_tag(reticle_feature_get_active_distance_tag());
    if(!en) en = reticle_distance_mgr_entry(sel);
    if(!en) return;

    if(obj == ui_distance_row_calibration) {
        show_level4();
        return;
    }

    if(obj == ui_distance_row_set_primary) {
        UiRequestWeaponSetDefaultShootDistance req = {
            .videoChannel = 0,
            .weaponIndex = ui_idx_to_proto(reticle_model_get_cur_gun()),
            .defaultDistanceIndex = ui_idx_to_proto(reticle_feature_get_active_distance_tag()),
        };
        UiIpcSendWeaponSetDefaultShootDistanceRequest(global_parameters.send_msg_queue_id, &req);
        return;
    }

    if(obj == ui_distance_row_modify) {
        s_modify_old_idx = sel;
        /* Modify Distance：弹窗靠右显示；弹窗期间高亮 Modify Distance 行 */
        distance_editor_open_ex(
            (int)en->dist,
            ui_distance_row_modify,
            true,
            on_modify_ok,
            NULL,
            on_modify_cancel,
            NULL,
            NULL,
            NULL);
        return;
    }

    if(obj == ui_distance_row_delete) {
        UiRequestWeaponOperateShootDistance req = {
            .videoChannel = 0,
            .weaponIndex = ui_idx_to_proto(reticle_model_get_cur_gun()),
            .distanceIndex = ui_idx_to_proto(reticle_feature_get_active_distance_tag()),
            .distanceValue = 0,
            .opType = 2,
            .syncMoveReticle = 0,
        };
        reticle_feature_note_dist_op(req.opType);
        UiIpcSendWeaponOperateShootDistanceRequest(global_parameters.send_msg_queue_id, &req);

        lv_obj_set_hidden(ui_menu_distance, true);
        lv_obj_set_hidden(ui_menu_calibration, true);
        menu_layout_apply();
        set_selected_distance_editing(false);
        focus_level2_reticle();
        return;
    }
}

void do_zero_clear(void)
{
    send_zero_req(0);
}

void do_zero_reset(void)
{
    send_zero_req(1);
}

void ev_level4(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    if(event_code == LV_EVENT_FOCUSED) {
        if(obj == ui_calibration_row_zero_x) {
            lv_label_set_text(ui_menu_calibration_title, "Zero Modify(X)");
        }
        if(obj == ui_calibration_row_zero_y) {
            lv_label_set_text(ui_menu_calibration_title, "Zero Modify(Y)");
        }
        if(obj == ui_calibration_row_zero_clear) {
            lv_label_set_text(ui_menu_calibration_title, "Zero Clear/Reset");
        }
        if(obj == ui_calibration_row_digital_zoom) {
            lv_label_set_text(ui_menu_calibration_title, "Digtal Zoom");
        }
        if(obj == ui_calibration_row_freeze) {
            lv_label_set_text(ui_menu_calibration_title, "Freeze");
        }
    }

    if(event_code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());

    uint8_t idx = reticle_distance_mgr_get_selected();
    reticle_distance_entry_t * en = reticle_distance_mgr_entry(idx);
    if(!en) return;

    bool editing = lv_obj_has_state(obj, LV_STATE_USER_1);

    if(key == LV_KEY_ESC) {
        send_move_req(-1);
        clear_reticle_edit_states();
        lv_obj_set_hidden(ui_menu_calibration, true);

        /* 退出四级：恢复前面三个菜单可见 */
        lv_obj_set_hidden(ui_menu_page1_window2, false);
        lv_obj_set_hidden(ui_menu_reticle, false);
        lv_obj_set_hidden(ui_menu_distance, false);
        if(g_app.video.tilt == ON)
            lv_obj_set_hidden(ui_attitude_roll, true);
        /* 先重排，再让标题显隐跟随容器状态 */
        menu_layout_apply();
        focus_level3_distance();
        set_selected_distance_editing(true);
        ui_focus_group_focus(ui_distance_row_calibration);
        return;
    }

    if(!editing) {
        /* 需求：UP 向后(下一个)，DOWN 向前(上一个) */
        if(key == LV_KEY_UP) {
            ui_focus_group_next();
            return;
        }
        if(key == LV_KEY_DOWN) {
            ui_focus_group_prev();
            return;
        }
    }

    if(key == LV_KEY_ENTER) {
        // X/Y/Zoom：切换编辑态
        if(obj == ui_calibration_row_zero_x || obj == ui_calibration_row_zero_y || obj == ui_calibration_row_digital_zoom) {
            if(editing)
                lv_obj_clear_state(obj, LV_STATE_USER_1);
            else
                lv_obj_add_state(obj, LV_STATE_USER_1);
            return;
        }

        // Zero Clear/Reset：弹框选择并确认（需求表 10/11：弹框确认后清零）
        if(obj == ui_calibration_row_zero_clear) {
            ensure_zero_dialog();
            // 文案可改为中文
            lv_label_set_text(dialog_text_label(s_dlg_zero), "Clear or Reset zero?");
            lv_label_set_text(dialog_ok_label(s_dlg_zero), "Clear");
            lv_label_set_text(dialog_cancel_label(s_dlg_zero), "Reset");
            dialog_open(s_dlg_zero, DLG_ZERO_ACTION, ui_calibration_row_zero_clear);
            return;
        }

        // Freeze：切换开关
        if(obj == ui_calibration_row_freeze) {
            UiRequestFreezeVideoInput req = {.freeze = UI_STATE_FREEZE_ON ? 0 : 1};
            UiIpcSendFreezeVideoInputRequest(global_parameters.send_msg_queue_id, &req);
            return;
        }
    }

    if(editing) {
        if(obj == ui_calibration_row_zero_x) {
            if(key == LV_KEY_UP)
                send_move_req(4); /* X+ -> 右 */
            else if(key == LV_KEY_DOWN)
                send_move_req(3); /* X- -> 左 */
            return;
        }
        if(obj == ui_calibration_row_zero_y) {
            if(key == LV_KEY_UP)
                send_move_req(1); /* Y+ -> 上 */
            else if(key == LV_KEY_DOWN)
                send_move_req(2); /* Y- -> 下 */
            return;
        }
        if(obj == ui_calibration_row_digital_zoom) {
            UiRequestAdjustVideoZoom req;

            if(key == LV_KEY_UP) {
                req.direction = 1; /* 正向 */
                UiIpcSendVideoZoomRequest(global_parameters.send_msg_queue_id, &req);
            } else if(key == LV_KEY_DOWN) {
                req.direction = 0; /* 反向 */
                UiIpcSendVideoZoomRequest(global_parameters.send_msg_queue_id, &req);
            }
            return;
        }
    }
}

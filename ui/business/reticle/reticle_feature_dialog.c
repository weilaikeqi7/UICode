// reticle_feature_dialog.c
// 分划板弹框与层级切换逻辑

#include "reticle_feature_internal.h"
#include "menu_layout.h"

static void dialog_owner_mark_open(lv_obj_t * owner)
{
    s_dialog_owner = owner;
    s_dialog_owner_had_user1 = false;
    if(!owner) return;

    s_dialog_owner_had_user1 = lv_obj_has_state(owner, LV_STATE_USER_1);
    if(!s_dialog_owner_had_user1) {
        lv_obj_add_state(owner, LV_STATE_USER_1);
    }
}

static void dialog_owner_mark_close(void)
{
    if(s_dialog_owner) {
        if(!s_dialog_owner_had_user1) {
            lv_obj_clear_state(s_dialog_owner, LV_STATE_USER_1);
        }
    }
    s_dialog_owner = NULL;
    s_dialog_owner_had_user1 = false;
}

lv_obj_t * dialog_ok(lv_obj_t * dlg)
{
    if(dlg == NULL) return NULL;
    return ui_comp_get_child(dlg, UI_COMP_DIALOGEG_DIALOGOK);
}

lv_obj_t * dialog_cancel(lv_obj_t * dlg)
{
    if(dlg == NULL) return NULL;
    return ui_comp_get_child(dlg, UI_COMP_DIALOGEG_DIALOGCANCEL);
}

lv_obj_t * dialog_text_label(lv_obj_t * dlg)
{
    if(dlg == NULL) return NULL;
    return ui_comp_get_child(dlg, UI_COMP_DIALOGEG_DIALOGTEXT_LABEL);
}

lv_obj_t * dialog_ok_label(lv_obj_t * dlg)
{
    if(dlg == NULL) return NULL;
    return ui_comp_get_child(dlg, UI_COMP_DIALOGEG_DIALOGOK_LABEL);
}

lv_obj_t * dialog_cancel_label(lv_obj_t * dlg)
{
    if(dlg == NULL) return NULL;
    return ui_comp_get_child(dlg, UI_COMP_DIALOGEG_DIALOGCANCEL_LABEL);
}

void dialog_close(lv_obj_t * dlg)
{
    if(dlg == NULL) return;

    lv_obj_set_hidden(dlg, true);
    s_dlg_kind = DLG_NONE;

    /* 弹框关闭：恢复触发控件的 USER_1 标记 */
    dialog_owner_mark_close();

    // 恢复焦点
    if(s_restore_focus) {
        /*
         * 弹框可能在任意层级打开（2/3/4级）。
         * 恢复焦点时按当前可见的菜单层级重建 group，确保焦点回到触发控件。
         */
        if(!lv_obj_is_hidden(ui_menu_calibration)) {
            focus_level4_calibration();
        } else if(!lv_obj_is_hidden(ui_menu_distance)) {
            focus_level3_distance();
        } else if(!lv_obj_is_hidden(ui_menu_reticle)) {
            focus_level2_reticle();
        } else {
            focus_page2_main_only();
        }

        ui_focus_group_focus(s_restore_focus);
        s_restore_focus = NULL;
    }
}

void dialog_open(lv_obj_t * dlg, dlg_kind_t kind, lv_obj_t * restore_focus)
{
    if(dlg == NULL) {
        LV_LOG_ERROR("cannot open a null reticle dialog");
        return;
    }

    s_dlg_kind = kind;
    s_restore_focus = restore_focus;

    /* 弹框打开：把触发控件临时置为 USER_1（用于样式高亮/提示正在操作） */
    dialog_owner_mark_open(restore_focus);

    lv_obj_set_hidden(dlg, false);

    // 焦点组切换到弹框按钮
    lv_obj_t * objects[] = {dialog_ok(dlg), dialog_cancel(dlg)};
    ui_focus_group_set(objects, sizeof(objects) / sizeof(objects[0]));
    ui_focus_group_focus(objects[0]);
}

void ensure_zero_dialog(void)
{
    if(s_dlg_zero) return;

    // 把 dialog 放在 MainPage 上层（不依赖 SquareLine 生成对象）
    s_dlg_zero = ui_dialog_create(ui_main_page);
    if(s_dlg_zero == NULL) {
        LV_LOG_ERROR("failed to create zero dialog");
        return;
    }
    lv_obj_center(s_dlg_zero);
    lv_obj_set_hidden(s_dlg_zero, true);

    // 设置默认文案（可按需改中文/英文）
    lv_obj_t * text_label = dialog_text_label(s_dlg_zero);
    lv_obj_t * ok_label = dialog_ok_label(s_dlg_zero);
    lv_obj_t * cancel_label = dialog_cancel_label(s_dlg_zero);
    if(text_label != NULL) lv_label_set_text(text_label, "Zero Action?");
    if(ok_label != NULL) lv_label_set_text(ok_label, "Clear");
    if(cancel_label != NULL) lv_label_set_text(cancel_label, "Reset");
}

void show_level2(void)
{
    lv_obj_set_hidden(ui_menu_reticle, false);
    lv_obj_set_hidden(ui_menu_distance, true);
    lv_obj_set_hidden(ui_menu_calibration, true);

    clear_reticle_edit_states();

    // 进入二级菜单：先刷新全局开关(只在这里/初始化刷)，再刷新当前枪型相关配置
    load_global_cfg_to_ui();
    load_gun_cfg_to_ui();

    focus_level2_reticle();

    // 进入二级菜单时：距离条目不处于编辑态
    set_selected_distance_editing(false);

    if(reticle_distance_mgr_count() > 0) {
        reticle_gun_cfg_t * gun_cfg = reticle_model_cur_gun_cfg();
        reticle_feature_set_active_distance_tag(gun_cfg->default_idx);
        reticle_distance_mgr_set_selected_by_tag(gun_cfg->default_idx);
    }
    ui_focus_group_focus(ui_reticle_row_visible);
    menu_layout_apply();
}

void show_level3(void)
{
    lv_obj_set_hidden(ui_menu_distance, false);
    lv_obj_set_hidden(ui_menu_calibration, true);

    clear_reticle_edit_states();
    focus_level3_distance();
    // 进入三级菜单：围绕当前活动距离标签工作
    reticle_feature_sync_selected_to_active_tag();
    set_selected_distance_editing(true);
    ui_focus_group_focus(ui_distance_row_calibration);
    menu_layout_apply();
}

void show_level4(void)
{
    send_move_req(0);
    /* 需求变更：进入四级菜单时，隐藏前面三个菜单（主菜单/二级/三级），仅显示四级 */
    lv_obj_set_hidden(ui_menu_page1_window2, true);
    lv_obj_set_hidden(ui_menu_page1_title, true);
    lv_obj_set_hidden(ui_menu_reticle, true);
    lv_obj_set_hidden(ui_menu_distance, true);
    if(g_app.video.tilt == ON)
        lv_obj_set_hidden(ui_attitude_roll, false);
    lv_obj_set_hidden(ui_menu_calibration, false);

    clear_reticle_edit_states();
    reticle_feature_sync_selected_to_active_tag();
    uint8_t idx = reticle_distance_mgr_get_selected();
    reticle_distance_mgr_refresh_calibration_ui(idx);
    // 四级菜单属于距离校准编辑过程：保持距离条目 USER_1
    set_selected_distance_editing(true);

    focus_level4_calibration();
    ui_focus_group_focus(ui_calibration_row_zero_x);
    menu_layout_apply();
}

void set_selected_distance_editing(bool en)
{
    reticle_feature_sync_selected_to_active_tag();
    lv_obj_t * item = reticle_distance_mgr_obj(reticle_distance_mgr_get_selected());
    if(!item) return;

    if(en)
        lv_obj_add_state(item, LV_STATE_USER_1);
    else
        lv_obj_clear_state(item, LV_STATE_USER_1);
}

void ev_dialog_button(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    lv_obj_t * btn = lv_event_get_target(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    lv_obj_t * dlg = NULL;
    if(s_dlg_kind == DLG_SAVE_ROW)
        dlg = ui_dialog_save_reticle;
    else if(s_dlg_kind == DLG_EXIT_PROMPT)
        dlg = ui_dialog_save_changes;
    else if(s_dlg_kind == DLG_ZERO_ACTION)
        dlg = s_dlg_zero;
    else
        return;

    if(dlg == NULL) return;

    if(key == LV_KEY_UP) {
        ui_focus_group_next();
        return;
    }
    if(key == LV_KEY_DOWN) {
        ui_focus_group_prev();
        return;
    }

    if(key == LV_KEY_ESC) {
        dialog_close(dlg);
        return;
    }

    if(key != LV_KEY_ENTER) return;

    bool is_ok = (btn == dialog_ok(dlg));

    if(s_dlg_kind == DLG_SAVE_ROW) {
        if(is_ok) {
            s_save_pending = SAVE_PENDING_ROW;
            UiIpcSendWeaponSaveConfigRequest(global_parameters.send_msg_queue_id);
        }
        dialog_close(dlg);
        return;
    }

    if(s_dlg_kind == DLG_EXIT_PROMPT) {
        if(is_ok) {
            s_save_pending = SAVE_PENDING_EXIT;
            UiIpcSendWeaponSaveConfigRequest(global_parameters.send_msg_queue_id);
            dialog_close(dlg);
            return;
        }
        dialog_close(dlg);
        reticle_feature_clear_user_dirty();
        clear_reticle_edit_states();
        hide_all_submenus();
        s_opened = false;
        focus_page2_main_only();
        return;
    }

    if(s_dlg_kind == DLG_ZERO_ACTION) {
        if(is_ok)
            do_zero_clear();
        else
            do_zero_reset();
        dialog_close(dlg);
        return;
    }
}

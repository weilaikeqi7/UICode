/*
 * dialogs_view.c —— ZK1756 全部模态弹框与数字编辑器的构建实现。
 * 12 个弹框/编辑器均在 init 创建即隐藏，且构建时已直接经 i18n 完成首帧翻译
 * （语言切换后由 relocalize 重刷）；其中仅 power_off 挂 lv_layer_top() 且在
 * 本文件 init 自带焦点组、由 ipc_bridge 压入 popup_stack，其余 11 个由
 * settings_ctrl / compass_badpixel_ctrl / reticle_ctrl 通过隐藏切换与
 * ui_focus_set_list 管理，按键回调均在控制器侧注册。
 */
#include "ui/products/zk1756/views/dialogs_view.h"
#include "ui/kit/i18n.h"
#include "ui/products/zk1756/resources/font_table.h"
#include "ui/products/zk1756/views/layout_metrics.h"
#include "ui/products/zk1756/views/theme_tokens.h"

#include <stdio.h>
#include <string.h>

/* 弹框底部动作按钮统一样式：宽度按百分比分配，获焦时青色高亮。 */
static void style_action_btn(const zk_row_item_t * btn, int32_t width_pct)
{
    lv_obj_set_size(btn->root, lv_pct(width_pct), lv_pct(100));
    lv_obj_set_style_border_color(btn->root, lv_color_hex(ZK_COLOR_BORDER_TEAL), 0);
    lv_obj_set_style_border_opa(btn->root, 255, 0);
    lv_obj_set_style_border_width(btn->root, 1, 0);
    lv_obj_set_style_bg_color(btn->root, lv_color_hex(ZK_COLOR_ACCENT_CYAN), LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(btn->root, ZK_OPA_ROW_EDIT, LV_PART_MAIN | LV_STATE_FOCUSED);
    lv_obj_align(btn->label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_font(btn->label, zk_fonts()->regular_20, 0);
}

/* 弹框外壳统一样式：深色底 + 青色描边，纵向 flex 布局，创建即隐藏。 */
static void style_dialog_shell(lv_obj_t * box, int32_t w, int32_t h, int32_t x, int32_t y)
{
    lv_obj_set_size(box, w, h);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_radius(box, 4, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(ZK_COLOR_MENU_BG), 0);
    lv_obj_set_style_bg_opa(box, 255, 0);
    lv_obj_set_style_border_color(box, lv_color_hex(ZK_COLOR_BORDER_TEAL), 0);
    lv_obj_set_style_border_opa(box, 255, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_hidden(box, true);
}

/* 构建全部弹框与编辑器（均默认隐藏）。power_off 挂 top 层并自带焦点组，
 * 默认焦点落在 Cancel 上，防止关机误触。 */
void zk_dialogs_view_init(zk_dialogs_view_t * v, lv_obj_t * main_screen)
{
    if(v == NULL || main_screen == NULL) return;
    memset(v, 0, sizeof(*v));

    /* 1. PowerOff 弹框（挂在 lv_layer_top() 居中） */
    v->power_off = zk_dialog_box_create(lv_layer_top(), ZK_DLG_W, ZK_DLG_H,
                                        "Is the device powered off?", "OK", "Cancel");
    lv_obj_center(v->power_off.root);
    v->power_off_popup.root = v->power_off.root;
    v->power_off_popup.group = lv_group_create();
    if(v->power_off_popup.group != NULL) {
        lv_group_add_obj(v->power_off_popup.group, v->power_off.ok_btn.root);
        lv_group_add_obj(v->power_off_popup.group, v->power_off.cancel_btn.root);
    }
    v->power_off_popup.default_focus = v->power_off.cancel_btn.root;

    /* 2. 主屏标准双按钮弹框 */
    v->compass_calib = zk_dialog_box_create(
        main_screen, ZK_DLG_W, ZK_DLG_H,
        "Rotate 360° around the three \naxes(X, Y, Z) for three times each.",
        "Start", "Cancel");
    lv_obj_set_pos(v->compass_calib.root, ZK_DLG_X, ZK_DLG_Y);

    v->format_sd = zk_dialog_box_create(
        main_screen, ZK_DLG_W, ZK_DLG_H,
        "Confirm formatting the SD card?", "OK", "Cancel");
    lv_obj_set_pos(v->format_sd.root, ZK_DLG_X, ZK_DLG_Y);

    v->factory_reset = zk_dialog_box_create(
        main_screen, ZK_DLG_W, ZK_DLG_H,
        "Are you sure you want to restore\nfactory settings ?", "OK", "Cancel");
    lv_obj_set_pos(v->factory_reset.root, ZK_DLG_X, ZK_DLG_Y);

    v->save_reticle = zk_dialog_box_create(
        main_screen, ZK_DLG_W, ZK_DLG_H,
        "Save all changes related to \ndividing lines?", "OK", "Cancel");
    lv_obj_set_pos(v->save_reticle.root, ZK_DLG_X, ZK_DLG_Y);

    v->save_changes = zk_dialog_box_create(
        main_screen, ZK_DLG_W, ZK_DLG_H,
        "Detected changes, do you \nwant to save them?", "OK", "Cancel");
    lv_obj_set_pos(v->save_changes.root, ZK_DLG_X, ZK_DLG_Y);

    v->zero_action = zk_dialog_box_create(
        main_screen, ZK_DLG_W, ZK_DLG_H,
        "Clear or Reset zero?", "Clear", "Reset");
    lv_obj_center(v->zero_action.root);

    /* 3. 系统信息框（430x210 单按钮） */
    v->info.root = zk_panel_create(main_screen);
    style_dialog_shell(v->info.root, ZK_DLG_INFO_W, ZK_DLG_INFO_H, ZK_DLG_X, ZK_DLG_Y);

    v->info.text_panel = zk_panel_create(v->info.root);
    lv_obj_set_size(v->info.text_panel, lv_pct(100), lv_pct(75));
    lv_obj_set_flex_flow(v->info.text_panel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->info.text_panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(v->info.text_panel, 10, 0);

    v->info.text_label = lv_label_create(v->info.text_panel);
    lv_obj_set_size(v->info.text_label, lv_pct(100), LV_SIZE_CONTENT);
    lv_label_set_long_mode(v->info.text_label, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_align(v->info.text_label, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_base_dir(v->info.text_label, LV_BASE_DIR_LTR, 0);
    lv_obj_set_style_text_color(v->info.text_label, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(v->info.text_label, zk_fonts()->regular_20, 0);
    lv_label_set_text(v->info.text_label, "");

    lv_obj_t * info_actions = zk_panel_create(v->info.root);
    lv_obj_set_size(info_actions, lv_pct(100), lv_pct(25));
    lv_obj_set_flex_flow(info_actions, LV_FLEX_FLOW_ROW);
    v->info.ok_btn = zk_row_item_create(info_actions, ui_i18n_tr_literal("Confirm"));
    style_action_btn(&v->info.ok_btn, 100);

    /* 4. 日期编辑器 */
    v->date_editor.root = zk_menu_box_create(main_screen, ZK_MENU_L2_STD_W);
    lv_obj_set_pos(v->date_editor.root, ZK_DLG_X, ZK_DLG_Y);
    lv_obj_set_hidden(v->date_editor.root, true);
    v->date_editor.year = zk_row_item1_create(v->date_editor.root, "2026", false);
    v->date_editor.month = zk_row_item1_create(v->date_editor.root, "01", false);
    v->date_editor.day = zk_row_item1_create(v->date_editor.root, "01", false);
    v->date_editor.confirm = zk_row_item_create(v->date_editor.root, ui_i18n_tr_literal("Confirm"));

    /* 5. 时间编辑器 */
    v->time_editor.root = zk_menu_box_create(main_screen, ZK_MENU_L2_STD_W);
    lv_obj_set_pos(v->time_editor.root, ZK_DLG_X, ZK_DLG_Y);
    lv_obj_set_hidden(v->time_editor.root, true);
    v->time_editor.hour = zk_row_item1_create(v->time_editor.root, "00", false);
    v->time_editor.minute = zk_row_item1_create(v->time_editor.root, "00", false);
    v->time_editor.confirm = zk_row_item_create(v->time_editor.root, ui_i18n_tr_literal("Confirm"));

    /* 6. 磁偏角 6 位数字编辑器（360x133） */
    v->declination.root = zk_panel_create(main_screen);
    style_dialog_shell(v->declination.root, ZK_DLG_DECL_W, ZK_DLG_H, ZK_DLG_DECL_X, ZK_DLG_Y);

    v->declination.digits_panel = zk_panel_create(v->declination.root);
    lv_obj_set_size(v->declination.digits_panel, lv_pct(100), lv_pct(65));
    lv_obj_set_flex_flow(v->declination.digits_panel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->declination.digits_panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->declination.digits_panel, ZK_NUM_PAD_COL, 0);

    for(int i = 0; i < 4; i++) {
        v->declination.digits[i] = zk_num_cell_create(v->declination.digits_panel, i == 0 ? "+" : "0");
    }
    v->declination.decimal_point = lv_label_create(v->declination.digits_panel);
    lv_obj_set_style_text_color(v->declination.decimal_point, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(v->declination.decimal_point, zk_fonts()->semibold_24, 0);
    lv_label_set_text(v->declination.decimal_point, ".");
    for(int i = 4; i < 6; i++) {
        v->declination.digits[i] = zk_num_cell_create(v->declination.digits_panel, "0");
    }

    lv_obj_t * decl_actions = zk_panel_create(v->declination.root);
    lv_obj_set_size(decl_actions, lv_pct(100), lv_pct(35));
    lv_obj_set_flex_flow(decl_actions, LV_FLEX_FLOW_ROW);
    v->declination.ok_btn = zk_row_item_create(decl_actions, ui_i18n_tr_literal("Save"));
    style_action_btn(&v->declination.ok_btn, 50);
    v->declination.cancel_btn = zk_row_item_create(decl_actions, ui_i18n_tr_literal("Cancel"));
    style_action_btn(&v->declination.cancel_btn, 50);

    /* 7. 分划板距离 4 位数字编辑器（306x133） */
    v->distance_editor.root = zk_panel_create(main_screen);
    style_dialog_shell(v->distance_editor.root, ZK_DLG_W, ZK_DLG_H, ZK_DLG_X, ZK_DLG_Y);

    v->distance_editor.digits_panel = zk_panel_create(v->distance_editor.root);
    lv_obj_set_size(v->distance_editor.digits_panel, lv_pct(100), lv_pct(65));
    lv_obj_set_flex_flow(v->distance_editor.digits_panel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(v->distance_editor.digits_panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(v->distance_editor.digits_panel, ZK_NUM_PAD_COL, 0);

    for(int i = 0; i < 4; i++) {
        v->distance_editor.digits[i] = zk_num_cell_create(v->distance_editor.digits_panel, "0");
    }

    lv_obj_t * dist_actions = zk_panel_create(v->distance_editor.root);
    lv_obj_set_size(dist_actions, lv_pct(100), lv_pct(35));
    lv_obj_set_flex_flow(dist_actions, LV_FLEX_FLOW_ROW);
    v->distance_editor.ok_btn = zk_row_item_create(dist_actions, ui_i18n_tr_literal("OK"));
    style_action_btn(&v->distance_editor.ok_btn, 50);
    v->distance_editor.cancel_btn = zk_row_item_create(dist_actions, ui_i18n_tr_literal("Cancel"));
    style_action_btn(&v->distance_editor.cancel_btn, 50);
}

/* 只需显式释放 top 层的关机弹框（不随主屏销毁）；其余控件随 main_screen 删除。 */
void zk_dialogs_view_deinit(zk_dialogs_view_t * v)
{
    if(v == NULL) return;
    if(v->power_off_popup.group != NULL) {
        lv_group_delete(v->power_off_popup.group);
        v->power_off_popup.group = NULL;
    }
    if(v->power_off.root != NULL) {
        lv_obj_delete(v->power_off.root);
        v->power_off.root = NULL;
    }
    memset(v, 0, sizeof(*v));
}

/* 系统信息框内容：有 WiFi 时显示名称/密码/视频地址/版本四行，否则仅版本号。 */
void zk_dialogs_refresh_info_text(zk_dialogs_view_t * v, const zk_state_t * st)
{
    if(v == NULL || st == NULL || v->info.text_label == NULL) return;
    if(st->info_has_wifi) {
        lv_label_set_text_fmt(v->info.text_label, "%s : %s\n%s : %s\n%s : %s\n%s : %s",
                              ui_i18n_tr("Device name"), st->info_ssid,
                              ui_i18n_tr("Password"), st->info_password,
                              ui_i18n_tr("Video URL"), st->info_video_url,
                              ui_i18n_tr("Version"), st->info_version);
    } else {
        lv_label_set_text(v->info.text_label, st->info_version);
    }
}

/* 把磁偏角状态同步到 6 个数字格：符号 + 百/十/个位 + 小数点后十分/百分位。 */
void zk_dialogs_sync_declination_digits(zk_dialogs_view_t * v, const zk_declination_state_t * dec)
{
    if(v == NULL || dec == NULL) return;
    char buf[8];
    snprintf(buf, sizeof(buf), "%c", (char)dec->sign);
    lv_label_set_text(v->declination.digits[0].label, buf);
    snprintf(buf, sizeof(buf), "%d", dec->hundreds);
    lv_label_set_text(v->declination.digits[1].label, buf);
    snprintf(buf, sizeof(buf), "%d", dec->tens);
    lv_label_set_text(v->declination.digits[2].label, buf);
    snprintf(buf, sizeof(buf), "%d", dec->ones);
    lv_label_set_text(v->declination.digits[3].label, buf);
    snprintf(buf, sizeof(buf), "%d", dec->tenths);
    lv_label_set_text(v->declination.digits[4].label, buf);
    snprintf(buf, sizeof(buf), "%d", dec->hundredths);
    lv_label_set_text(v->declination.digits[5].label, buf);
}

/* 按外置弹窗类型动态配置 top 层弹窗（复用 power_off 容器，零新增长期挂树节点） */
void zk_dialogs_configure_ext_dialog(zk_dialogs_view_t * v, zk_ext_dialog_t kind)
{
    if(v == NULL || v->power_off.root == NULL) return;
    lv_obj_t * actions = lv_obj_get_parent(v->power_off.ok_btn.root);
    bool is_shutting = (kind == ZK_EXT_DLG_SHUTTING_DOWN);

    lv_obj_set_style_border_color(
        v->power_off.root,
        lv_color_hex(is_shutting ? ZK_COLOR_ERROR_RED : ZK_COLOR_BORDER_TEAL),
        LV_PART_MAIN | LV_STATE_DEFAULT);

    if(v->power_off.text_panel != NULL) {
        lv_obj_set_size(v->power_off.text_panel, lv_pct(100), lv_pct(is_shutting ? 100 : 65));
    }

    if(kind == ZK_EXT_DLG_SHUTTING_DOWN) {
        if(actions != NULL) lv_obj_set_hidden(actions, true);
        lv_obj_set_style_text_font(v->power_off.text_label, zk_fonts()->medium_15, 0);
        lv_obj_set_width(v->power_off.text_label, lv_pct(100));
        lv_label_set_long_mode(v->power_off.text_label, LV_LABEL_LONG_MODE_WRAP);
        lv_label_set_text(v->power_off.text_label,
                          ui_i18n_tr_literal("Shutting down, do not perform any operations!!!"));
        if(v->power_off_popup.group != NULL) lv_group_remove_all_objs(v->power_off_popup.group);
        v->power_off_popup.default_focus = NULL;
    } else if(kind == ZK_EXT_DLG_LRF_NOT_OPEN) {
        if(actions != NULL) lv_obj_set_hidden(actions, false);
        lv_obj_set_style_text_font(v->power_off.text_label, zk_fonts()->medium_15, 0);
        lv_obj_set_width(v->power_off.text_label, lv_pct(100));
        lv_label_set_long_mode(v->power_off.text_label, LV_LABEL_LONG_MODE_WRAP);
        lv_label_set_text(v->power_off.text_label,
                          ui_i18n_tr_literal("Please turn on the range finder first!!!"));
        lv_obj_set_size(v->power_off.ok_btn.root, lv_pct(100), lv_pct(100));
        lv_obj_set_hidden(v->power_off.cancel_btn.root, true);
        lv_label_set_text(v->power_off.ok_btn.label, ui_i18n_tr_literal("Confirm"));
        if(v->power_off_popup.group != NULL) {
            lv_group_remove_all_objs(v->power_off_popup.group);
            lv_group_add_obj(v->power_off_popup.group, v->power_off.ok_btn.root);
        }
        v->power_off_popup.default_focus = v->power_off.ok_btn.root;
    } else {
        if(actions != NULL) lv_obj_set_hidden(actions, false);
        lv_obj_set_style_text_font(v->power_off.text_label, zk_fonts()->regular_20, 0);
        zk_apply_dialog_text(v->power_off.text_label, "Is the device powered off?");
        lv_obj_set_size(v->power_off.ok_btn.root, lv_pct(50), lv_pct(100));
        lv_obj_set_size(v->power_off.cancel_btn.root, lv_pct(50), lv_pct(100));
        lv_obj_set_hidden(v->power_off.cancel_btn.root, false);
        lv_label_set_text(v->power_off.ok_btn.label, ui_i18n_tr_literal("OK"));
        lv_label_set_text(v->power_off.cancel_btn.label, ui_i18n_tr_literal("Cancel"));
        if(v->power_off_popup.group != NULL) {
            lv_group_remove_all_objs(v->power_off_popup.group);
            lv_group_add_obj(v->power_off_popup.group, v->power_off.ok_btn.root);
            lv_group_add_obj(v->power_off_popup.group, v->power_off.cancel_btn.root);
        }
        v->power_off_popup.default_focus = v->power_off.cancel_btn.root;
    }
}

/* 语言切换后重刷全部弹框文案。罗盘校准弹框按校准步骤三态切换：
 * step 0 未开始(Start)、step 1 校准中(Stop)、step 2 待确认保存(Ok)。 */
void zk_dialogs_view_relocalize(zk_dialogs_view_t * v, const zk_state_t * st)
{
    if(v == NULL) return;

    if(st != NULL && st->active_ext_dialog != (uint8_t)ZK_EXT_DLG_NONE) {
        lv_obj_t * prev = (v->power_off_popup.group != NULL)
                              ? lv_group_get_focused(v->power_off_popup.group)
                              : NULL;
        zk_dialogs_configure_ext_dialog(v, (zk_ext_dialog_t)st->active_ext_dialog);
        if(v->power_off_popup.group != NULL) {
            lv_obj_t * target = (prev != NULL && !lv_obj_is_hidden(prev))
                                    ? prev
                                    : v->power_off_popup.default_focus;
            if(target != NULL) lv_group_focus_obj(target);
        }
    } else {
        zk_apply_dialog_text(v->power_off.text_label, "Is the device powered off?");
        lv_label_set_text(v->power_off.ok_btn.label, ui_i18n_tr_literal("OK"));
        lv_label_set_text(v->power_off.cancel_btn.label, ui_i18n_tr_literal("Cancel"));
    }

    if(st != NULL && st->compass_calib_step == 1U) {
        zk_apply_dialog_text(v->compass_calib.text_label,
                             "Rotate 360° around the three \naxes(X, Y, Z) for three times each.");
        lv_label_set_text(v->compass_calib.ok_btn.label, ui_i18n_tr_literal("Stop"));
    } else if(st != NULL && st->compass_calib_step == 2U) {
        zk_apply_dialog_text(v->compass_calib.text_label, "Confirm saving the result?");
        lv_label_set_text(v->compass_calib.ok_btn.label, ui_i18n_tr_literal("Ok"));
    } else {
        zk_apply_dialog_text(v->compass_calib.text_label,
                             "Rotate 360° around the three \naxes(X, Y, Z) for three times each.");
        lv_label_set_text(v->compass_calib.ok_btn.label, ui_i18n_tr_literal("Start"));
    }
    lv_label_set_text(v->compass_calib.cancel_btn.label, ui_i18n_tr_literal("Cancel"));

    zk_apply_dialog_text(v->format_sd.text_label, "Confirm formatting the SD card?");
    lv_label_set_text(v->format_sd.ok_btn.label, ui_i18n_tr_literal("OK"));
    lv_label_set_text(v->format_sd.cancel_btn.label, ui_i18n_tr_literal("Cancel"));

    zk_apply_dialog_text(v->factory_reset.text_label, "Are you sure you want to restore\nfactory settings ?");
    lv_label_set_text(v->factory_reset.ok_btn.label, ui_i18n_tr_literal("OK"));
    lv_label_set_text(v->factory_reset.cancel_btn.label, ui_i18n_tr_literal("Cancel"));

    zk_apply_dialog_text(v->save_reticle.text_label, "Save all changes related to \ndividing lines?");
    lv_label_set_text(v->save_reticle.ok_btn.label, ui_i18n_tr_literal("OK"));
    lv_label_set_text(v->save_reticle.cancel_btn.label, ui_i18n_tr_literal("Cancel"));

    zk_apply_dialog_text(v->save_changes.text_label, "Detected changes, do you \nwant to save them?");
    lv_label_set_text(v->save_changes.ok_btn.label, ui_i18n_tr_literal("OK"));
    lv_label_set_text(v->save_changes.cancel_btn.label, ui_i18n_tr_literal("Cancel"));

    zk_apply_dialog_text(v->zero_action.text_label, "Clear or Reset zero?");
    lv_label_set_text(v->zero_action.ok_btn.label, ui_i18n_tr_literal("Clear"));
    lv_label_set_text(v->zero_action.cancel_btn.label, ui_i18n_tr_literal("Reset"));

    lv_label_set_text(v->info.ok_btn.label, ui_i18n_tr_literal("Confirm"));
    if(st != NULL) zk_dialogs_refresh_info_text(v, st);

    lv_label_set_text(v->date_editor.confirm.label, ui_i18n_tr_literal("Confirm"));
    lv_label_set_text(v->time_editor.confirm.label, ui_i18n_tr_literal("Confirm"));

    lv_label_set_text(v->declination.ok_btn.label, ui_i18n_tr_literal("Save"));
    lv_label_set_text(v->declination.cancel_btn.label, ui_i18n_tr_literal("Cancel"));

    lv_label_set_text(v->distance_editor.ok_btn.label, ui_i18n_tr_literal("OK"));
    lv_label_set_text(v->distance_editor.cancel_btn.label, ui_i18n_tr_literal("Cancel"));
}

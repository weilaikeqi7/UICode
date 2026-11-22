#include "ui/products/rg26c/features/menu_ctrl.h"
#include "ui/base/keypad_indev.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/features/playback_ctrl.h"
#include "ui/products/rg26c/views/layout_metrics.h"

#include <stdio.h>
#include <string.h>

static uint8_t submenu_row_count_for(rg_menu_domain_t dom)
{
    switch(dom) {
    case RG_MENU_IMAGE_MODE:   return 4U;
    case RG_MENU_VISIBLE_PAR:  return 5U;
    case RG_MENU_INFRARED_PAR: return 4U;
    case RG_MENU_GNSS:         return 3U;
    case RG_MENU_COMPASS:      return 6U;
    case RG_MENU_SETTINGS:     return 8U;
    case RG_MENU_PSEUDOCOLOR:  return 2U;
    case RG_MENU_RANGEFINDER:  return 4U;
    case RG_MENU_DISPLAY:      return 6U;
    case RG_MENU_PANTILT:      return 7U;
    default:                   return 0U;
    }
}

static bool is_domain_skipped_in_top(const rg_state_t * st, rg_menu_domain_t dom, bool from_image_mode_ret)
{
    if(st == NULL) return false;
    if(!from_image_mode_ret && st->pip_power_idx == 0U) {
        return false; /* 画中画开启时可见光与红外参数均保留 */
    }
    if(st->fusion_mode_idx == 0U && dom == RG_MENU_INFRARED_PAR) return true;
    if(st->fusion_mode_idx == 1U && dom == RG_MENU_VISIBLE_PAR) return true;
    return false;
}

static void bind_top_focus_group(rg_app_ctx_t * ctx, uint8_t target_slot, bool from_image_mode_ret)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    for(uint8_t i = 0; i < st->top_icon_count; i++) {
        rg_menu_view_set_top_icon_hot(mv, st, i, i == target_slot);
        if(!is_domain_skipped_in_top(st, st->top_domains[i], from_image_mode_ret)) {
            lv_group_add_obj(grp, mv->top_icons[i]);
        }
    }
    st->top_current_slot = target_slot;
    rg_menu_view_update_ring_positions(mv, st);
    if(target_slot < st->top_icon_count && mv->top_icons[target_slot] != NULL) {
        lv_group_focus_obj(mv->top_icons[target_slot]);
        lv_label_set_text(mv->tooltip_label,
                          ui_i18n_tr(rg_menu_domain_title_zh(st->top_domains[target_slot])));
        lv_obj_set_hidden(mv->tooltip_box, false);
    }
}

void rg_menu_open_top(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    ctx->state.top_menu_open = true;
    ctx->state.current_menu_state = RG_MENU_NONE;
    lv_obj_set_hidden(ctx->views.menu.menu_box, false);
    lv_obj_set_hidden(ctx->views.menu.submenu_box, true);
    lv_obj_set_hidden(ctx->views.menu.badpixel_box, true);
    lv_obj_set_hidden(ctx->views.menu.window_box, true);
    lv_obj_set_hidden(ctx->views.menu.date_box, true);

    /* 打开主菜单时隐藏右侧俯仰刻度尺 */
    rg_osd_set_compass_visible(&ctx->views.osd, ctx->state.compass_power_idx == 0U, true);
    bind_top_focus_group(ctx, 0U, false);
}

void rg_menu_close_all(rg_app_ctx_t * ctx, bool send_exit_req)
{
    if(ctx == NULL) return;
    ctx->state.top_menu_open = false;
    ctx->state.current_menu_state = RG_MENU_NONE;
    ctx->state.badpixel_open = false;
    ctx->state.date_editor_open = false;
    ctx->state.hint_mode = RG_HINT_NONE;

    lv_obj_set_hidden(ctx->views.menu.menu_box, true);
    lv_obj_set_hidden(ctx->views.menu.tooltip_box, true);
    lv_obj_set_hidden(ctx->views.menu.submenu_box, true);
    lv_obj_set_hidden(ctx->views.menu.badpixel_box, true);
    lv_obj_set_hidden(ctx->views.menu.window_box, true);
    lv_obj_set_hidden(ctx->views.menu.date_box, true);

    for(uint8_t i = 0; i < ctx->state.top_icon_count; i++) {
        rg_menu_view_set_top_icon_hot(&ctx->views.menu, &ctx->state, i, false);
    }

    lv_group_t * grp = ui_keypad_get_group();
    if(grp != NULL) lv_group_remove_all_objs(grp);

    rg_osd_set_compass_visible(&ctx->views.osd, ctx->state.compass_power_idx == 0U, false);
    if(send_exit_req) {
        (void)ui_ipc_send_exit_menu();
    }
}

void rg_menu_return_to_top(rg_app_ctx_t * ctx, rg_menu_domain_t domain)
{
    if(ctx == NULL) return;
    ctx->state.current_menu_state = RG_MENU_NONE;
    ctx->state.submenu_item_state = RG_ITEM_NAV_STATE;
    lv_obj_set_hidden(ctx->views.menu.submenu_box, true);

    int slot = rg_menu_view_find_domain_slot(&ctx->state, domain);
    if(slot < 0) slot = 0;
    bind_top_focus_group(ctx, (uint8_t)slot, domain == RG_MENU_IMAGE_MODE);
}

static void bind_submenu_focus(rg_app_ctx_t * ctx, bool single_selected)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    if(single_selected) {
        lv_group_add_obj(grp, mv->submenu_rows[st->submenu_index].root);
        lv_group_focus_obj(mv->submenu_rows[st->submenu_index].root);
        rg_mc_row_set_selected(&mv->submenu_rows[st->submenu_index], true);
    } else {
        for(uint8_t i = 0; i < st->submenu_count; i++) {
            rg_mc_row_set_selected(&mv->submenu_rows[i], false);
            lv_group_add_obj(grp, mv->submenu_rows[i].root);
        }
        if(st->submenu_index < st->submenu_count) {
            lv_group_focus_obj(mv->submenu_rows[st->submenu_index].root);
        }
    }
}

static void open_submenu(rg_app_ctx_t * ctx, rg_menu_domain_t dom)
{
    if(ctx == NULL) return;
    if(dom == RG_MENU_RETURN) {
        rg_menu_close_all(ctx, true);
        return;
    }
    if(dom == RG_MENU_PLAYBACK) {
        rg_playback_enter_from_menu(ctx);
        return;
    }

    uint8_t rows = submenu_row_count_for(dom);
    if(rows == 0U) return;

    ctx->state.current_menu_state = dom;
    ctx->state.submenu_count = rows;
    ctx->state.submenu_index = 0U;
    ctx->state.submenu_item_state = RG_ITEM_NAV_STATE;

    lv_obj_set_hidden(ctx->views.menu.tooltip_box, true);
    rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, dom);
    lv_obj_set_hidden(ctx->views.menu.submenu_box, false);

    /* 确保对应顶层图标保持 *-2.png 高亮 */
    int slot = rg_menu_view_find_domain_slot(&ctx->state, dom);
    for(uint8_t i = 0; i < ctx->state.top_icon_count; i++) {
        rg_menu_view_set_top_icon_hot(&ctx->views.menu, &ctx->state, i, (int)i == slot);
    }

    bind_submenu_focus(ctx, false);
}

/* ---- 1. 顶层环形菜单按键事件 ---- */
static void top_icon_event_cb(lv_event_t * e)
{
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint8_t slot = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        if(slot < st->top_icon_count && st->current_menu_state == RG_MENU_NONE) {
            rg_menu_view_set_top_icon_hot(mv, st, slot, true);
            lv_label_set_text(mv->tooltip_label,
                              ui_i18n_tr(rg_menu_domain_title_zh(st->top_domains[slot])));
            lv_obj_set_hidden(mv->tooltip_box, false);
        }
        return;
    }
    if(code == LV_EVENT_DEFOCUSED) {
        if(slot < st->top_icon_count && st->current_menu_state == RG_MENU_NONE) {
            rg_menu_view_set_top_icon_hot(mv, st, slot, false);
        }
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    int count = (int)st->top_icon_count;
    if(count <= 0) return;

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        int dir = (key == LV_KEY_DOWN) ? 1 : -1;
        int next = ((int)st->top_current_slot + dir + count) % count;
        if(is_domain_skipped_in_top(st, st->top_domains[next], false)) {
            next = (next + dir + count) % count;
        }
        st->top_current_slot = (uint8_t)next;
        rg_menu_view_update_ring_positions(mv, st);
        for(uint8_t i = 0; i < st->top_icon_count; i++) {
            rg_menu_view_set_top_icon_hot(mv, st, i, i == st->top_current_slot);
        }
        lv_group_focus_obj(mv->top_icons[st->top_current_slot]);
    } else if(key == LV_KEY_ENTER) {
        if(st->top_current_slot < st->top_icon_count) {
            open_submenu(ctx, st->top_domains[st->top_current_slot]);
        }
    }
}

/* ---- 2. L3 坏点子菜单控制 ---- */
static void bind_badpixel_focus(rg_app_ctx_t * ctx, bool single_selected)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    if(single_selected) {
        lv_group_add_obj(grp, mv->badpixel_rows[st->badpixel_index].root);
        lv_group_focus_obj(mv->badpixel_rows[st->badpixel_index].root);
        rg_mc_row_set_selected(&mv->badpixel_rows[st->badpixel_index], true);
    } else {
        for(uint8_t i = 1U; i < RG_BADPIXEL_ROWS; i++) {
            rg_mc_row_set_selected(&mv->badpixel_rows[i], false);
            lv_group_add_obj(grp, mv->badpixel_rows[i].root);
        }
        lv_group_focus_obj(mv->badpixel_rows[st->badpixel_index].root);
    }
}

static void open_badpixel_l3(rg_app_ctx_t * ctx)
{
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    UiRequestInfraredSetBadPixelThreshold req = { .threshold = st->bp_threshold };
    (void)ui_ipc_send_infrared_set_bad_pixel_threshold(&req);

    st->badpixel_open = true;
    st->badpixel_index = 1U;
    st->badpixel_item_state = RG_ITEM_NAV_STATE;
    rg_menu_view_populate_badpixel(mv, st);
    lv_obj_set_hidden(mv->badpixel_box, false);
    lv_obj_update_layout(mv->badpixel_box);
    lv_obj_align_to(mv->badpixel_box, mv->submenu_box, LV_ALIGN_OUT_LEFT_MID, -20, 0);
    bind_badpixel_focus(ctx, false);
}

static void badpixel_row_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(st->badpixel_item_state == RG_ITEM_NAV_STATE) {
        if(key == LV_KEY_UP) {
            st->badpixel_index = (st->badpixel_index <= 1U) ? 5U : (uint8_t)(st->badpixel_index - 1U);
            lv_group_focus_obj(mv->badpixel_rows[st->badpixel_index].root);
        } else if(key == LV_KEY_DOWN) {
            st->badpixel_index = (st->badpixel_index >= 5U) ? 1U : (uint8_t)(st->badpixel_index + 1U);
            lv_group_focus_obj(mv->badpixel_rows[st->badpixel_index].root);
        } else if(key == LV_KEY_ENTER) {
            if(st->badpixel_index == 1U) {
                st->badpixel_item_state = RG_ITEM_SELECT_STATE;
                bind_badpixel_focus(ctx, true);
            } else if(st->badpixel_index >= 2U && st->badpixel_index <= 4U) {
                UiRequestInfraredBadPixelOperate op = { .opType = (ROE_U8)(st->badpixel_index - 2U) };
                (void)ui_ipc_send_infrared_bad_pixel_operate(&op);
            } else if(st->badpixel_index == 5U) {
                st->badpixel_open = false;
                lv_obj_set_hidden(mv->badpixel_box, true);
                st->submenu_item_state = RG_ITEM_NAV_STATE;
                bind_submenu_focus(ctx, false);
            }
        }
    } else {
        if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
            if(key == LV_KEY_UP) {
                if(st->bp_threshold > st->bp_min) st->bp_threshold--;
                if(st->bp_threshold < st->bp_min) st->bp_threshold = st->bp_min;
            } else {
                if(st->bp_threshold < st->bp_max) st->bp_threshold++;
                if(st->bp_threshold > st->bp_max) st->bp_threshold = st->bp_max;
            }
            lv_label_set_text_fmt(mv->badpixel_rows[1].value_label, "%u", (unsigned)st->bp_threshold);
            UiRequestInfraredSetBadPixelThreshold req = { .threshold = st->bp_threshold };
            (void)ui_ipc_send_infrared_set_bad_pixel_threshold(&req);
        } else if(key == LV_KEY_ENTER) {
            st->badpixel_item_state = RG_ITEM_NAV_STATE;
            bind_badpixel_focus(ctx, false);
        }
    }
}

/* ---- 3. 确认/信息弹窗 (ui_window) 控制 ---- */
static void bind_window_focus(rg_app_ctx_t * ctx, bool show_ok, bool show_cancel, uint8_t init_idx)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_menu_view_t * mv = &ctx->views.menu;
    if(show_ok) lv_group_add_obj(grp, mv->window_ok);
    if(show_cancel) lv_group_add_obj(grp, mv->window_cancel);

    ctx->state.hint_btn_index = init_idx;
    if(init_idx == 1U && show_cancel) {
        lv_group_focus_obj(mv->window_cancel);
    } else if(show_ok) {
        lv_group_focus_obj(mv->window_ok);
    }
}

static void close_window_to_submenu(rg_app_ctx_t * ctx)
{
    ctx->state.hint_mode = RG_HINT_NONE;
    rg_menu_view_hide_window(&ctx->views.menu);
    ctx->state.submenu_item_state = RG_ITEM_NAV_STATE;
    bind_submenu_focus(ctx, false);
}

static void open_window_dialog(rg_app_ctx_t * ctx, rg_hint_mode_t mode, const char * text,
                               bool show_ok, bool show_cancel, int32_t offset_x)
{
    ctx->state.hint_mode = mode;
    rg_menu_view_show_window(&ctx->views.menu, text, show_ok, show_cancel, offset_x);
    bind_window_focus(ctx, show_ok, show_cancel, show_ok ? 0U : 1U);
}

static void window_btn_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint8_t btn_idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        if(!lv_obj_is_hidden(mv->window_ok) && !lv_obj_is_hidden(mv->window_cancel)) {
            st->hint_btn_index = (btn_idx == 0U) ? 1U : 0U;
            lv_group_focus_obj(st->hint_btn_index == 0U ? mv->window_ok : mv->window_cancel);
        }
        return;
    }
    if(key != LV_KEY_ENTER) return;

    switch(st->hint_mode) {
    case RG_HINT_COMPASS_CALIB_ASK:
        if(btn_idx == 0U) {
            char msg[512];
            snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s",
                     ui_i18n_tr("请先将设备水平旋转360度"),
                     ui_i18n_tr("再将设备抬头45°旋转360度"),
                     ui_i18n_tr("最后将设备低头45°旋转360度"),
                     ui_i18n_tr("校准中"));
            UiRequestStartCompassCalibration req = { .method = 0U, .number = -1 };
            (void)ui_ipc_send_start_compass_calibration(&req);
            open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_RUN, msg, false, true, RG_HINT_CALIB_OFFSET_X);
        } else {
            close_window_to_submenu(ctx);
        }
        break;

    case RG_HINT_COMPASS_CALIB_RUN: {
        UiRequestStopCompassCalibration req = { .saveFlag = 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        close_window_to_submenu(ctx);
        break;
    }

    case RG_HINT_COMPASS_CALIB_END: {
        UiRequestStopCompassCalibration req = { .saveFlag = (btn_idx == 0U) ? 1U : 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        close_window_to_submenu(ctx);
        break;
    }

    case RG_HINT_COMPASS_SAVE:
        if(btn_idx == 0U) {
            (void)ui_ipc_send_save_compass_config();
        }
        close_window_to_submenu(ctx);
        break;

    case RG_HINT_FACTORY_RESET_ASK:
        if(btn_idx == 0U) {
            st->hint_mode = RG_HINT_FACTORY_RESET_RUN;
            lv_obj_set_hidden(mv->window_cancel, true);
            lv_group_remove_all_objs(ui_keypad_get_group());
            (void)ui_ipc_send_restore_factory();
        } else {
            close_window_to_submenu(ctx);
        }
        break;

    case RG_HINT_FORMAT_SD_ASK:
        if(btn_idx == 0U) {
            st->hint_mode = RG_HINT_FORMAT_SD_RUN;
            rg_menu_view_show_window(mv, ui_i18n_tr("正在格式化，请勿进行任何操作"),
                                     false, false, RG_HINT_OFFSET_X);
            lv_group_remove_all_objs(ui_keypad_get_group());
            (void)ui_ipc_send_format_disk();
        } else {
            close_window_to_submenu(ctx);
        }
        break;

    case RG_HINT_FACTORY_RESET_END:
    case RG_HINT_FORMAT_SD_END:
    case RG_HINT_WIFI_INFO:
    case RG_HINT_VERSION_INFO:
    default:
        close_window_to_submenu(ctx);
        break;
    }
}

/* ---- 4. 日期时间设置弹窗 (ui_Setdate) 控制 ---- */
static lv_obj_t * date_editor_focus_obj(rg_menu_view_t * mv, uint8_t idx)
{
    if(idx < 6U) return mv->date_spins[idx].num_label;
    if(idx == 6U) return mv->date_ok;
    return mv->date_cancel;
}

static void bind_date_editor_focus(rg_app_ctx_t * ctx, bool single_editing)
{
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    for(uint8_t i = 0U; i < 6U; i++) {
        rg_date_spin_set_editing(&mv->date_spins[i], single_editing && i == st->date_editor_index, false);
    }
    if(single_editing) {
        lv_obj_t * obj = date_editor_focus_obj(mv, st->date_editor_index);
        lv_group_add_obj(grp, obj);
        lv_group_focus_obj(obj);
    } else {
        for(uint8_t i = 0U; i < 8U; i++) {
            lv_group_add_obj(grp, date_editor_focus_obj(mv, i));
        }
        lv_group_focus_obj(date_editor_focus_obj(mv, st->date_editor_index));
    }
}

static void open_date_editor(rg_app_ctx_t * ctx)
{
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;

    ui_clock_now(&st->edit_dt);
    if(st->edit_dt.year < 2025) st->edit_dt.year = 2025;
    st->date_editor_open = true;
    st->date_editor_index = 0U;
    st->date_editor_editing = false;

    rg_menu_view_sync_date_spins(mv, &st->edit_dt);
    lv_obj_set_hidden(mv->date_box, false);
    lv_obj_update_layout(mv->date_box);
    lv_obj_align_to(mv->date_box, mv->submenu_box, LV_ALIGN_OUT_LEFT_MID, RG_HINT_OFFSET_X, RG_HINT_OFFSET_Y);
    bind_date_editor_focus(ctx, false);
}

static void date_editor_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(!st->date_editor_editing) {
        if(key == LV_KEY_UP) {
            st->date_editor_index = (uint8_t)((st->date_editor_index + 7U) % 8U);
            lv_group_focus_obj(date_editor_focus_obj(mv, st->date_editor_index));
        } else if(key == LV_KEY_DOWN) {
            st->date_editor_index = (uint8_t)((st->date_editor_index + 1U) % 8U);
            lv_group_focus_obj(date_editor_focus_obj(mv, st->date_editor_index));
        } else if(key == LV_KEY_ENTER) {
            if(st->date_editor_index < 6U) {
                st->date_editor_editing = true;
                bind_date_editor_focus(ctx, true);
            } else {
                if(st->date_editor_index == 6U) {
                    UiRequestSetSystemTime req = {
                        .year   = (ROE_S16)st->edit_dt.year,
                        .month  = (ROE_S8)st->edit_dt.month,
                        .day    = (ROE_S8)st->edit_dt.day,
                        .hour   = (ROE_S8)st->edit_dt.hour,
                        .minute = (ROE_S8)st->edit_dt.minute,
                        .second = (ROE_S8)st->edit_dt.second,
                    };
                    (void)ui_ipc_send_set_system_time(&req);
                }
                st->date_editor_open = false;
                lv_obj_set_hidden(mv->date_box, true);
                st->submenu_item_state = RG_ITEM_NAV_STATE;
                bind_submenu_focus(ctx, false);
            }
        }
    } else {
        if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
            int d = (key == LV_KEY_DOWN) ? 1 : -1;
            switch(st->date_editor_index) {
            case 0U:
                st->edit_dt.year += d;
                if(st->edit_dt.year < 2025) st->edit_dt.year = 2025;
                if(st->edit_dt.year > 2199) st->edit_dt.year = 2199;
                break;
            case 1U:
                st->edit_dt.month += d;
                if(st->edit_dt.month < 1) st->edit_dt.month = 12;
                if(st->edit_dt.month > 12) st->edit_dt.month = 1;
                break;
            case 2U: {
                int max_d = (int)ui_media_days_in_month(st->edit_dt.year, st->edit_dt.month);
                st->edit_dt.day += d;
                if(st->edit_dt.day < 1) st->edit_dt.day = (int8_t)max_d;
                if(st->edit_dt.day > max_d) st->edit_dt.day = 1;
                break;
            }
            case 3U:
                st->edit_dt.hour = (int8_t)((st->edit_dt.hour + d + 24) % 24);
                break;
            case 4U:
                st->edit_dt.minute = (int8_t)((st->edit_dt.minute + d + 60) % 60);
                break;
            case 5U:
                st->edit_dt.second = (int8_t)((st->edit_dt.second + d + 60) % 60);
                break;
            default:
                break;
            }
            int max_day = (int)ui_media_days_in_month(st->edit_dt.year, st->edit_dt.month);
            if(st->edit_dt.day > max_day) st->edit_dt.day = (int8_t)max_day;
            rg_menu_view_sync_date_spins(mv, &st->edit_dt);
        } else if(key == LV_KEY_ENTER) {
            st->date_editor_editing = false;
            bind_date_editor_focus(ctx, false);
        }
    }
}

/* ---- 5. L2 子菜单行按键处理 ---- */
static int step_wrap_0_8(int val, uint32_t key)
{
    int next = val + ((key == LV_KEY_DOWN) ? 1 : -1);
    if(next < 0) next = 8;
    if(next > 8) next = 0;
    return next;
}

static void handle_submenu_adjust_key(rg_app_ctx_t * ctx, uint32_t key)
{
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint8_t idx = st->submenu_index;
    int dir = (key == LV_KEY_DOWN) ? 1 : -1;

    switch(st->current_menu_state) {
    case RG_MENU_IMAGE_MODE:
        if(idx == 0U) {
            st->day_night_idx ^= 1U;
            UiRequestAdjustDayNight req = { .mode = st->day_night_idx };
            (void)ui_ipc_send_day_night(&req);
        } else if(idx == 1U) {
            uint8_t cnt = (st->fusion_mode_count >= 2U) ? st->fusion_mode_count : 2U;
            st->fusion_mode_idx = (uint8_t)(((int)st->fusion_mode_idx + dir + (int)cnt) % (int)cnt);
            rg_osd_set_observe_mode(&ctx->views.osd, st->fusion_mode_idx);
            UiRequestSwitchMainObserveMode req = { .mainObserveMode = st->fusion_mode_idx };
            (void)ui_ipc_send_observe_mode(&req);
        } else if(idx == 2U) {
            st->detect_sw_idx ^= 1U;
            UiRequestAdjustRecognitionSwitch req = { .sw = (st->detect_sw_idx == 0U) ? 1U : 0U };
            (void)ui_ipc_send_recognition_switch(&req);
        }
        break;

    case RG_MENU_VISIBLE_PAR:
        if(idx == 0U) {
            st->vis_brightness = step_wrap_0_8(st->vis_brightness, key);
            UiRequestAdjustCameraBrightness req = { .brightness = (ROE_U8)((float)st->vis_brightness * 12.5f) };
            (void)ui_ipc_send_camera_brightness(&req);
        } else if(idx == 1U) {
            st->vis_contrast = step_wrap_0_8(st->vis_contrast, key);
            UiRequestAdjustCameraContrast req = { .contrast = (ROE_U8)((float)st->vis_contrast * 12.5f) };
            (void)ui_ipc_send_camera_contrast(&req);
        } else if(idx == 2U) {
            st->vis_fog_sw_idx ^= 1U;
            UiRequestAdjustFogSwitch req = { .sw = (st->vis_fog_sw_idx == 0U) ? 1U : 0U };
            (void)ui_ipc_send_fog_switch(&req);
        } else if(idx == 3U) {
            st->vis_fog_strength = step_wrap_0_8(st->vis_fog_strength, key);
            UiRequestAdjustFogIntensity req = { .intensity = (ROE_U8)((float)st->vis_fog_strength * 12.5f) };
            (void)ui_ipc_send_fog_intensity(&req);
        }
        break;

    case RG_MENU_INFRARED_PAR:
        if(idx == 0U) {
            st->ir_brightness = step_wrap_0_8(st->ir_brightness, key);
            UiRequestAdjustInfraredBrightness req = { .brightness = (ROE_U8)((float)st->ir_brightness * 12.5f) };
            (void)ui_ipc_send_infrared_brightness(&req);
        } else if(idx == 1U) {
            st->ir_contrast = step_wrap_0_8(st->ir_contrast, key);
            UiRequestAdjustInfraredContrast req = { .contrast = (ROE_U8)((float)st->ir_contrast * 12.5f) };
            (void)ui_ipc_send_infrared_contrast(&req);
        }
        break;

    case RG_MENU_GNSS:
        if(idx == 0U) {
            st->gnss_power_idx ^= 1U;
            bool on = (st->gnss_power_idx == 0U);
            if(on) st->gnss_first_fix = false;
            rg_osd_set_gnss_switch(&ctx->views.osd, on);
            UiRequestAdjustGnssSwitch req = { .sw = on ? 1U : 0U };
            (void)ui_ipc_send_gnss_switch(&req);
        } else if(idx == 1U) {
            st->gnss_sys_idx = (uint8_t)(((int)st->gnss_sys_idx + dir + 4) % 4);
            UiRequestAdjustGnssSystem req = { .system = st->gnss_sys_idx };
            (void)ui_ipc_send_gnss_system(&req);
        }
        break;

    case RG_MENU_COMPASS:
        if(idx == 0U) {
            st->compass_power_idx ^= 1U;
            bool on = (st->compass_power_idx == 0U);
            rg_osd_set_compass_visible(&ctx->views.osd, on, true);
            UiRequestAdjustCompassSwitch req = { .sw = on ? 1U : 0U };
            (void)ui_ipc_send_compass_switch(&req);
        } else if(idx == 2U) {
            if(key == LV_KEY_UP && st->declination_total <= 17900) st->declination_total += 100;
            if(key == LV_KEY_DOWN && st->declination_total >= -17900) st->declination_total -= 100;
            UiRequestSetCompassDeclination req = { .declination = (float)st->declination_total / 100.0f };
            (void)ui_ipc_send_set_compass_declination(&req);
        } else if(idx == 3U) {
            if(key == LV_KEY_UP && st->declination_total < 18000) st->declination_total += 1;
            if(key == LV_KEY_DOWN && st->declination_total > -18000) st->declination_total -= 1;
            UiRequestSetCompassDeclination req = { .declination = (float)st->declination_total / 100.0f };
            (void)ui_ipc_send_set_compass_declination(&req);
        }
        break;

    case RG_MENU_SETTINGS:
        if(idx == 0U) {
            st->lang_idx = (uint8_t)(((int)st->lang_idx + dir + 4) % 4);
            (void)ui_i18n_select_by_lang_id((int)st->lang_idx);
            UiRequestSaveLanguageConfig req = { .langType = st->lang_idx };
            (void)ui_ipc_send_save_language_config(&req);
            ui_i18n_notify_listeners();
        } else if(idx == 4U) {
            st->wifi_sw_idx ^= 1U;
            bool on = (st->wifi_sw_idx == 0U);
            rg_osd_set_wifi(&ctx->views.osd, on);
            UiRequestAdjustWifiSwitch req = { .sw = on ? 1U : 0U };
            (void)ui_ipc_send_wifi_switch(&req);
        }
        break;

    case RG_MENU_PSEUDOCOLOR:
        if(idx == 0U) {
            st->pseudo_pre_idx = st->pseudo_idx;
            st->pseudo_idx = (uint8_t)(((int)st->pseudo_idx + dir + 8) % 8);
            UiRequestAdjustInfraredPseudoColor req = { .mode = st->pseudo_idx };
            (void)ui_ipc_send_infrared_pseudo_color(&req);
            return; /* 伪彩标签由响应回调刷新 */
        }
        break;

    case RG_MENU_RANGEFINDER:
        if(idx == 0U) {
            st->range_power_idx ^= 1U;
            bool on = (st->range_power_idx == 0U);
            rg_osd_set_rangefinder_on(&ctx->views.osd, on);
            UiRequestRangeFinderOperate req = { .sw = on ? 1 : 0, .rangeSwitch = -1 };
            (void)ui_ipc_send_range_finder_operate(&req);
        } else if(idx == 1U) {
            st->range_freq_idx ^= 1U;
            if(st->range_freq_idx == 0U && st->range_dur_idx != 0U) {
                st->range_dur_idx = 0U;
                UiRequestAdjustRangeDuration dur = { .duration = 0 };
                (void)ui_ipc_send_adjust_range_duration(&dur);
            } else if(st->range_freq_idx == 1U && st->range_dur_idx == 0U) {
                st->range_dur_idx = 4U;
                UiRequestAdjustRangeDuration dur = { .duration = -1 };
                (void)ui_ipc_send_adjust_range_duration(&dur);
            }
            UiRequestAdjustRangeFrequency freq = { .freq = st->range_freq_idx };
            (void)ui_ipc_send_range_frequency(&freq);
        } else if(idx == 2U) {
            static const ROE_S8 k_dur_vals[5] = { 0, 10, 30, 60, -1 };
            st->range_dur_idx = (uint8_t)(((int)st->range_dur_idx + dir + 5) % 5);
            if(st->range_dur_idx == 0U && st->range_freq_idx != 0U) {
                st->range_freq_idx = 0U;
                UiRequestAdjustRangeFrequency freq = { .freq = 0U };
                (void)ui_ipc_send_range_frequency(&freq);
            } else if(st->range_dur_idx != 0U && st->range_freq_idx == 0U) {
                st->range_freq_idx = 1U;
                UiRequestAdjustRangeFrequency freq = { .freq = 1U };
                (void)ui_ipc_send_range_frequency(&freq);
            }
            UiRequestAdjustRangeDuration dur = { .duration = k_dur_vals[st->range_dur_idx] };
            (void)ui_ipc_send_adjust_range_duration(&dur);
        }
        break;

    case RG_MENU_DISPLAY:
        if(idx == 0U) {
            st->pip_power_idx ^= 1U;
            UiRequestAdjustPipSwitch req = { .sw = (st->pip_power_idx == 0U) ? 1U : 0U };
            (void)ui_ipc_send_pip_switch(&req);
        } else if(idx == 1U) {
            st->exp_power_idx ^= 1U;
            UiRequestAdjustExtendDisplaySwitch req = { .sw = (st->exp_power_idx == 0U) ? 1U : 0U };
            (void)ui_ipc_send_extend_display_switch(&req);
        } else if(idx == 2U) {
            UiRequestAdjustVideoZoom req = { .direction = (key == LV_KEY_DOWN) ? 1U : 0U };
            (void)ui_ipc_send_video_zoom(&req);
            return;
        } else if(idx == 3U) {
            st->disp_brightness = step_wrap_0_8(st->disp_brightness, key);
            UiRequestAdjustMainDisplayBrightness req = { .brightness = (ROE_U8)((float)st->disp_brightness * 12.5f) };
            (void)ui_ipc_send_main_display_brightness(&req);
        } else if(idx == 4U) {
            st->disp_contrast = step_wrap_0_8(st->disp_contrast, key);
            UiRequestAdjustMainDisplayContrast req = { .contrast = (ROE_U8)((float)st->disp_contrast * 12.5f) };
            (void)ui_ipc_send_main_display_contrast(&req);
        }
        break;

    case RG_MENU_PANTILT:
        if(idx <= 3U) {
            uint8_t * ptrs[4] = { &st->ptz_up_idx, &st->ptz_down_idx, &st->ptz_left_idx, &st->ptz_right_idx };
            uint8_t toggled = (*ptrs[idx]) ^ 1U;
            ROE_U8 p_dir = (idx < 2U) ? 1U : 0U;
            ROE_U8 active_cmd = (idx == 0U || idx == 3U) ? 1U : 2U;
            UiRequestPanTiltMoveControl req = {
                .direction = p_dir,
                .ctrlType  = (toggled == 0U) ? active_cmd : 0U,
            };
            (void)ui_ipc_send_pantilt_move_control(&req);
            return; /* 云台运行状态由 PANTILT_H/V_RUNNING 通知刷新 */
        } else if(idx == 4U) {
            st->ptz_h_speed += dir;
            if(st->ptz_h_speed < 1) st->ptz_h_speed = 1;
            if(st->ptz_h_speed > 8) st->ptz_h_speed = 8;
            UiRequestPanTiltSpeedControl req = {
                .direction = 0U,
                .ctrlType  = (ROE_U8)(st->ptz_h_speed * 13 - 1),
            };
            (void)ui_ipc_send_pantilt_speed_control(&req);
        } else if(idx == 5U) {
            st->ptz_v_speed += dir;
            if(st->ptz_v_speed < 1) st->ptz_v_speed = 1;
            if(st->ptz_v_speed > 8) st->ptz_v_speed = 8;
            UiRequestPanTiltSpeedControl req = {
                .direction = 1U,
                .ctrlType  = (ROE_U8)(st->ptz_v_speed * 13 - 1),
            };
            (void)ui_ipc_send_pantilt_speed_control(&req);
        }
        break;

    default:
        break;
    }

    rg_menu_view_populate_submenu(mv, st, st->current_menu_state);
    rg_mc_row_set_selected(&mv->submenu_rows[idx], true);
}

static void submenu_row_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(st->submenu_item_state == RG_ITEM_NAV_STATE) {
        if(key == LV_KEY_UP) {
            st->submenu_index = (uint8_t)((st->submenu_index + st->submenu_count - 1U) % st->submenu_count);
            lv_group_focus_obj(mv->submenu_rows[st->submenu_index].root);
        } else if(key == LV_KEY_DOWN) {
            st->submenu_index = (uint8_t)((st->submenu_index + 1U) % st->submenu_count);
            lv_group_focus_obj(mv->submenu_rows[st->submenu_index].root);
        } else if(key == LV_KEY_ENTER) {
            if(st->submenu_index == st->submenu_count - 1U) {
                rg_menu_return_to_top(ctx, st->current_menu_state);
                return;
            }
            st->submenu_item_state = RG_ITEM_SELECT_STATE;
            bind_submenu_focus(ctx, true);

            /* 处理点击即触发 L3 面板或弹窗的特殊行 */
            if(st->current_menu_state == RG_MENU_INFRARED_PAR && st->submenu_index == 2U) {
                open_badpixel_l3(ctx);
            } else if(st->current_menu_state == RG_MENU_COMPASS && st->submenu_index == 1U) {
                open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_ASK,
                                   ui_i18n_tr("确定进行电子罗盘校准？"), true, true, RG_HINT_OFFSET_X);
            } else if(st->current_menu_state == RG_MENU_COMPASS && st->submenu_index == 4U) {
                open_window_dialog(ctx, RG_HINT_COMPASS_SAVE,
                                   ui_i18n_tr("确定保存结果？"), true, true, RG_HINT_OFFSET_X);
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 1U) {
                open_window_dialog(ctx, RG_HINT_FACTORY_RESET_ASK,
                                   ui_i18n_tr("确定恢复出厂设置？"), true, true, RG_HINT_OFFSET_X);
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 2U) {
                open_window_dialog(ctx, RG_HINT_FORMAT_SD_ASK,
                                   ui_i18n_tr("确定格式化SD卡？"), true, true, RG_HINT_OFFSET_X);
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 3U) {
                open_date_editor(ctx);
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 5U) {
                (void)ui_ipc_send_get_wifi_info();
            } else if(st->current_menu_state == RG_MENU_SETTINGS && st->submenu_index == 6U) {
                (void)ui_ipc_send_get_app_version();
            }
        }
    } else {
        if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
            handle_submenu_adjust_key(ctx, key);
        } else if(key == LV_KEY_ENTER) {
            st->submenu_item_state = RG_ITEM_NAV_STATE;
            bind_submenu_focus(ctx, false);
        }
    }
}

/* ---- 6. 全局关机弹窗、测距提示与自检确认事件 ---- */
static void restore_focus_after_global_dlg(rg_app_ctx_t * ctx)
{
    rg_state_t * st = &ctx->state;
    if(st->badpixel_open) {
        bind_badpixel_focus(ctx, st->badpixel_item_state == RG_ITEM_SELECT_STATE);
    } else if(st->date_editor_open) {
        bind_date_editor_focus(ctx, st->date_editor_editing);
    } else if(st->hint_mode != RG_HINT_NONE) {
        bool ok_v = !lv_obj_is_hidden(ctx->views.menu.window_ok);
        bool can_v = !lv_obj_is_hidden(ctx->views.menu.window_cancel);
        bind_window_focus(ctx, ok_v, can_v, st->hint_btn_index);
    } else if(st->current_menu_state != RG_MENU_NONE) {
        bind_submenu_focus(ctx, st->submenu_item_state == RG_ITEM_SELECT_STATE);
    } else if(st->top_menu_open) {
        bind_top_focus_group(ctx, st->top_current_slot, false);
    } else if(st->in_playback_list || st->in_video_play) {
        rg_playback_restore_focus(ctx);
    } else {
        lv_group_t * grp = ui_keypad_get_group();
        if(grp != NULL) lv_group_remove_all_objs(grp);
    }
}

static void shutdown_dlg_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint8_t btn_idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        st->shutdown_btn_index = (btn_idx == 0U) ? 1U : 0U;
        lv_group_focus_obj(st->shutdown_btn_index == 0U ? mv->dialog_ok : mv->dialog_cancel);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(btn_idx == 0U) {
        (void)ui_ipc_send_shutdown();
        lv_obj_set_hidden(mv->dialog_box, true);
        lv_label_set_text(mv->hint_label, ui_i18n_tr("正在关机，请勿进行任何操作"));
        lv_obj_align(mv->hint_box, LV_ALIGN_CENTER, 0, -100);
        lv_obj_set_hidden(mv->hint_box, false);
    } else {
        lv_obj_set_hidden(mv->dialog_box, true);
        st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SHUTDOWN;
        if(st->dialog_layer_mask == 0U) {
            (void)ui_ipc_send_exit_dialog_box();
            restore_focus_after_global_dlg(ctx);
        } else if((st->dialog_layer_mask & RG_DLG_LAYER_RANGE_TIP) != 0U) {
            lv_group_t * grp = ui_keypad_get_group();
            lv_group_remove_all_objs(grp);
            lv_group_add_obj(grp, mv->hint_box);
            lv_group_focus_obj(mv->hint_box);
        }
    }
}

static void hint_tip_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key != LV_KEY_ENTER) return;

    lv_obj_set_hidden(mv->hint_box, true);
    st->dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_RANGE_TIP;
    if(st->dialog_layer_mask == 0U) {
        (void)ui_ipc_send_exit_dialog_box();
        restore_focus_after_global_dlg(ctx);
    } else if((st->dialog_layer_mask & RG_DLG_LAYER_SHUTDOWN) != 0U) {
        lv_group_t * grp = ui_keypad_get_group();
        lv_group_remove_all_objs(grp);
        lv_group_add_obj(grp, mv->dialog_ok);
        lv_group_add_obj(grp, mv->dialog_cancel);
        lv_group_focus_obj(mv->dialog_cancel);
    }
}

void rg_menu_exit_self_test(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    lv_screen_load(ctx->views.osd.main_screen);
    if(ctx->state.dialog_layer_mask == RG_DLG_LAYER_SELFTEST) {
        ctx->state.dialog_layer_mask = 0U;
        (void)ui_ipc_send_exit_dialog_box();
        restore_focus_after_global_dlg(ctx);
    } else {
        ctx->state.dialog_layer_mask &= (uint8_t)~RG_DLG_LAYER_SELFTEST;
    }
}

static void self_test_btn_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    if(lv_indev_get_key(lv_indev_active()) == LV_KEY_ENTER) {
        rg_menu_exit_self_test(ctx);
    }
}

/* ---- 7. IPC 通知/响应驱动的弹窗更新 ---- */
void rg_menu_on_calibration_score(rg_app_ctx_t * ctx, const UiNotificationCompassCalibrationScore * score)
{
    if(ctx == NULL || score == NULL) return;
    char msg[512];
    if(score->score <= 100U) {
        if(score->score < 10U) {
            snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s%u\n%s%u\n%s%u",
                     ui_i18n_tr("请先将设备水平旋转360度"),
                     ui_i18n_tr("再将设备抬头45°旋转360度"),
                     ui_i18n_tr("最后将设备低头45°旋转360度"),
                     ui_i18n_tr("校准失败 得分："), (unsigned)score->score,
                     ui_i18n_tr("总采样点数："), (unsigned)score->totalPoints,
                     ui_i18n_tr("已采样点数："), (unsigned)score->calibratedPoints);
        } else {
            snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s%u\n%s%u\n%s%u\n%s",
                     ui_i18n_tr("请先将设备水平旋转360度"),
                     ui_i18n_tr("再将设备抬头45°旋转360度"),
                     ui_i18n_tr("最后将设备低头45°旋转360度"),
                     ui_i18n_tr("校准成功 得分："), (unsigned)score->score,
                     ui_i18n_tr("总采样点数："), (unsigned)score->totalPoints,
                     ui_i18n_tr("已采样点数："), (unsigned)score->calibratedPoints,
                     ui_i18n_tr("确定保存结果？"));
        }
        open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_END, msg, true, true, RG_HINT_CALIB_OFFSET_X);
    } else {
        snprintf(msg, sizeof(msg), "%s\n%s\n%s\n%s\n%s%u\n%s%u",
                 ui_i18n_tr("请先将设备水平旋转360度"),
                 ui_i18n_tr("再将设备抬头45°旋转360度"),
                 ui_i18n_tr("最后将设备低头45°旋转360度"),
                 ui_i18n_tr("校准中"),
                 ui_i18n_tr("总采样点数："), (unsigned)score->totalPoints,
                 ui_i18n_tr("已采样点数："), (unsigned)score->calibratedPoints);
        open_window_dialog(ctx, RG_HINT_COMPASS_CALIB_RUN, msg, false, true, RG_HINT_CALIB_OFFSET_X);
    }
}

void rg_menu_on_wifi_info(rg_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi)
{
    if(ctx == NULL || wifi == NULL) return;
    memcpy(ctx->state.wifi_ssid, wifi->ssid, sizeof(ctx->state.wifi_ssid));
    memcpy(ctx->state.wifi_password, wifi->password, sizeof(ctx->state.wifi_password));
    memcpy(ctx->state.wifi_url, wifi->video_url, sizeof(ctx->state.wifi_url));

    char msg[1024];
    snprintf(msg, sizeof(msg), "%s%s\n%s%s\n%s%s",
             ui_i18n_tr("热点名称："), ctx->state.wifi_ssid,
             ui_i18n_tr("密码："), ctx->state.wifi_password,
             ui_i18n_tr("视频地址："), ctx->state.wifi_url);
    open_window_dialog(ctx, RG_HINT_WIFI_INFO, msg, true, false, RG_HINT_OFFSET_X);
}

void rg_menu_on_version_info(rg_app_ctx_t * ctx, const char * version)
{
    if(ctx == NULL || version == NULL) return;
    snprintf(ctx->state.version_str, sizeof(ctx->state.version_str), "%s", version);
    open_window_dialog(ctx, RG_HINT_VERSION_INFO, ctx->state.version_str, true, false, RG_HINT_OFFSET_X);
}

void rg_menu_on_restore_factory_rsp(rg_app_ctx_t * ctx, uint8_t result)
{
    if(ctx == NULL) return;
    const char * msg = (result == 0U) ? ui_i18n_tr("恢复出厂设置完成")
                                      : ui_i18n_tr("恢复出厂设置失败");
    open_window_dialog(ctx, RG_HINT_FACTORY_RESET_END, msg, true, false, RG_HINT_OFFSET_X);
}

void rg_menu_on_format_disk_rsp(rg_app_ctx_t * ctx, uint8_t result)
{
    if(ctx == NULL) return;
    const char * msg = (result == 0U) ? ui_i18n_tr("SD卡格式化完成")
                                      : ui_i18n_tr("SD卡格式化失败");
    open_window_dialog(ctx, RG_HINT_FORMAT_SD_END, msg, true, false, RG_HINT_OFFSET_X);
}

void rg_menu_on_pseudocolor_rsp(rg_app_ctx_t * ctx, uint8_t result)
{
    if(ctx == NULL) return;
    if(result != 0U) {
        ctx->state.pseudo_idx = ctx->state.pseudo_pre_idx;
    }
    if(ctx->state.current_menu_state == RG_MENU_PSEUDOCOLOR) {
        rg_menu_view_populate_submenu(&ctx->views.menu, &ctx->state, RG_MENU_PSEUDOCOLOR);
        if(ctx->state.submenu_item_state == RG_ITEM_SELECT_STATE) {
            rg_mc_row_set_selected(&ctx->views.menu.submenu_rows[0], true);
        }
    }
}

void rg_menu_on_dialog_display(rg_app_ctx_t * ctx, const UiNotificationDialogBoxDisplay * dlg)
{
    if(ctx == NULL || dlg == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_menu_view_t * mv = &ctx->views.menu;
    lv_group_t * grp = ui_keypad_get_group();

    if(dlg->dialogType == 2U) {
        st->dialog_layer_mask |= RG_DLG_LAYER_SHUTDOWN;
        st->shutdown_btn_index = 1U;
        lv_label_set_text(mv->dialog_text, ui_i18n_tr("确定关机？"));
        lv_obj_set_hidden(mv->dialog_box, false);
        if(grp != NULL) {
            lv_group_remove_all_objs(grp);
            lv_group_add_obj(grp, mv->dialog_ok);
            lv_group_add_obj(grp, mv->dialog_cancel);
            lv_group_focus_obj(mv->dialog_cancel);
        }
    } else if(dlg->dialogType == 4U) {
        st->dialog_layer_mask |= RG_DLG_LAYER_RANGE_TIP;
        lv_label_set_text(mv->hint_label, ui_i18n_tr("请先打开测距机"));
        lv_obj_align(mv->hint_box, LV_ALIGN_TOP_MID, 0, 100);
        lv_obj_set_hidden(mv->hint_box, false);
        if(grp != NULL) {
            lv_group_remove_all_objs(grp);
            lv_group_add_obj(grp, mv->hint_box);
            lv_group_focus_obj(mv->hint_box);
        }
    } else if(dlg->dialogType == 0U && dlg->option == 1U) {
        lv_obj_set_hidden(mv->dialog_box, true);
        lv_obj_set_hidden(mv->hint_box, true);
        bool had_selftest = ((st->dialog_layer_mask & RG_DLG_LAYER_SELFTEST) != 0U);
        st->dialog_layer_mask = had_selftest ? RG_DLG_LAYER_SELFTEST : 0U;
        if(!had_selftest) {
            (void)ui_ipc_send_exit_dialog_box();
            restore_focus_after_global_dlg(ctx);
        }
    }
}

void rg_menu_ctrl_bind(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_menu_view_t * mv = &ctx->views.menu;

    for(uint32_t i = 0; i < RG_MAX_TOP_ICONS; i++) {
        lv_obj_add_event_cb(mv->top_icons[i], top_icon_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    for(uint32_t i = 0; i < RG_MAX_SUBMENU_ROWS; i++) {
        lv_obj_add_event_cb(mv->submenu_rows[i].root, submenu_row_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    for(uint32_t i = 1; i < RG_BADPIXEL_ROWS; i++) {
        lv_obj_add_event_cb(mv->badpixel_rows[i].root, badpixel_row_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    lv_obj_add_event_cb(mv->window_ok, window_btn_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(mv->window_cancel, window_btn_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);

    for(uint32_t i = 0; i < 6U; i++) {
        lv_obj_add_event_cb(mv->date_spins[i].num_label, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    lv_obj_add_event_cb(mv->date_ok, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)6U);
    lv_obj_add_event_cb(mv->date_cancel, date_editor_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)7U);

    lv_obj_add_event_cb(mv->dialog_ok, shutdown_dlg_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(mv->dialog_cancel, shutdown_dlg_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(mv->hint_box, hint_tip_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_add_event_cb(ctx->views.self_test.confirm_box, self_test_btn_event_cb, LV_EVENT_ALL, NULL);
}

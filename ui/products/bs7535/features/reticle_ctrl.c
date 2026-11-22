#include "ui/products/bs7535/features/reticle_ctrl.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/products/bs7535/features/menu_nav.h"

#define BS_RET_DIST_FIRST_PAGE 2U
#define BS_RET_DIST_OTHER_PAGE 10U

static inline ROE_U8 ui_idx_to_proto(uint8_t idx0)
{
    return (ROE_U8)(idx0 + 1U);
}

static inline uint8_t proto_idx_to_ui(ROE_U8 idx1)
{
    return (idx1 > 0U) ? (uint8_t)(idx1 - 1U) : 0U;
}

static uint8_t calc_dist_pages(uint8_t dist_cnt)
{
    if(dist_cnt <= BS_RET_DIST_FIRST_PAGE) return 1U;
    uint8_t remain = (uint8_t)(dist_cnt - BS_RET_DIST_FIRST_PAGE);
    uint8_t extra = (uint8_t)((remain + BS_RET_DIST_OTHER_PAGE - 1U) / BS_RET_DIST_OTHER_PAGE);
    return (uint8_t)(1U + (extra > 0U ? extra : 1U));
}

static uint8_t dist_page_from_idx(uint8_t entry_idx)
{
    if(entry_idx < BS_RET_DIST_FIRST_PAGE) return 0U;
    return (uint8_t)(1U + ((entry_idx - BS_RET_DIST_FIRST_PAGE) / BS_RET_DIST_OTHER_PAGE));
}

static void calc_dist_page_range(uint8_t page, uint8_t dist_cnt, uint8_t * out_start, uint8_t * out_show)
{
    if(page == 0U) {
        *out_start = 0U;
        *out_show = (dist_cnt < BS_RET_DIST_FIRST_PAGE) ? dist_cnt : BS_RET_DIST_FIRST_PAGE;
        return;
    }
    uint8_t start = (uint8_t)(BS_RET_DIST_FIRST_PAGE + (page - 1U) * BS_RET_DIST_OTHER_PAGE);
    *out_start = start;
    if(start >= dist_cnt) {
        *out_show = 0U;
        return;
    }
    uint8_t left = (uint8_t)(dist_cnt - start);
    *out_show = (left < BS_RET_DIST_OTHER_PAGE) ? left : BS_RET_DIST_OTHER_PAGE;
}

static int find_dist_idx_by_tag(const bs_reticle_gun_t * gun, uint8_t tag_idx)
{
    if(gun == NULL) return -1;
    uint8_t n = (gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : BS_RETICLE_MAX_DIST_ITEMS;
    for(uint8_t i = 0; i < n; i++) {
        if(gun->items[i].tag_idx == tag_idx) return (int)i;
    }
    return -1;
}

static int find_dist_idx_by_obj(const bs_app_ctx_t * ctx, const lv_obj_t * obj)
{
    if(ctx == NULL || obj == NULL) return -1;
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL) return -1;
    uint8_t n = (gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : BS_RETICLE_MAX_DIST_ITEMS;
    for(uint8_t i = 0; i < n; i++) {
        if(ctx->views.menu.reticle_dist_rows[i].root == obj) return (int)i;
    }
    return -1;
}

static void sync_selected_to_active_tag(bs_app_ctx_t * ctx)
{
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || gun->count == 0U) {
        ctx->reticle_selected_idx = 0U;
        return;
    }
    int idx = find_dist_idx_by_tag(gun, ctx->state.reticle.active_dist_tag);
    if(idx >= 0) {
        ctx->reticle_selected_idx = (uint8_t)idx;
    } else if(ctx->reticle_selected_idx >= gun->count) {
        ctx->reticle_selected_idx = (uint8_t)(gun->count - 1U);
    }
}

static void set_selected_distance_editing(bs_app_ctx_t * ctx, bool editing)
{
    sync_selected_to_active_tag(ctx);
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || ctx->reticle_selected_idx >= gun->count) return;
    lv_obj_t * row = ctx->views.menu.reticle_dist_rows[ctx->reticle_selected_idx].root;
    if(row != NULL) lv_obj_set_state(row, LV_STATE_USER_1, editing);
}

static void clear_reticle_edit_states(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * rows[] = {
        m->reticle_profile.root,  m->reticle_style.root,   m->reticle_color.root,
        m->reticle_add_dist.root, m->reticle_save.root,    m->dist_calibration.root,
        m->dist_modify.root,      m->cal_zero_x.root,      m->cal_zero_y.root,
        m->cal_zero_clear.root,   m->cal_digital_zoom.root,
    };
    for(size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        if(rows[i] != NULL) lv_obj_set_state(rows[i], LV_STATE_USER_1, false);
    }
    for(uint32_t i = 0; i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
        if(m->reticle_dist_rows[i].root != NULL) {
            lv_obj_set_state(m->reticle_dist_rows[i].root, LV_STATE_USER_1, false);
        }
    }
}

static void set_l2_fixed_rows_hidden(bs_menu_view_t * m, bool hide)
{
    lv_obj_t * rows[] = {
        m->reticle_visible.root,  m->reticle_rotate.root, m->reticle_profile.root,
        m->reticle_style.root,    m->reticle_color.root,  m->reticle_reset.root,
        m->reticle_add_dist.root, m->reticle_save.root,
    };
    for(size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        if(rows[i] != NULL) lv_obj_set_hidden(rows[i], hide);
    }
}

static void apply_l2_page_visibility(bs_app_ctx_t * ctx, uint8_t * out_start, uint8_t * out_show)
{
    bs_menu_view_t * m = &ctx->views.menu;
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    uint8_t dist_cnt = (gun != NULL && gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : 0U;
    uint8_t pages = calc_dist_pages(dist_cnt);
    if(pages == 0U) pages = 1U;
    if(ctx->state.reticle.dist_page >= pages) {
        ctx->state.reticle.dist_page = (uint8_t)(pages - 1U);
    }

    uint8_t start = 0U, show_n = 0U;
    calc_dist_page_range(ctx->state.reticle.dist_page, dist_cnt, &start, &show_n);
    set_l2_fixed_rows_hidden(m, ctx->state.reticle.dist_page != 0U);

    for(uint8_t i = 0; i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
        bool in_range = (i < dist_cnt) && (i >= start) && (i < (uint8_t)(start + show_n));
        lv_obj_set_hidden(m->reticle_dist_rows[i].root, !in_range);
    }

    if(out_start != NULL) *out_start = start;
    if(out_show != NULL) *out_show = show_n;
}

static void sync_gun_and_global_to_ui(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    bs_reticle_state_t * r = &ctx->state.reticle;
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(r);

    bs_row_switch_set_checked(&m->reticle_visible, r->visible);
    bs_row_switch_set_checked(&m->reticle_rotate, r->rotate);
    bs_row_switch_set_checked(&m->row_ballistic, r->ballistic);

    lv_label_set_text_fmt(m->reticle_profile.label, "G%u", (unsigned)(r->cur_gun + 1U));
    if(gun != NULL) {
        lv_label_set_text_fmt(m->reticle_style.label, "S%u", (unsigned)gun->style);
        lv_label_set_text_fmt(m->reticle_color.label, "C%u", (unsigned)gun->color);

        uint8_t n = (gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : BS_RETICLE_MAX_DIST_ITEMS;
        uint8_t prim = (gun->default_idx < n) ? gun->default_idx : 0U;
        for(uint8_t i = 0; i < n; i++) {
            lv_label_set_text_fmt(m->reticle_dist_rows[i].label, "%u", (unsigned)gun->items[i].dist);
            lv_obj_set_state(m->reticle_dist_rows[i].root, LV_STATE_USER_2, i == prim);
        }
    }
    bs_status_bar_update_reticle_summary(&ctx->views.status_bar, &ctx->state);
}

static void refresh_calibration_ui(bs_app_ctx_t * ctx)
{
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || ctx->reticle_selected_idx >= gun->count) return;
    const bs_reticle_zero_t * z = &gun->items[ctx->reticle_selected_idx].zero;
    bs_menu_view_t * m = &ctx->views.menu;

    lv_label_set_text_fmt(m->cal_zero_x.label, "%d", (int)z->rel_x);
    lv_label_set_text_fmt(m->cal_zero_y.label, "%d", (int)z->rel_y);
    bs_reticle_refresh_calib_zoom(ctx);
    bs_reticle_refresh_calib_freeze(ctx);
}

void bs_reticle_refresh_calib_zoom(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    lv_label_set_text_fmt(ctx->views.menu.cal_digital_zoom.label,
                          "%.*f",
                          (int)ctx->state.zoom_precision,
                          (double)ctx->state.zoom_value);
}

void bs_reticle_refresh_calib_freeze(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_row_switch_set_checked(&ctx->views.menu.cal_freeze, ctx->state.freeze_on);
}

static void rebuild_l2_focus(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    uint8_t start = 0U, show_n = 0U;
    apply_l2_page_visibility(ctx, &start, &show_n);

    ui_focus_clear();
    if(ctx->state.reticle.dist_page == 0U) {
        lv_obj_t * fixed_rows[] = {
            m->reticle_visible.root,  m->reticle_rotate.root, m->reticle_profile.root,
            m->reticle_style.root,    m->reticle_color.root,  m->reticle_reset.root,
            m->reticle_add_dist.root, m->reticle_save.root,
        };
        for(size_t i = 0; i < sizeof(fixed_rows) / sizeof(fixed_rows[0]); i++) {
            (void)ui_focus_add(fixed_rows[i]);
        }
    }
    for(uint8_t i = 0; i < show_n; i++) {
        (void)ui_focus_add(m->reticle_dist_rows[start + i].root);
    }
    lv_obj_update_layout(m->reticle_rows_box);
    lv_obj_scroll_to_y(m->reticle_rows_box, 0, LV_ANIM_OFF);
}

static void rebuild_l3_focus(bs_app_ctx_t * ctx, lv_obj_t * target)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * objs[] = {
        m->dist_calibration.root, m->dist_set_primary.root,
        m->dist_modify.root,      m->dist_delete.root,
    };
    (void)ui_focus_set_list(objs, 4U, target ? target : objs[0]);
}

static void rebuild_l4_focus(bs_app_ctx_t * ctx, lv_obj_t * target)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * objs[] = {
        m->cal_zero_x.root,      m->cal_zero_y.root, m->cal_zero_clear.root,
        m->cal_digital_zoom.root, m->cal_freeze.root,
    };
    (void)ui_focus_set_list(objs, 5U, target ? target : objs[0]);
}

static void focus_distance_in_l2(bs_app_ctx_t * ctx, uint8_t entry_idx)
{
    if(!ctx->state.reticle.opened) return;
    bs_menu_view_t * m = &ctx->views.menu;
    if(lv_obj_is_hidden(m->reticle_container)) return;

    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    uint8_t dist_cnt = (gun != NULL && gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : 0U;
    if(dist_cnt == 0U) {
        ctx->state.reticle.dist_page = 0U;
        rebuild_l2_focus(ctx);
        (void)ui_focus_obj(m->reticle_add_dist.root);
        return;
    }
    if(entry_idx >= dist_cnt) entry_idx = (uint8_t)(dist_cnt - 1U);
    ctx->reticle_selected_idx = entry_idx;
    ctx->state.reticle.active_dist_tag = gun->items[entry_idx].tag_idx;
    ctx->state.reticle.dist_page = dist_page_from_idx(entry_idx);

    rebuild_l2_focus(ctx);
    (void)ui_focus_obj(m->reticle_dist_rows[entry_idx].root);
}

static void hide_all_reticle_submenus(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->reticle_container, true);
    lv_obj_set_hidden(m->distance_container, true);
    lv_obj_set_hidden(m->calibration_container, true);
    bs_menu_relayout(ctx);
}

static void show_l2_reticle(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->reticle_container, false);
    lv_obj_set_hidden(m->distance_container, true);
    lv_obj_set_hidden(m->calibration_container, true);

    clear_reticle_edit_states(ctx);
    sync_gun_and_global_to_ui(ctx);
    rebuild_l2_focus(ctx);
    set_selected_distance_editing(ctx, false);

    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun != NULL && gun->count > 0U) {
        ctx->state.reticle.active_dist_tag = gun->default_idx;
        sync_selected_to_active_tag(ctx);
    }
    (void)ui_focus_obj(m->reticle_visible.root);
    bs_menu_relayout(ctx);
}

static void show_l3_distance(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->distance_container, false);
    lv_obj_set_hidden(m->calibration_container, true);

    clear_reticle_edit_states(ctx);
    sync_selected_to_active_tag(ctx);
    set_selected_distance_editing(ctx, true);
    rebuild_l3_focus(ctx, m->dist_calibration.root);
    bs_menu_relayout(ctx);
}

static void send_shoot_pos_move(bs_app_ctx_t * ctx, ROE_S8 move_dir)
{
    UiRequestWeaponSetShootPosition req = {
        .videoChannel = 0U,
        .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
        .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
        .moveDir = move_dir,
    };
    (void)ui_ipc_send_weapon_set_shoot_position(&req);
}

static void show_l4_calibration(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    send_shoot_pos_move(ctx, 0); /* 0 = 进入校准 */

    lv_obj_set_hidden(m->l1_windows[1], true);
    lv_obj_set_hidden(m->l1_title, true);
    lv_obj_set_hidden(m->reticle_container, true);
    lv_obj_set_hidden(m->distance_container, true);
    lv_obj_set_hidden(m->calibration_container, false);

    clear_reticle_edit_states(ctx);
    sync_selected_to_active_tag(ctx);
    refresh_calibration_ui(ctx);
    set_selected_distance_editing(ctx, true);

    rebuild_l4_focus(ctx, m->cal_zero_x.root);
    bs_menu_relayout(ctx);
}

static bool is_l2_fixed_row(const bs_menu_view_t * m, const lv_obj_t * obj)
{
    return obj == m->reticle_visible.root || obj == m->reticle_rotate.root ||
           obj == m->reticle_profile.root || obj == m->reticle_style.root ||
           obj == m->reticle_color.root || obj == m->reticle_reset.root ||
           obj == m->reticle_add_dist.root || obj == m->reticle_save.root;
}

static bool is_l3_row(const bs_menu_view_t * m, const lv_obj_t * obj)
{
    return obj == m->dist_calibration.root || obj == m->dist_set_primary.root ||
           obj == m->dist_modify.root || obj == m->dist_delete.root;
}

static bool is_l4_row(const bs_menu_view_t * m, const lv_obj_t * obj)
{
    return obj == m->cal_zero_x.root || obj == m->cal_zero_y.root ||
           obj == m->cal_zero_clear.root || obj == m->cal_digital_zoom.root ||
           obj == m->cal_freeze.root;
}

static void reload_reticle_from_state(bs_app_ctx_t * ctx)
{
    if(!ctx->state.reticle.opened) {
        sync_gun_and_global_to_ui(ctx);
        return;
    }

    bs_menu_view_t * m = &ctx->views.menu;
    bool l4_vis = !lv_obj_is_hidden(m->calibration_container);
    bool l3_vis = !l4_vis && !lv_obj_is_hidden(m->distance_container);
    bool l2_vis = !l4_vis && !l3_vis && !lv_obj_is_hidden(m->reticle_container);

    lv_obj_t * focused = ui_focus_get_focused();
    bool had_user1 = (focused != NULL) ? lv_obj_has_state(focused, LV_STATE_USER_1) : false;
    int restore_dist_idx = find_dist_idx_by_obj(ctx, focused);

    sync_gun_and_global_to_ui(ctx);
    sync_selected_to_active_tag(ctx);

    if(l4_vis) {
        apply_l2_page_visibility(ctx, NULL, NULL);
        refresh_calibration_ui(ctx);
        set_selected_distance_editing(ctx, true);
        lv_obj_t * target = is_l4_row(m, focused) ? focused : m->cal_zero_x.root;
        rebuild_l4_focus(ctx, target);
        if(is_l4_row(m, focused) && had_user1) lv_obj_set_state(focused, LV_STATE_USER_1, true);
        return;
    }
    if(l3_vis) {
        apply_l2_page_visibility(ctx, NULL, NULL);
        set_selected_distance_editing(ctx, true);
        lv_obj_t * target = is_l3_row(m, focused) ? focused : m->dist_calibration.root;
        rebuild_l3_focus(ctx, target);
        if(is_l3_row(m, focused) && had_user1) lv_obj_set_state(focused, LV_STATE_USER_1, true);
        return;
    }
    if(l2_vis) {
        if(restore_dist_idx >= 0) {
            focus_distance_in_l2(ctx, ctx->reticle_selected_idx);
            return;
        }
        if(is_l2_fixed_row(m, focused)) ctx->state.reticle.dist_page = 0U;
        rebuild_l2_focus(ctx);
        if(is_l2_fixed_row(m, focused)) {
            (void)ui_focus_obj(focused);
            if(had_user1) lv_obj_set_state(focused, LV_STATE_USER_1, true);
        } else {
            (void)ui_focus_obj(m->reticle_visible.root);
        }
    }
}

/* ---- 1. 分划板确认弹框 (Save / Exit / Zero) ---- */
static bs_dialog_box_t * current_reticle_dialog(bs_app_ctx_t * ctx)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    switch(ctx->reticle_dlg_kind) {
    case BS_RET_DLG_SAVE_ROW:    return &d->save_reticle;
    case BS_RET_DLG_EXIT_PROMPT: return &d->save_changes;
    case BS_RET_DLG_ZERO_ACTION: return &d->zero_action;
    default:                     return NULL;
    }
}

static void open_reticle_dialog(bs_app_ctx_t * ctx, bs_reticle_dlg_kind_t kind, lv_obj_t * owner)
{
    ctx->reticle_dlg_kind = kind;
    ctx->reticle_restore_focus = owner;
    ctx->reticle_dlg_owner = owner;
    ctx->reticle_dlg_owner_had_user1 = (owner != NULL) ? lv_obj_has_state(owner, LV_STATE_USER_1) : false;
    if(owner != NULL && !ctx->reticle_dlg_owner_had_user1) {
        lv_obj_set_state(owner, LV_STATE_USER_1, true);
    }

    bs_dialog_box_t * dlg = current_reticle_dialog(ctx);
    if(dlg == NULL) return;
    lv_obj_set_hidden(dlg->root, false);
    bs_menu_relayout(ctx);

    lv_obj_t * objs[] = { dlg->ok_btn.root, dlg->cancel_btn.root };
    (void)ui_focus_set_list(objs, 2U, objs[0]);
}

static void close_reticle_dialog(bs_app_ctx_t * ctx)
{
    bs_dialog_box_t * dlg = current_reticle_dialog(ctx);
    if(dlg != NULL) lv_obj_set_hidden(dlg->root, true);
    ctx->reticle_dlg_kind = BS_RET_DLG_NONE;

    if(ctx->reticle_dlg_owner != NULL) {
        if(!ctx->reticle_dlg_owner_had_user1) {
            lv_obj_set_state(ctx->reticle_dlg_owner, LV_STATE_USER_1, false);
        }
        ctx->reticle_dlg_owner = NULL;
    }

    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * restore = ctx->reticle_restore_focus;
    ctx->reticle_restore_focus = NULL;

    if(!lv_obj_is_hidden(m->calibration_container)) {
        rebuild_l4_focus(ctx, restore);
    } else if(!lv_obj_is_hidden(m->distance_container)) {
        rebuild_l3_focus(ctx, restore);
    } else if(!lv_obj_is_hidden(m->reticle_container)) {
        rebuild_l2_focus(ctx);
        if(restore != NULL) (void)ui_focus_obj(restore);
    } else {
        bs_menu_focus_top_page(ctx, 1U, m->row_reticle.root);
    }
}

static void reticle_dialog_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || ctx->reticle_dlg_kind == BS_RET_DLG_NONE) return;

    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        close_reticle_dialog(ctx);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    bs_reticle_dlg_kind_t kind = ctx->reticle_dlg_kind;
    if(kind == BS_RET_DLG_SAVE_ROW) {
        if(is_ok) {
            ctx->state.reticle.save_pending = 1U;
            (void)ui_ipc_send_weapon_save_config();
        }
        close_reticle_dialog(ctx);
    } else if(kind == BS_RET_DLG_EXIT_PROMPT) {
        if(is_ok) {
            ctx->state.reticle.save_pending = 2U;
            (void)ui_ipc_send_weapon_save_config();
            close_reticle_dialog(ctx);
        } else {
            close_reticle_dialog(ctx);
            ctx->state.reticle.dirty = false;
            clear_reticle_edit_states(ctx);
            hide_all_reticle_submenus(ctx);
            ctx->state.reticle.opened = false;
            bs_menu_focus_top_page(ctx, 1U, ctx->views.menu.row_reticle.root);
        }
    } else if(kind == BS_RET_DLG_ZERO_ACTION) {
        UiRequestWeaponSetShootZero req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
            .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
            .zeroType = is_ok ? 0U : 1U,
        };
        (void)ui_ipc_send_weapon_set_shoot_zero(&req);
        close_reticle_dialog(ctx);
    }
}

/* ---- 2. 距离 4 位编辑器 (Add / Modify) ---- */
static void refresh_dist_editor_labels(bs_app_ctx_t * ctx)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    for(int i = 0; i < 4; i++) {
        lv_label_set_text_fmt(d->distance_editor.digits[i].label,
                              "%d", ctx->dist_editor_digits[i]);
    }
}

static void open_distance_editor(bs_app_ctx_t * ctx, int init_val, lv_obj_t * owner, bool is_modify)
{
    if(init_val < 0) init_val = 0;
    if(init_val > 9999) init_val = 9999;

    ctx->dist_editor_open = true;
    ctx->dist_editor_is_modify = is_modify;
    ctx->dist_editor_return_focus = owner;
    ctx->dist_editor_digits[0] = (init_val / 1000) % 10;
    ctx->dist_editor_digits[1] = (init_val / 100) % 10;
    ctx->dist_editor_digits[2] = (init_val / 10) % 10;
    ctx->dist_editor_digits[3] = init_val % 10;

    bs_dialogs_view_t * d = &ctx->views.dialogs;
    refresh_dist_editor_labels(ctx);
    for(int i = 0; i < 4; i++) {
        bs_num_cell_set_editing(&d->distance_editor.digits[i], false);
    }
    if(owner != NULL) lv_obj_set_state(owner, LV_STATE_USER_1, true);

    lv_obj_set_hidden(d->distance_editor.root, false);
    lv_obj_set_pos(d->distance_editor.root,
                   is_modify ? (BS_DLG_X + BS_DLG_MODIFY_DX) : BS_DLG_X,
                   BS_DLG_Y);

    lv_obj_t * objs[6] = {
        d->distance_editor.digits[0].box, d->distance_editor.digits[1].box,
        d->distance_editor.digits[2].box, d->distance_editor.digits[3].box,
        d->distance_editor.ok_btn.root,   d->distance_editor.cancel_btn.root,
    };
    (void)ui_focus_set_list(objs, 6U, objs[0]);
}

static void close_distance_editor(bs_app_ctx_t * ctx, bool confirm)
{
    if(!ctx->dist_editor_open) return;
    ctx->dist_editor_open = false;

    bs_dialogs_view_t * d = &ctx->views.dialogs;
    bs_menu_view_t * m = &ctx->views.menu;
    for(int i = 0; i < 4; i++) {
        bs_num_cell_set_editing(&d->distance_editor.digits[i], false);
    }
    lv_obj_set_hidden(d->distance_editor.root, true);

    if(ctx->dist_editor_return_focus != NULL) {
        lv_obj_set_state(ctx->dist_editor_return_focus, LV_STATE_USER_1, false);
    }

    int val = ctx->dist_editor_digits[0] * 1000 + ctx->dist_editor_digits[1] * 100 +
              ctx->dist_editor_digits[2] * 10 + ctx->dist_editor_digits[3];

    if(!ctx->dist_editor_is_modify) {
        if(confirm) {
            UiRequestWeaponOperateShootDistance req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
                .distanceIndex = 0U,
                .distanceValue = (ROE_U16)val,
                .opType = 1U,
                .syncMoveReticle = 0U,
            };
            ctx->state.reticle.pending_dist_op = 1U;
            (void)ui_ipc_send_weapon_operate_shoot_distance(&req);
        }
        set_selected_distance_editing(ctx, false);
        rebuild_l2_focus(ctx);
        (void)ui_focus_obj(m->reticle_add_dist.root);
    } else {
        if(confirm) {
            UiRequestWeaponOperateShootDistance req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
                .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
                .distanceValue = (ROE_U16)val,
                .opType = 3U,
                .syncMoveReticle = 0U,
            };
            ctx->state.reticle.pending_dist_op = 3U;
            (void)ui_ipc_send_weapon_operate_shoot_distance(&req);

            lv_obj_set_hidden(m->distance_container, true);
            lv_obj_set_hidden(m->calibration_container, true);
            bs_menu_relayout(ctx);
            set_selected_distance_editing(ctx, false);
            rebuild_l2_focus(ctx);
        } else {
            rebuild_l3_focus(ctx, m->dist_modify.root);
        }
    }
}

static void dist_editor_digit_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if(idx >= 4U) return;

    bs_num_cell_t * cell = &ctx->views.dialogs.distance_editor.digits[idx];
    bool editing = bs_num_cell_is_editing(cell);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_ESC) {
        close_distance_editor(ctx, false);
    } else if(key == LV_KEY_ENTER) {
        bs_num_cell_set_editing(cell, !editing);
    } else if(key == LV_KEY_UP) {
        if(!editing) (void)ui_focus_next();
        else {
            ctx->dist_editor_digits[idx] = (ctx->dist_editor_digits[idx] + 1) % 10;
            refresh_dist_editor_labels(ctx);
        }
    } else if(key == LV_KEY_DOWN) {
        if(!editing) (void)ui_focus_prev();
        else {
            ctx->dist_editor_digits[idx] = (ctx->dist_editor_digits[idx] + 9) % 10;
            refresh_dist_editor_labels(ctx);
        }
    }
}

static void dist_editor_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) (void)ui_focus_next();
    else if(key == LV_KEY_DOWN) (void)ui_focus_prev();
    else if(key == LV_KEY_ESC) close_distance_editor(ctx, false);
    else if(key == LV_KEY_ENTER) close_distance_editor(ctx, is_ok);
}

/* ---- 3. 打开 / 关闭 分划板系统 ---- */
static void open_reticle_feature(bs_app_ctx_t * ctx)
{
    if(ctx->state.reticle.opened) return;
    ctx->state.reticle.opened = true;
    ctx->state.reticle.dist_page = 0U;
    ctx->state.reticle.dirty = false;
    ctx->state.reticle.wait_l3_after_query = false;

    clear_reticle_edit_states(ctx);
    hide_all_reticle_submenus(ctx);
    bs_menu_focus_top_page(ctx, 1U, ctx->views.menu.row_reticle.root);

    UiRequestWeaponMarkConfigOperate req = {
        .videoChannel = 0U,
        .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
        .opType = 0U,
    };
    ctx->state.reticle.pending_mark_op = 0U;
    (void)ui_ipc_send_weapon_mark_config_operate(&req);
}

static void close_reticle_feature(bs_app_ctx_t * ctx)
{
    if(ctx->reticle_dlg_kind != BS_RET_DLG_NONE) return;
    bs_menu_view_t * m = &ctx->views.menu;

    if(!ctx->state.reticle.opened) {
        hide_all_reticle_submenus(ctx);
        lv_obj_set_state(m->row_reticle.root, LV_STATE_USER_1, false);
        bs_menu_focus_top_page(ctx, 1U, m->row_reticle.root);
        return;
    }

    ctx->state.reticle.wait_l3_after_query = false;
    clear_reticle_edit_states(ctx);
    set_selected_distance_editing(ctx, false);

    if(ctx->state.reticle.dirty) {
        open_reticle_dialog(ctx, BS_RET_DLG_EXIT_PROMPT, m->row_reticle.root);
        return;
    }

    hide_all_reticle_submenus(ctx);
    ctx->state.reticle.opened = false;
    lv_obj_set_state(m->row_reticle.root, LV_STATE_USER_1, false);
    bs_menu_focus_top_page(ctx, 1U, m->row_reticle.root);
}

void bs_reticle_force_close_all(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    ctx->dist_editor_open = false;
    lv_obj_set_hidden(ctx->views.dialogs.distance_editor.root, true);
    lv_obj_set_hidden(ctx->views.dialogs.save_reticle.root, true);
    lv_obj_set_hidden(ctx->views.dialogs.save_changes.root, true);
    lv_obj_set_hidden(ctx->views.dialogs.zero_action.root, true);
    ctx->reticle_dlg_kind = BS_RET_DLG_NONE;
    ctx->state.reticle.dirty = false;
    ctx->state.reticle.opened = false;
    ctx->state.reticle.wait_l3_after_query = false;
    clear_reticle_edit_states(ctx);
    hide_all_reticle_submenus(ctx);
}

/* ---- 4. 顶层 Reticle / Ballistic 与 L2/L3/L4 交互 ---- */
static void top_reticle_ballistic_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bool is_ballistic = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        bs_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src),
                               is_ballistic ? "Ballistic" : "Reticle");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_top(ctx);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(is_ballistic) {
        bool cur = bs_row_switch_is_checked(&m->row_ballistic);
        UiRequestSetReticleCommonConfig req = {
            .saveFlag = 1U,
            .showReticle = -1,
            .rotateReticle = -1,
            .brightnessBall = -1,
            .ballisticSolve = cur ? 0 : 1,
        };
        (void)ui_ipc_send_set_reticle_common_config(&req);
    } else {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        open_reticle_feature(ctx);
    }
}

static void handle_l2_nav(bs_app_ctx_t * ctx, uint32_t key)
{
    bs_menu_view_t * m = &ctx->views.menu;
    if(key == LV_KEY_ESC) {
        close_reticle_feature(ctx);
        return;
    }
    if(key != LV_KEY_UP && key != LV_KEY_DOWN) return;

    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    uint8_t cnt = (gun != NULL && gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : 0U;
    uint8_t pages = calc_dist_pages(cnt);
    if(pages > 1U) {
        lv_obj_t * focused = ui_focus_get_focused();
        uint8_t start = 0U, show_n = 0U;
        calc_dist_page_range(ctx->state.reticle.dist_page, cnt, &start, &show_n);

        lv_obj_t * first_it = (show_n > 0U) ? m->reticle_dist_rows[start].root : NULL;
        lv_obj_t * last_it = (show_n > 0U) ? m->reticle_dist_rows[start + show_n - 1U].root : NULL;

        uint8_t lstart = 0U, lshow = 0U;
        calc_dist_page_range((uint8_t)(pages - 1U), cnt, &lstart, &lshow);
        lv_obj_t * last_page_last = (lshow > 0U) ? m->reticle_dist_rows[lstart + lshow - 1U].root : NULL;

        if(key == LV_KEY_UP && last_page_last != NULL && focused == last_page_last) {
            ctx->state.reticle.dist_page = 0U;
            rebuild_l2_focus(ctx);
            (void)ui_focus_obj(m->reticle_visible.root);
            return;
        }
        if(key == LV_KEY_DOWN && focused == m->reticle_visible.root && last_page_last != NULL) {
            ctx->state.reticle.dist_page = (uint8_t)(pages - 1U);
            rebuild_l2_focus(ctx);
            (void)ui_focus_obj(last_page_last);
            return;
        }
        if(key == LV_KEY_UP && last_it != NULL && focused == last_it &&
           (uint8_t)(ctx->state.reticle.dist_page + 1U) < pages) {
            ctx->state.reticle.dist_page++;
            rebuild_l2_focus(ctx);
            uint8_t nstart = 0U, nshow = 0U;
            calc_dist_page_range(ctx->state.reticle.dist_page, cnt, &nstart, &nshow);
            if(nshow > 0U) (void)ui_focus_obj(m->reticle_dist_rows[nstart].root);
            return;
        }
        if(key == LV_KEY_DOWN && first_it != NULL && focused == first_it &&
           ctx->state.reticle.dist_page > 0U) {
            ctx->state.reticle.dist_page--;
            rebuild_l2_focus(ctx);
            uint8_t pstart = 0U, pshow = 0U;
            calc_dist_page_range(ctx->state.reticle.dist_page, cnt, &pstart, &pshow);
            if(pshow > 0U) {
                (void)ui_focus_obj(m->reticle_dist_rows[pstart + pshow - 1U].root);
            } else if(ctx->state.reticle.dist_page == 0U) {
                (void)ui_focus_obj(m->reticle_save.root);
            }
            return;
        }
    }

    if(key == LV_KEY_UP) (void)ui_focus_next();
    else (void)ui_focus_prev();
}

static void l2_fixed_row_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bs_reticle_state_t * r = &ctx->state.reticle;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_l2_titles[8] = {
        "Display switch", "Rotary switch", "Profile",      "Reticle Style",
        "Reticle Color",  "Reticle Reset", "Add Distance", "Save",
    };
    if(code == LV_EVENT_FOCUSED && idx < 8U) {
        bs_menu_view_set_title(m->reticle_title, m->reticle_title_src,
                               sizeof(m->reticle_title_src), k_l2_titles[idx]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    bool editing = lv_obj_has_state(row, LV_STATE_USER_1);

    /* Profile / Style / Color 编辑态下按上下键切换 */
    if(editing && (key == LV_KEY_UP || key == LV_KEY_DOWN)) {
        const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(r);
        if(idx == 2U) { /* Profile */
            uint8_t total = r->gun_count ? r->gun_count : BS_RETICLE_GUN_COUNT;
            uint8_t next_gun = (key == LV_KEY_UP)
                                   ? (uint8_t)((r->cur_gun + 1U) % total)
                                   : (uint8_t)((r->cur_gun + total - 1U) % total);
            UiRequestWeaponMarkConfigOperate req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(next_gun),
                .opType = 1U,
            };
            r->pending_mark_op = 1U;
            (void)ui_ipc_send_weapon_mark_config_operate(&req);
            return;
        }
        if(idx == 3U && gun != NULL) { /* Style */
            uint8_t maxc = r->style_count ? r->style_count : 10U;
            uint8_t sidx = (key == LV_KEY_UP)
                               ? (uint8_t)(gun->style % maxc + 1U)
                               : (uint8_t)((gun->style + maxc - 2U) % maxc + 1U);
            UiRequestWeaponSetReticleStyle req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(r->cur_gun),
                .reticleTypeIndex = sidx,
            };
            (void)ui_ipc_send_weapon_set_reticle_style(&req);
            return;
        }
        if(idx == 4U && gun != NULL) { /* Color */
            uint8_t maxc = r->color_count ? r->color_count : 10U;
            uint8_t cidx = (key == LV_KEY_UP)
                               ? (uint8_t)(gun->color % maxc + 1U)
                               : (uint8_t)((gun->color + maxc - 2U) % maxc + 1U);
            UiRequestWeaponSetReticleColor req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(r->cur_gun),
                .reticleColorIndex = cidx,
            };
            (void)ui_ipc_send_weapon_set_reticle_color(&req);
            return;
        }
    }

    if(key != LV_KEY_ENTER) {
        handle_l2_nav(ctx, key);
        return;
    }

    switch(idx) {
    case 0U: { /* Display switch */
        UiRequestSetReticleCommonConfig req = {
            .saveFlag = 0U,
            .showReticle = r->visible ? 0 : 1,
            .rotateReticle = -1,
            .brightnessBall = -1,
            .ballisticSolve = -1,
        };
        (void)ui_ipc_send_set_reticle_common_config(&req);
        break;
    }
    case 1U: { /* Rotary switch */
        UiRequestSetReticleCommonConfig req = {
            .saveFlag = 0U,
            .showReticle = -1,
            .rotateReticle = r->rotate ? 0 : 1,
            .brightnessBall = -1,
            .ballisticSolve = -1,
        };
        (void)ui_ipc_send_set_reticle_common_config(&req);
        break;
    }
    case 2U:
    case 3U:
    case 4U:
        lv_obj_set_state(row, LV_STATE_USER_1, !editing);
        break;
    case 5U: { /* Reset */
        UiRequestWeaponMarkConfigOperate req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(r->cur_gun),
            .opType = 2U,
        };
        r->pending_mark_op = 2U;
        (void)ui_ipc_send_weapon_mark_config_operate(&req);
        break;
    }
    case 6U: /* Add Distance */
        open_distance_editor(ctx, 100, m->reticle_add_dist.root, false);
        break;
    case 7U: /* Save */
        open_reticle_dialog(ctx, BS_RET_DLG_SAVE_ROW, m->reticle_save.root);
        break;
    default:
        break;
    }
}

static void l2_dist_row_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    uint8_t idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || idx >= gun->count) return;

    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_FOCUSED) {
        ctx->reticle_selected_idx = idx;
        bs_menu_view_set_title(m->reticle_title, m->reticle_title_src,
                               sizeof(m->reticle_title_src), "Distance");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER) {
        ctx->reticle_selected_idx = idx;
        ctx->state.reticle.active_dist_tag = gun->items[idx].tag_idx;
        ctx->state.reticle.wait_l3_after_query = true;

        UiRequestWeaponOperateShootDistance req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
            .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
            .distanceValue = 0U,
            .opType = 0U,
            .syncMoveReticle = 0U,
        };
        ctx->state.reticle.pending_dist_op = 0U;
        (void)ui_ipc_send_weapon_operate_shoot_distance(&req);
    } else {
        handle_l2_nav(ctx, key);
    }
}

static void l3_distance_row_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_l3_titles[4] = {
        "Zeroing profile", "Set Primacy Distance", "Modify Distance", "Delete Distance"
    };
    if(code == LV_EVENT_FOCUSED && idx < 4U) {
        bs_menu_view_set_title(m->distance_title, m->distance_title_src,
                               sizeof(m->distance_title_src), k_l3_titles[idx]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        clear_reticle_edit_states(ctx);
        lv_obj_set_hidden(m->distance_container, true);
        lv_obj_set_hidden(m->calibration_container, true);
        bs_menu_relayout(ctx);
        set_selected_distance_editing(ctx, false);
        rebuild_l2_focus(ctx);
        const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
        if(gun != NULL && gun->count > 0U && ctx->reticle_selected_idx < gun->count) {
            (void)ui_focus_obj(m->reticle_dist_rows[ctx->reticle_selected_idx].root);
        } else {
            (void)ui_focus_obj(m->reticle_add_dist.root);
        }
        return;
    }
    if(key != LV_KEY_ENTER) return;

    sync_selected_to_active_tag(ctx);
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || ctx->reticle_selected_idx >= gun->count) return;
    const bs_reticle_dist_t * item = &gun->items[ctx->reticle_selected_idx];

    switch(idx) {
    case 0U:
        show_l4_calibration(ctx);
        break;
    case 1U: {
        UiRequestWeaponSetDefaultShootDistance req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
            .defaultDistanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
        };
        (void)ui_ipc_send_weapon_set_default_shoot_distance(&req);
        break;
    }
    case 2U:
        open_distance_editor(ctx, (int)item->dist, m->dist_modify.root, true);
        break;
    case 3U: {
        UiRequestWeaponOperateShootDistance req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
            .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
            .distanceValue = 0U,
            .opType = 2U,
            .syncMoveReticle = 0U,
        };
        ctx->state.reticle.pending_dist_op = 2U;
        (void)ui_ipc_send_weapon_operate_shoot_distance(&req);

        lv_obj_set_hidden(m->distance_container, true);
        lv_obj_set_hidden(m->calibration_container, true);
        bs_menu_relayout(ctx);
        set_selected_distance_editing(ctx, false);
        rebuild_l2_focus(ctx);
        break;
    }
    default:
        break;
    }
}

static void l4_calibration_row_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_l4_titles[5] = {
        "Zero Modify(X)", "Zero Modify(Y)", "Zero Clear/Reset", "Digtal Zoom", "Freeze"
    };
    if(code == LV_EVENT_FOCUSED && idx < 5U) {
        bs_menu_view_set_title(m->calibration_title, m->calibration_title_src,
                               sizeof(m->calibration_title_src), k_l4_titles[idx]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    bool editing = lv_obj_has_state(row, LV_STATE_USER_1);

    if(key == LV_KEY_ESC) {
        send_shoot_pos_move(ctx, -1); /* -1 = 退出校准 */
        clear_reticle_edit_states(ctx);
        lv_obj_set_hidden(m->calibration_container, true);
        lv_obj_set_hidden(m->l1_windows[1], false);
        lv_obj_set_hidden(m->reticle_container, false);
        lv_obj_set_hidden(m->distance_container, false);
        bs_menu_relayout(ctx);
        set_selected_distance_editing(ctx, true);
        rebuild_l3_focus(ctx, m->dist_calibration.root);
        return;
    }

    if(!editing) {
        if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
        if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    } else if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        /* 精确遵守线上实测 moveDir：1=Y+/上，2=Y-/下，3=X-/左，4=X+/右 */
        if(idx == 0U) {
            send_shoot_pos_move(ctx, (key == LV_KEY_UP) ? 4 : 3);
        } else if(idx == 1U) {
            send_shoot_pos_move(ctx, (key == LV_KEY_UP) ? 1 : 2);
        } else if(idx == 3U) {
            UiRequestAdjustVideoZoom req = { .direction = (key == LV_KEY_UP) ? 1U : 0U };
            (void)ui_ipc_send_video_zoom(&req);
        }
        return;
    }

    if(key != LV_KEY_ENTER) return;
    if(idx == 0U || idx == 1U || idx == 3U) {
        lv_obj_set_state(row, LV_STATE_USER_1, !editing);
    } else if(idx == 2U) {
        open_reticle_dialog(ctx, BS_RET_DLG_ZERO_ACTION, m->cal_zero_clear.root);
    } else if(idx == 4U) {
        UiRequestFreezeVideoInput req = { .freeze = ctx->state.freeze_on ? 0U : 1U };
        (void)ui_ipc_send_freeze_video_input(&req);
    }
}

void bs_reticle_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bs_dialogs_view_t * d = &ctx->views.dialogs;

    sync_gun_and_global_to_ui(ctx);

    lv_obj_add_event_cb(m->row_reticle.root, top_reticle_ballistic_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->row_ballistic.root, top_reticle_ballistic_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);

    lv_obj_t * l2_fixed[8] = {
        m->reticle_visible.root,  m->reticle_rotate.root, m->reticle_profile.root,
        m->reticle_style.root,    m->reticle_color.root,  m->reticle_reset.root,
        m->reticle_add_dist.root, m->reticle_save.root,
    };
    for(uint32_t i = 0; i < 8U; i++) {
        lv_obj_add_event_cb(l2_fixed[i], l2_fixed_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    for(uint32_t i = 0; i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
        lv_obj_add_event_cb(m->reticle_dist_rows[i].root, l2_dist_row_cb,
                            LV_EVENT_ALL, (void *)(uintptr_t)i);
    }

    lv_obj_add_event_cb(m->dist_calibration.root, l3_distance_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->dist_set_primary.root, l3_distance_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->dist_modify.root, l3_distance_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(m->dist_delete.root, l3_distance_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);

    lv_obj_add_event_cb(m->cal_zero_x.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->cal_zero_y.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->cal_zero_clear.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(m->cal_digital_zoom.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);
    lv_obj_add_event_cb(m->cal_freeze.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)4U);

    lv_obj_add_event_cb(d->save_reticle.ok_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->save_reticle.cancel_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(d->save_changes.ok_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->save_changes.cancel_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(d->zero_action.ok_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->zero_action.cancel_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);

    for(uint32_t i = 0; i < 4U; i++) {
        lv_obj_add_event_cb(d->distance_editor.digits[i].box, dist_editor_digit_cb,
                            LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    lv_obj_add_event_cb(d->distance_editor.ok_btn.root, dist_editor_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->distance_editor.cancel_btn.root, dist_editor_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
}

/* ---- 5. IPC 通知与 10 条分划板响应实现 ---- */
static void sync_gun_dist_list(bs_reticle_gun_t * gun, uint8_t count, const ROE_U16 * dists)
{
    if(gun == NULL || (count > 0U && dists == NULL)) return;
    if(count > BS_RETICLE_MAX_DIST_ITEMS) count = BS_RETICLE_MAX_DIST_ITEMS;

    bs_reticle_dist_t old_items[BS_RETICLE_MAX_DIST_ITEMS];
    uint8_t old_count = (gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : BS_RETICLE_MAX_DIST_ITEMS;
    for(uint8_t i = 0; i < old_count; i++) {
        old_items[i] = gun->items[i];
    }

    gun->count = count;
    for(uint8_t i = 0; i < count; i++) {
        gun->items[i].tag_idx = i;
        gun->items[i].dist = dists[i];
        if(i < old_count) {
            gun->items[i].zero = old_items[i].zero;
        } else {
            gun->items[i].zero.abs_x = 0;
            gun->items[i].zero.abs_y = 0;
            gun->items[i].zero.rel_x = 0;
            gun->items[i].zero.rel_y = 0;
        }
    }
}

static bs_reticle_dist_t * ensure_dist_entry(bs_reticle_gun_t * gun, ROE_U8 proto_dist_idx)
{
    if(gun == NULL) return NULL;
    uint8_t idx = proto_idx_to_ui(proto_dist_idx);
    if(idx >= BS_RETICLE_MAX_DIST_ITEMS) return NULL;
    if(idx >= gun->count) gun->count = (uint8_t)(idx + 1U);
    gun->items[idx].tag_idx = idx;
    return &gun->items[idx];
}

void bs_reticle_on_notify_overall(bs_app_ctx_t * ctx, const UiNotificationReticleOverallInfo * info)
{
    if(ctx == NULL || info == NULL) return;
    bs_reticle_state_t * r = &ctx->state.reticle;

    r->gun_count = info->weaponTypeCount ? info->weaponTypeCount : 1U;
    if(r->gun_count > BS_RETICLE_GUN_COUNT) r->gun_count = BS_RETICLE_GUN_COUNT;
    r->style_count = info->reticleTypeCount ? info->reticleTypeCount : 1U;
    r->color_count = info->colorCount ? info->colorCount : 1U;
    r->visible = (info->displaySwitch != 0U);
    r->rotate = (info->rotateSwitch != 0U);
    r->ballistic = (info->ballisticSwitch != 0U);
    bs_row_switch_set_checked(&ctx->views.menu.row_ballistic, r->ballistic);

    r->cur_gun = proto_idx_to_ui(info->currentWeaponIndex);
    if(r->cur_gun >= BS_RETICLE_GUN_COUNT) r->cur_gun = 0U;

    bs_reticle_gun_t * gun = &r->guns[r->cur_gun];
    gun->default_idx = proto_idx_to_ui(info->defaultDistanceIndex);
    if(gun->default_idx >= BS_RETICLE_MAX_DIST_ITEMS) gun->default_idx = 0U;
    if(gun->count == 0U) gun->count = 1U;
    if(gun->default_idx >= gun->count) gun->count = (uint8_t)(gun->default_idx + 1U);
    if(gun->count > BS_RETICLE_MAX_DIST_ITEMS) gun->count = BS_RETICLE_MAX_DIST_ITEMS;

    gun->items[gun->default_idx].tag_idx = gun->default_idx;
    gun->items[gun->default_idx].dist = info->defaultDistance;
    bs_status_bar_update_reticle_summary(&ctx->views.status_bar, &ctx->state);
}

ROE_S32 bs_reticle_on_rsp_common_config(const UiResponseSetReticleCommonConfig * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0) return ROE_FAILURE;
    bs_reticle_state_t * r = &ctx->state.reticle;

    r->visible = (res->currentShowReticle != 0U);
    r->rotate = (res->currentRotateReticle != 0U);
    r->ballistic = (res->currentBallisticSolve != 0U);
    bs_row_switch_set_checked(&ctx->views.menu.row_ballistic, r->ballistic);

    r->dirty = true;
    reload_reticle_from_state(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_mark_config_operate(const UiResponseWeaponMarkConfigOperate * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0) return ROE_FAILURE;
    if(res->videoChannel != 0U) return ROE_SUCCESS;

    bs_reticle_state_t * r = &ctx->state.reticle;
    r->default_gun = proto_idx_to_ui(res->defaultWeaponIndex);
    r->cur_gun = proto_idx_to_ui(res->weaponIndex);
    if(r->default_gun >= BS_RETICLE_GUN_COUNT || r->cur_gun >= BS_RETICLE_GUN_COUNT) {
        UI_LOG_WARN("[RETICLE][RSP][3.62] invalid weapon index default:%u current:%u",
                    (unsigned)res->defaultWeaponIndex, (unsigned)res->weaponIndex);
        return ROE_FAILURE;
    }

    bs_reticle_gun_t * gun = &r->guns[r->cur_gun];
    gun->style = res->reticleTypeIndex;
    gun->color = res->reticleColorIndex;
    gun->default_idx = proto_idx_to_ui(res->defaultDistanceIndex);
    sync_gun_dist_list(gun, res->shootDistanceCount, res->shootDistances);

    r->active_dist_tag = gun->default_idx;
    sync_selected_to_active_tag(ctx);
    reload_reticle_from_state(ctx);

    uint8_t op = r->pending_mark_op;
    r->pending_mark_op = 0xFFU;
    if(op != 0U && op != 0xFFU) {
        r->dirty = true;
    }

    if(r->opened && lv_obj_is_hidden(ctx->views.menu.reticle_container)) {
        show_l2_reticle(ctx);
    }
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_style(const UiResponseWeaponSetReticleStyle * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun = proto_idx_to_ui(res->weaponIndex);
    if(gun >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;
    ctx->state.reticle.guns[gun].style = res->reticleTypeIndex;
    ctx->state.reticle.dirty = true;
    reload_reticle_from_state(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_color(const UiResponseWeaponSetReticleColor * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun = proto_idx_to_ui(res->weaponIndex);
    if(gun >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;
    ctx->state.reticle.guns[gun].color = res->reticleColorIndex;
    ctx->state.reticle.dirty = true;
    reload_reticle_from_state(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_brightness(const UiResponseWeaponSetReticleBrightness * res)
{
    return (res != NULL && res->result == 0) ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 bs_reticle_on_rsp_set_default_distance(const UiResponseWeaponSetDefaultShootDistance * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;

    bs_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    gun->default_idx = proto_idx_to_ui(res->defaultDistanceIndex);
    bs_reticle_dist_t * e = ensure_dist_entry(gun, res->defaultDistanceIndex);
    if(e != NULL) {
        e->dist = res->defaultDistance;
        e->zero.abs_x = res->defaultAbsX;
        e->zero.abs_y = res->defaultAbsY;
        e->zero.rel_x = res->defaultRelX;
        e->zero.rel_y = res->defaultRelY;
    }

    reload_reticle_from_state(ctx);
    sync_selected_to_active_tag(ctx);
    ctx->state.reticle.dirty = true;
    refresh_calibration_ui(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_operate_distance(const UiResponseWeaponOperateShootDistance * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;

    bs_reticle_state_t * r = &ctx->state.reticle;
    bs_reticle_gun_t * gun = &r->guns[gun_idx];
    uint8_t dist_op = r->pending_dist_op;
    r->pending_dist_op = 0xFFU;
    uint8_t op_tag = proto_idx_to_ui(res->distanceIndex);

    uint16_t cur_dist = (op_tag < res->shootDistanceCount && op_tag < BS_RETICLE_MAX_DIST_ITEMS)
                            ? res->shootDistances[op_tag]
                            : res->distanceValue;

    if(dist_op == 0U) {
        bs_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
        if(e != NULL) {
            e->dist = cur_dist;
            e->zero.abs_x = res->absX;
            e->zero.abs_y = res->absY;
            e->zero.rel_x = res->relX;
            e->zero.rel_y = res->relY;
        }
        r->active_dist_tag = op_tag;
        sync_selected_to_active_tag(ctx);
        refresh_calibration_ui(ctx);
        if(r->opened && r->wait_l3_after_query) {
            r->wait_l3_after_query = false;
            show_l3_distance(ctx);
        }
        return ROE_SUCCESS;
    }

    gun->default_idx = proto_idx_to_ui(res->defaultDistanceIndex);
    sync_gun_dist_list(gun, res->shootDistanceCount, res->shootDistances);

    if(dist_op == 1U) {
        reload_reticle_from_state(ctx);
        r->dirty = true;
        rebuild_l2_focus(ctx);
        (void)ui_focus_obj(ctx->views.menu.reticle_add_dist.root);
    } else if(dist_op == 2U) {
        if(r->active_dist_tag == op_tag) {
            r->active_dist_tag = gun->default_idx;
        }
        sync_selected_to_active_tag(ctx);
        reload_reticle_from_state(ctx);
        r->dirty = true;
        focus_distance_in_l2(ctx, ctx->reticle_selected_idx);
    } else if(dist_op == 3U) {
        bs_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
        if(e != NULL) {
            e->dist = cur_dist;
            e->zero.abs_x = res->absX;
            e->zero.abs_y = res->absY;
            e->zero.rel_x = res->relX;
            e->zero.rel_y = res->relY;
        }
        r->active_dist_tag = op_tag;
        sync_selected_to_active_tag(ctx);
        reload_reticle_from_state(ctx);
        r->dirty = true;
        focus_distance_in_l2(ctx, ctx->reticle_selected_idx);
        refresh_calibration_ui(ctx);
    }
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_shoot_position(const UiResponseWeaponSetShootPosition * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;

    bs_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    bs_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
    if(e != NULL) {
        e->dist = res->distanceValue;
        e->zero.abs_x = res->absX;
        e->zero.abs_y = res->absY;
        e->zero.rel_x = res->relX;
        e->zero.rel_y = res->relY;
    }
    ctx->state.reticle.active_dist_tag = proto_idx_to_ui(res->distanceIndex);
    sync_selected_to_active_tag(ctx);
    ctx->state.reticle.dirty = true;
    refresh_calibration_ui(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_shoot_zero(const UiResponseWeaponSetShootZero * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;

    bs_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    bs_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
    if(e != NULL) {
        e->dist = res->distanceValue;
        e->zero.abs_x = res->absX;
        e->zero.abs_y = res->absY;
        e->zero.rel_x = res->relX;
        e->zero.rel_y = res->relY;
    }
    ctx->state.reticle.active_dist_tag = proto_idx_to_ui(res->distanceIndex);
    sync_selected_to_active_tag(ctx);
    ctx->state.reticle.dirty = true;
    refresh_calibration_ui(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_save_config(const UiResponseWeaponSaveConfig * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0) {
        ctx->state.reticle.save_pending = 0U;
        return ROE_FAILURE;
    }

    ctx->state.reticle.dirty = false;
    if(ctx->state.reticle.save_pending == 2U) {
        hide_all_reticle_submenus(ctx);
        ctx->state.reticle.opened = false;
        lv_obj_set_state(ctx->views.menu.row_reticle.root, LV_STATE_USER_1, false);
        bs_menu_focus_top_page(ctx, 1U, ctx->views.menu.row_reticle.root);
    }
    ctx->state.reticle.save_pending = 0U;
    return ROE_SUCCESS;
}

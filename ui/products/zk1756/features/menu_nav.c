/*
 * zk1756 菜单导航实现（结构见 menu_nav.h）。
 * 顶层 22 行 = 3 窗口 x 8 行；UP/DOWN 在预处理阶段拦截做全 22 行环形
 * 导航（跨窗口自动翻页），编辑态（USER_1）行不拦截，把 UP/DOWN 留给
 * 行自己的业务回调（切值）。各 show/hide_*_submenu 成对维护容器显隐、
 * 焦点链与发起行的编辑高亮。
 */
#include "ui/products/zk1756/features/menu_nav.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/products/zk1756/features/reticle_ctrl.h"

static void show_top_window_only(zk_menu_view_t * m, uint8_t page_idx)
{
    for(uint8_t i = 0; i < 3U; i++) {
        if(m->l1_windows[i] != NULL) {
            lv_obj_set_hidden(m->l1_windows[i], i != page_idx);
        }
    }
}

void zk_menu_focus_top_page(zk_app_ctx_t * ctx, uint8_t page_idx, lv_obj_t * focus_target)
{
    if(ctx == NULL || page_idx >= 3U) return;
    zk_menu_view_t * m = &ctx->views.menu;

    show_top_window_only(m, page_idx);

    uint32_t start = (uint32_t)page_idx * ZK_MENU_TOP_ROWS_PER_PAGE;
    lv_obj_t * page_objs[ZK_MENU_TOP_ROWS_PER_PAGE];
    uint32_t count = 0;
    for(uint32_t i = 0; i < ZK_MENU_TOP_ROWS_PER_PAGE && (start + i) < ZK_TOP_COUNT; i++) {
        if(m->top_roots[start + i] != NULL) {
            page_objs[count++] = m->top_roots[start + i];
        }
    }
    lv_obj_t * target = (focus_target != NULL) ? focus_target : (count > 0U ? page_objs[0] : NULL);
    (void)ui_focus_set_list(page_objs, count, target);
    zk_menu_relayout(ctx);
}

/*
 * 顶层导航预处理（LV_EVENT_PREPROCESS，先于各行的业务 KEY 回调）：
 * 统一导航方向约定：LV_KEY_UP = 上一项/下标 -1，LV_KEY_DOWN = 下一项/下标 +1。
 * 非编辑态 UP/DOWN 在此计算全 22 行环形目标，跨窗口时切换窗口并重建焦点链，
 * 然后 stop_processing 阻止事件继续传给行回调；
 * 编辑态行直接放行，由行回调把 UP/DOWN 解释为切值（UP 加 1 / DOWN 减 1）。
 */
static void top_nav_preprocess_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;

    lv_obj_t * row = lv_event_get_current_target(e);
    if(row == NULL || lv_obj_has_state(row, LV_STATE_USER_1)) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key != LV_KEY_UP && key != LV_KEY_DOWN) return;

    int32_t row_idx = (int32_t)(intptr_t)lv_event_get_user_data(e);
    if(row_idx < 0 || row_idx >= (int32_t)ZK_TOP_COUNT) return;

    int32_t target_idx = (key == LV_KEY_UP) ? (row_idx - 1) : (row_idx + 1);
    if(target_idx < 0) target_idx = (int32_t)ZK_TOP_COUNT - 1;
    if(target_idx >= (int32_t)ZK_TOP_COUNT) target_idx = 0;

    uint8_t target_page = (uint8_t)(target_idx / ZK_MENU_TOP_ROWS_PER_PAGE);
    zk_menu_focus_top_page(ctx, target_page, ctx->views.menu.top_roots[target_idx]);
    lv_event_stop_processing(e);
}

void zk_menu_nav_bind_top(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    for(uint32_t i = 0; i < ZK_TOP_COUNT; i++) {
        if(m->top_roots[i] != NULL) {
            lv_obj_add_event_cb(m->top_roots[i],
                                top_nav_preprocess_cb,
                                LV_EVENT_KEY | LV_EVENT_PREPROCESS,
                                (void *)(intptr_t)i);
        }
    }
}

void zk_menu_show_top_page1(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    zk_menu_focus_top_page(ctx, 0U, ctx->views.menu.top_roots[0]);
}

/* 关闭顶层菜单：清空焦点并通知主控退出菜单态（ESC 逐级退出的终点） */
void zk_menu_hide_top(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    for(int i = 0; i < 3; i++) {
        if(m->l1_windows[i] != NULL) lv_obj_set_hidden(m->l1_windows[i], true);
    }
    ui_focus_clear();
    (void)ui_ipc_send_exit_menu();
    zk_menu_relayout(ctx);
}

void zk_menu_show_lrf_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->lrf_container, false);
    lv_obj_t * objs[] = {
        m->lrf_switch.root, m->lrf_single.root, m->lrf_continuous.root,
        m->lrf_unit.root,   m->lrf_return.root,
    };
    (void)ui_focus_set_list(objs, 5U, objs[0]);
    zk_menu_relayout(ctx);
}

void zk_menu_hide_lrf_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->lrf_container, true);
    lv_obj_set_state(m->row_lrf.root, LV_STATE_USER_1, false);
    zk_menu_focus_top_page(ctx, 0U, m->row_lrf.root);
}

void zk_menu_show_image_mode_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->image_mode_box, false);
    uint8_t count = ctx->state.pseudo_color_count;
    if(count < 1U) count = 1U;
    if(count > ZK_PSEUDO_COLOR_MAX) count = ZK_PSEUDO_COLOR_MAX;
    lv_obj_t * objs[ZK_PSEUDO_COLOR_MAX + 1U];
    for(uint32_t i = 0; i < count; i++) objs[i] = m->image_mode_rows[i].root;
    objs[count] = m->image_mode_rows[ZK_PSEUDO_COLOR_MAX].root;
    uint8_t mode = ctx->state.pseudo_color;
    if(mode >= count) mode = 0U;
    (void)ui_focus_set_list(objs, count + 1U, objs[mode]);
    zk_menu_relayout(ctx);
}

void zk_menu_hide_image_mode_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->image_mode_box, true);
    lv_obj_set_state(m->row_image_mode.root, LV_STATE_USER_1, false);
    zk_menu_focus_top_page(ctx, 0U, m->row_image_mode.root);
}

void zk_menu_show_standby_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->standby_box, false);
    lv_obj_t * objs[] = {
        m->standby_switch.root, m->standby_time.root, m->standby_return.root
    };
    (void)ui_focus_set_list(objs, 3U, objs[0]);
    zk_menu_relayout(ctx);
}

void zk_menu_hide_standby_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->standby_box, true);
    lv_obj_set_state(m->row_standby.root, LV_STATE_USER_1, false);
    zk_menu_focus_top_page(ctx, 2U, m->row_standby.root);
}

void zk_menu_show_compass_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->compass_calib_box, false);
    lv_obj_t * objs[] = {
        m->compass_start.root, m->compass_declination.root, m->compass_return.root
    };
    (void)ui_focus_set_list(objs, 3U, objs[0]);
    zk_menu_relayout(ctx);
}

void zk_menu_hide_compass_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->compass_calib_box, true);
    lv_obj_set_state(m->row_compass_calib.root, LV_STATE_USER_1, false);
    zk_menu_focus_top_page(ctx, 2U, m->row_compass_calib.root);
}

void zk_menu_show_bad_pixel_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->bad_pixel_menu_box, false);
    lv_obj_t * objs[] = {
        m->bad_pixel_repair_row.root, m->hot_pixel_repair_row.root, m->bad_pixel_menu_return.root
    };
    (void)ui_focus_set_list(objs, 3U, objs[0]);
    zk_menu_relayout(ctx);
}

void zk_menu_hide_bad_pixel_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->bad_pixel_menu_box, true);
    lv_obj_set_hidden(m->bad_pixel_panel, true);
    lv_obj_set_hidden(m->hot_pixel_panel, true);
    lv_obj_set_state(m->bad_pixel_repair_row.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->hot_pixel_repair_row.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->row_dead_pixel.root, LV_STATE_USER_1, false);
    zk_menu_focus_top_page(ctx, 2U, m->row_dead_pixel.root);
}

void zk_menu_show_settings_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->settings_container, false);
    lv_obj_t * objs[] = {
        m->settings_date.root,          m->settings_time.root,
        m->settings_factory_reset.root, m->settings_format_sd.root,
        m->settings_system_info.root,
    };
    (void)ui_focus_set_list(objs, 5U, objs[0]);
    zk_menu_relayout(ctx);
}

void zk_menu_hide_settings_submenu(zk_app_ctx_t * ctx)
{
    zk_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->settings_container, true);
    lv_obj_set_state(m->row_setting.root, LV_STATE_USER_1, false);
    zk_menu_focus_top_page(ctx, 2U, m->row_setting.root);
}

/*
 * 一键收起全部菜单/子菜单/弹窗（主控远程关菜单等场景）。
 * 除批量隐藏与清编辑态外，还须收尾两类“进行中”的业务：
 * 罗盘校准发停止请求（saveFlag=0 不保存），磁偏角编辑器回滚草稿到
 * committed_deg——强制关闭不能把半途状态留给下一次打开。
 */
void zk_menu_hide_all(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    zk_dialogs_view_t * d = &ctx->views.dialogs;

    /* 强退菜单时若处于全屏播放或回放列表，同步停播/退列表并恢复 OSD 叠加与主屏 */
    if(ctx->views.playback.playbar_screen != NULL &&
       lv_screen_active() == ctx->views.playback.playbar_screen) {
        (void)ui_ipc_send_stop_media_file_play();
    }
    if(ctx->state.in_playback_page ||
       (ctx->views.playback.screen != NULL && lv_screen_active() == ctx->views.playback.screen) ||
       (ctx->views.playback.playbar_screen != NULL && lv_screen_active() == ctx->views.playback.playbar_screen)) {
        ctx->state.in_playback_page = false;
        ctx->state.playback_page_active = false;
        ctx->state.playback_delete_confirm_open = false;
        ctx->state.playback_delete_target[0] = '\0';
        zk_playback_view_hide_delete_dialog(&ctx->views.playback);
        zk_playback_view_clear_spin_editing(&ctx->views.playback);
        for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
            if(ctx->state.reticle_overlay_state[i] == 1U &&
               ctx->views.status_bar.reticle_overlay_boxes[i] != NULL) {
                lv_obj_set_hidden(ctx->views.status_bar.reticle_overlay_boxes[i], false);
            }
        }
        (void)ui_ipc_send_exit_playback_list();
        if(lv_screen_active() != ctx->views.self_test.screen) {
            lv_obj_t * target = ctx->state.osd_all_on ? ctx->views.main_screen : ctx->views.status_bar.osd_off_screen;
            if(target != NULL && lv_screen_active() != target) {
                lv_screen_load(target);
            }
        }
    }

    /* 若罗盘校准处于进行中/待确认态，强制收起菜单时同步发 StopCompassCalibration 并复位 step */
    if(ctx->state.compass_calib_step == 1U || ctx->state.compass_calib_step == 2U) {
        UiRequestStopCompassCalibration req = { .saveFlag = 0U };
        (void)ui_ipc_send_stop_compass_calibration(&req);
        ctx->state.compass_calib_step = 0U;
    }

    /* 若磁偏角编辑器尚未保存被强制收起，仅本地回滚草稿到 committed_deg，不回发 IPC */
    if(!lv_obj_is_hidden(d->declination.root)) {
        zk_declination_from_deg(&ctx->state.declination,
                                ctx->state.declination.committed_deg,
                                false);
        zk_dialogs_sync_declination_digits(d, &ctx->state.declination);
    }

    for(int i = 0; i < 3; i++) {
        if(m->l1_windows[i] != NULL) lv_obj_set_hidden(m->l1_windows[i], true);
    }
    for(uint32_t i = 0; i < ZK_TOP_COUNT; i++) {
        if(m->top_roots[i] != NULL) lv_obj_set_state(m->top_roots[i], LV_STATE_USER_1, false);
    }

    lv_obj_set_hidden(m->lrf_container, true);
    lv_obj_set_state(m->lrf_unit.root, LV_STATE_USER_1, false);
    lv_obj_set_hidden(m->image_mode_box, true);
    lv_obj_set_hidden(m->standby_box, true);
    lv_obj_set_state(m->standby_time.root, LV_STATE_USER_1, false);
    lv_obj_set_hidden(m->compass_calib_box, true);
    lv_obj_set_state(m->compass_start.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->compass_declination.root, LV_STATE_USER_1, false);
    lv_obj_set_hidden(m->bad_pixel_menu_box, true);
    lv_obj_set_hidden(m->bad_pixel_panel, true);
    lv_obj_set_hidden(m->hot_pixel_panel, true);
    lv_obj_set_state(m->bad_pixel_repair_row.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->hot_pixel_repair_row.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->bp_threshold.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->bp_clear.root, LV_STATE_USER_1, false);

    lv_obj_set_hidden(m->settings_container, true);
    lv_obj_set_state(m->settings_date.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->settings_time.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->settings_language.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->settings_factory_reset.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->settings_system_info.root, LV_STATE_USER_1, false);
    lv_obj_set_state(m->settings_format_sd.root, LV_STATE_USER_1, false);

    lv_obj_set_hidden(d->compass_calib.root, true);
    lv_obj_set_hidden(d->declination.root, true);
    for(int i = 0; i < 6; i++) {
        zk_num_cell_set_editing(&d->declination.digits[i], false);
    }
    lv_obj_set_hidden(d->date_editor.root, true);
    lv_obj_set_state(d->date_editor.year.root, LV_STATE_USER_1, false);
    lv_obj_set_state(d->date_editor.month.root, LV_STATE_USER_1, false);
    lv_obj_set_state(d->date_editor.day.root, LV_STATE_USER_1, false);
    lv_obj_set_hidden(d->time_editor.root, true);
    lv_obj_set_state(d->time_editor.hour.root, LV_STATE_USER_1, false);
    lv_obj_set_state(d->time_editor.minute.root, LV_STATE_USER_1, false);
    lv_obj_set_hidden(d->factory_reset.root, true);
    lv_obj_set_hidden(d->info.root, true);
    lv_obj_set_hidden(d->format_sd.root, true);

    zk_reticle_force_close_all(ctx);

    ui_focus_clear();
    (void)ui_ipc_send_exit_menu();
    zk_menu_relayout(ctx);
}

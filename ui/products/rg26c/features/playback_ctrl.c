/*
 * playback_ctrl.c —— 回放页控制器（导航状态机 + IPC 编排）
 *
 * 焦点槽线性模型（pb_focus_index，见 rg_playback_view_focus_count）：
 *   0=全部  1..5=年/月/日/时/分步进框  6=搜索  7=播放模式  8=删除模式
 *   9..9+cnt-1=媒体条目  随后依次=返回/上一页/下一页
 *
 * 两态导航（pb_item_state）：
 *   0=NAV：全部槽位入焦点组，UP/DOWN 环形移动焦点，ENTER 按槽位分派；
 *   1=SELECT：仅当前步进框入组（单对象组技巧），UP/DOWN 变为调值键，
 *     ENTER 退回 NAV。每次切换都经 restore_focus 清空组重建。
 *
 * IPC 对应：列表 GetMediaFileList 的页码由已发送的起始条目确定，
 * 播放/删除/停止走请求-响应驱动
 * （响应到达才切屏/刷列表，非乐观更新），相邻切换仅发请求
 * （本桥未订阅 on_play_adjacent_media）。
 */
#include "ui/products/rg26c/features/playback_ctrl.h"
#include "ui/base/keypad_indev.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/clock_timer.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/features/menu_ctrl.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

/* 进页/点"全部"时将 5 个时间步进框预填为当前系统时间作为搜索起点，
 * 同时配合 filter_enabled=false 让首次查询仍拉取全量媒体。 */
static void fill_filter_with_now(ui_media_filter_t * f)
{
    if(f == NULL) return;
    ui_datetime_t now;
    if(!ui_clock_now(&now)) {
        ui_media_filter_reset(f);
        return;
    }
    int16_t yr = now.year;
    if(yr < 2025) yr = 2025;
    if(yr > UI_MEDIA_YEAR_MAX) yr = UI_MEDIA_YEAR_MAX;
    f->year      = yr;
    f->month     = now.month;
    f->day       = now.day;
    f->hour      = now.hour;
    f->minute    = now.minute;
    f->second    = now.second;
    f->file_type = -1;
}

/* 请求发出后才提交筛选条件，避免在途时的按键改变列表的筛选状态。 */
static bool send_media_query(ui_media_browser_state_t * playback, uint32_t start_index,
                             bool filter_enabled, const ui_media_filter_t * filter)
{
    if(!ui_media_request_begin(playback, start_index)) return false;
    ui_media_browser_state_t query = *playback;
    query.filter_enabled = filter_enabled;
    query.filter = *filter;
    UiRequestGetMediaFileList req;
    ui_media_build_list_request(&query, start_index, &req);
    if(ui_ipc_send_get_media_file_list(&req) != ROE_SUCCESS) {
        ui_media_request_abort(playback);
        return false;
    }
    playback->filter_enabled = query.filter_enabled;
    playback->filter = query.filter;
    return true;
}

/* 重建回放焦点组（所有导航态切换的唯一入口）：
 * 视频播放中→只挂 video_page；SELECT→只挂当前步进框；
 * NAV→全部槽位入组后手动 focus 到 pb_focus_index（lv_group 默认焦点
 * 不一定落在期望槽位，必须显式 focus_obj）。 */
void rg_playback_restore_focus(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    lv_group_t * grp = ui_keypad_get_group();
    if(grp == NULL) return;
    lv_group_remove_all_objs(grp);

    rg_state_t * st = &ctx->state;
    rg_playback_view_t * pv = &ctx->views.playback;

    if(st->in_video_play) {
        lv_group_add_obj(grp, pv->video_page);
        lv_group_focus_obj(pv->video_page);
        return;
    }

    if(st->pb_delete_confirm_open) {
        if(pv->delete_ok != NULL) lv_group_add_obj(grp, pv->delete_ok);
        if(pv->delete_cancel != NULL) lv_group_add_obj(grp, pv->delete_cancel);
        lv_obj_t * btn = (st->pb_delete_btn_index == 0U) ? pv->delete_ok : pv->delete_cancel;
        if(btn != NULL) lv_group_focus_obj(btn);
        return;
    }

    uint8_t total_slots = rg_playback_view_focus_count(st);
    /* 列表刷新后条目数可能变少，旧焦点槽越界则回到"全部" */
    if(st->pb_focus_index >= total_slots) st->pb_focus_index = 0U;

    for(int f = 0; f < 5; f++) {
        rg_date_spin_set_editing(&pv->spins[f],
                                 st->pb_item_state == 1U && st->pb_focus_index == (uint8_t)(f + 1),
                                 true);
    }

    if(st->pb_item_state == 1U) {
        lv_obj_t * target = rg_playback_view_focus_obj_at(pv, st, st->pb_focus_index);
        if(target != NULL) {
            lv_group_add_obj(grp, target);
            lv_group_focus_obj(target);
        }
    } else {
        for(uint8_t i = 0; i < total_slots; i++) {
            lv_obj_t * obj = rg_playback_view_focus_obj_at(pv, st, i);
            if(obj != NULL) lv_group_add_obj(grp, obj);
        }
        lv_obj_t * foc = rg_playback_view_focus_obj_at(pv, st, st->pb_focus_index);
        if(foc != NULL) lv_group_focus_obj(foc);
    }
}

/* 从菜单"回放"域进入：时间步进框预填当前时间但 filter_enabled=false（首页查全量）、
 * 播放模式；先切屏建焦点再发请求，列表响应到达后填充条目 */
void rg_playback_enter_from_menu(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_playback_view_t * pv = &ctx->views.playback;

    ui_media_state_init(&st->playback, st->playback.paging.page_rows);
    fill_filter_with_now(&st->playback.filter);
    st->pb_focus_index = 0U;
    st->pb_item_state = 0U;
    st->pb_delete_confirm_open = false;
    st->pb_delete_btn_index = 1U;
    st->pb_delete_target[0] = '\0';
    st->in_playback_list = true;
    st->in_video_play = false;

    rg_playback_view_hide_delete_dialog(pv);
    rg_playback_view_set_items(pv, NULL, 0U);
    rg_playback_view_sync_filters(pv, &st->playback);
    rg_playback_view_refresh_modes(pv, &st->playback);
    rg_playback_view_update_pager(pv, &st->playback);

    lv_screen_load(pv->screen);
    rg_playback_restore_focus(ctx);
    (void)send_media_query(&st->playback, 0U, false, &st->playback.filter);
}

/* 回放页统一按键回调：所有槽位对象共用，按 pb_focus_index 分派，
 * 而非按事件 target 区分（target 只用来接收 KEY 事件） */
static void pb_slot_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_playback_view_t * pv = &ctx->views.playback;
    uint32_t key = lv_indev_get_key(lv_indev_active());
    uint8_t total_slots = rg_playback_view_focus_count(st);
    uint16_t item_cnt = (uint16_t)st->playback.paging.item_count;

    if(st->pb_item_state == 0U) {
        /* NAV 态：UP/DOWN 在 total_slots 上环形移动（模运算回绕） */
        if(key == LV_KEY_UP) {
            st->pb_focus_index = (uint8_t)((st->pb_focus_index + total_slots - 1U) % total_slots);
            lv_obj_t * foc = rg_playback_view_focus_obj_at(pv, st, st->pb_focus_index);
            if(foc != NULL) lv_group_focus_obj(foc);
        } else if(key == LV_KEY_DOWN) {
            st->pb_focus_index = (uint8_t)((st->pb_focus_index + 1U) % total_slots);
            lv_obj_t * foc = rg_playback_view_focus_obj_at(pv, st, st->pb_focus_index);
            if(foc != NULL) lv_group_focus_obj(foc);
        } else if(key == LV_KEY_ENTER) {
            uint8_t idx = st->pb_focus_index;
            if(idx == 0U) { /* 全部 */
                ui_media_filter_t filter;
                fill_filter_with_now(&filter);
                if(send_media_query(&st->playback, 0U, false, &filter)) {
                    rg_playback_view_sync_filters(pv, &st->playback);
                }
            } else if(idx >= 1U && idx <= 5U) { /* 日期步进框 */
                /* 进入 SELECT 单对象编辑态：UP/DOWN 从此变为调值键 */
                st->pb_item_state = 1U;
                rg_playback_restore_focus(ctx);
            } else if(idx == 6U) { /* 搜索 */
                /* 按当前步进框日期条件过滤查询 */
                (void)send_media_query(&st->playback, 0U, true, &st->playback.filter);
            } else if(idx == 7U) { /* 播放模式 */
                st->playback.mode = UI_MEDIA_MODE_PLAY;
                rg_playback_view_refresh_modes(pv, &st->playback);
            } else if(idx == 8U) { /* 删除模式 */
                st->playback.mode = UI_MEDIA_MODE_DELETE;
                rg_playback_view_refresh_modes(pv, &st->playback);
            } else if(idx >= 9U && idx < 9U + item_cnt) { /* 媒体条目 */
                /* 槽位号-9 = 页内条目下标；按当前模式发播放或删除请求，
                 * 切屏/刷新等响应到达再执行 */
                uint16_t k = (uint16_t)(idx - 9U);
                const char * fn = st->playback_files[k];
                if(fn[0] != '\0') {
                    if(st->playback.mode == UI_MEDIA_MODE_PLAY) {
                        (void)ui_ipc_send_play_media_file(fn);
                    } else {
                        snprintf(st->pb_delete_target, sizeof(st->pb_delete_target), "%s", fn);
                        st->pb_delete_confirm_open = true;
                        st->pb_delete_btn_index = 1U; /* 默认聚焦"取消"，防误删 */
                        rg_playback_view_show_delete_dialog(pv, st->pb_delete_target);
                        rg_playback_restore_focus(ctx);
                    }
                }
            } else if(idx == 9U + item_cnt) { /* 返回 */
                /* 回主屏并让菜单控制器恢复顶层焦点（携带来源域 PLAYBACK），
                 * 同时通知业务端退出回放列表 */
                st->in_playback_list = false;
                lv_screen_load(ctx->views.osd.main_screen);
                rg_menu_return_to_top(ctx, RG_MENU_PLAYBACK);
                (void)ui_ipc_send_exit_playback_list();
            } else if(idx == 9U + item_cnt + 1U) { /* 上一页 */
                /* 边界内才发请求；按目标页计算 0-based startIndex */
                if(st->playback.paging.page > 1U) {
                    uint32_t target_page = st->playback.paging.page - 1U;
                    uint32_t rows = st->playback.paging.page_rows > 0U ? st->playback.paging.page_rows : 12U;
                    (void)send_media_query(&st->playback, (target_page - 1U) * rows,
                                           st->playback.filter_enabled, &st->playback.filter);
                }
            } else if(idx == 9U + item_cnt + 2U) { /* 下一页 */
                if(st->playback.paging.page > 0U && st->playback.paging.page < st->playback.paging.page_count) {
                    uint32_t target_page = st->playback.paging.page + 1U;
                    uint32_t rows = st->playback.paging.page_rows > 0U ? st->playback.paging.page_rows : 12U;
                    (void)send_media_query(&st->playback, (target_page - 1U) * rows,
                                           st->playback.filter_enabled, &st->playback.filter);
                }
            }
        }
    } else {
        /* SELECT 态：UP/DOWN 调当前步进框字段值（槽位 1..5 → 字段 0..4，
         * 年/月/日/时/分的进位与钳位由 kit 的 adjust_filter_field 处理），
         * ENTER 确认并退回 NAV */
        if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
            int delta = (key == LV_KEY_DOWN) ? 1 : -1;
            ui_media_adjust_filter_field(&st->playback,
                                         (ui_media_filter_field_t)(st->pb_focus_index - 1U),
                                         delta);
            rg_playback_view_sync_filters(pv, &st->playback);
        } else if(key == LV_KEY_ENTER) {
            st->pb_item_state = 0U;
            rg_playback_restore_focus(ctx);
        }
    }
}

/* 视频播放页按键：UP=上一个(direction 0)、DOWN=下一个(1)、ENTER=停止；
 * 停止后等 Stop 响应才切回列表页 */
static void video_play_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_UP) {
        UiRequestPlayAdjacentMediaFile req = { .direction = 0U };
        (void)ui_ipc_send_play_adjacent_media_file(&req);
    } else if(key == LV_KEY_DOWN) {
        UiRequestPlayAdjacentMediaFile req = { .direction = 1U };
        (void)ui_ipc_send_play_adjacent_media_file(&req);
    } else if(key == LV_KEY_ENTER) {
        (void)ui_ipc_send_stop_media_file_play();
    }
}

static void format_file_size(int64_t bytes, char * out, size_t cap)
{
    static const char * const k_units[] = { "B", "KB", "MB", "GB", "TB", "PB", "EB" };
    double val = (bytes > 0) ? (double)bytes : 0.0;
    size_t u = 0U;
    while(val >= 1024.0 && u + 1U < sizeof(k_units) / sizeof(k_units[0])) {
        val /= 1024.0;
        u++;
    }
    snprintf(out, cap, "%.2f%s", val, k_units[u]);
}

/* GetMediaFileList 响应：更新页码、组装视图行并刷新焦点。失败时保留当前列表。 */
void rg_playback_on_rsp_file_list(rg_app_ctx_t * ctx, const ui_ipc_media_list_t * list)
{
    if(ctx == NULL || list == NULL || !ctx->state.in_playback_list) return;
    rg_state_t * st = &ctx->state;
    if(list->result != 0U) {
        ui_media_request_abort(&st->playback);
        return;
    }
    rg_playback_view_t * pv = &ctx->views.playback;

    uint16_t max_rows = (uint16_t)st->playback.paging.page_rows;
    uint16_t cnt = (list->count <= max_rows) ? list->count : max_rows;

    ui_media_apply_page_response(&st->playback, list->total_count, cnt);

    rg_pb_view_item_t items[RG_PB_MAX_ROWS];
    memset(items, 0, sizeof(items));

    for(uint16_t i = 0; i < cnt; i++) {
        const ui_ipc_media_item_t * src = &list->items[i];
        rg_pb_view_item_t * dst = &items[i];

        snprintf(dst->file, sizeof(dst->file), "%s", src->filename);
        memcpy(st->playback_files[i], dst->file, sizeof(st->playback_files[i]));
        dst->media_type = src->type;

        format_file_size(src->size, dst->size, sizeof(dst->size));
        /* duration <= 0（如照片）：缩略图模式设 "" 以隐藏角标，表格模式设 "00:00:00" 占位 */
        if(src->duration > 0) {
            int hrs = src->duration / 3600;
            int mins = (src->duration % 3600) / 60;
            int secs = src->duration % 60;
            snprintf(dst->duration, sizeof(dst->duration), "%02d:%02d:%02d", hrs, mins, secs);
        } else {
            snprintf(dst->duration, sizeof(dst->duration), "%s", pv->is_thumb_view ? "" : "00:00:00");
        }

        time_t t = (time_t)src->create_time;
        struct tm * tm_p = localtime(&t);
        if(tm_p != NULL) {
            strftime(dst->time, sizeof(dst->time), "%Y-%m-%d %H:%M:%S", tm_p);
        }

        /* 拼接缩略图路径：<thumb_path>/<stem>.jpg */
        /* "A:" 是 LVGL 文件系统盘符前缀：业务端下发的路径可能已带，
         * 不能重复加；模拟器未下发时退回产品 mock 目录 */
        char stem[64];
        snprintf(stem, sizeof(stem), "%s", src->filename);
        char * dot = strrchr(stem, '.');
        if(dot != NULL) *dot = '\0';
        const char * dir = (st->thumb_path[0] != '\0') ? st->thumb_path : "ui/products/rg26c/mock_thumbs";
        if(strncmp(dir, "A:", 2) == 0) {
            snprintf(dst->thumb_path, sizeof(dst->thumb_path), "%s/%s.jpg", dir, stem);
        } else {
            snprintf(dst->thumb_path, sizeof(dst->thumb_path), "A:%s/%s.jpg", dir, stem);
        }
    }

    rg_playback_view_set_items(pv, items, cnt);
    rg_playback_view_update_pager(pv, &st->playback);
    if(st->in_playback_list && st->dialog_layer_mask == 0U) {
        rg_playback_restore_focus(ctx);
    }
}

/* 删除成功后重查列表，末页删空时查询上一页。 */
void rg_playback_on_rsp_delete(rg_app_ctx_t * ctx, const UiResponseDeleteMediaFile * res)
{
    if(ctx == NULL || res == NULL || res->result != 0U || !ctx->state.in_playback_list) return;
    rg_state_t * st = &ctx->state;
    uint32_t start_idx = ui_media_delete_start_index(st->playback.paging.page,
                                                     st->playback.paging.page_rows,
                                                      st->playback.paging.item_count);
    (void)send_media_query(&st->playback, start_idx, st->playback.filter_enabled,
                           &st->playback.filter);
}

/* PlayMediaFile 响应：播放已启动，切到全屏视频页（透明底，视频硬件直出），
 * 焦点组只留 video_page 接收切换/停止按键 */
void rg_playback_on_rsp_play(rg_app_ctx_t * ctx, const UiResponsePlayMediaFile * res)
{
    if(ctx == NULL || res == NULL || res->result != 0U || !ctx->state.in_playback_list) return;
    ctx->state.in_video_play = true;
    if((ctx->state.dialog_layer_mask & RG_DLG_LAYER_SELFTEST) == 0U) {
        lv_screen_load(ctx->views.playback.video_screen);
    }
    if(ctx->state.dialog_layer_mask == 0U) {
        rg_playback_restore_focus(ctx);
    }
}

/* StopMediaFilePlay 响应：回到列表页并恢复 NAV/SELECT 焦点 */
void rg_playback_on_rsp_stop(rg_app_ctx_t * ctx, const UiResponseStopMediaFilePlay * res)
{
    if(ctx == NULL || res == NULL || res->result != 0U || !ctx->state.in_video_play) return;
    ctx->state.in_video_play = false;
    ctx->state.in_playback_list = true;
    if((ctx->state.dialog_layer_mask & RG_DLG_LAYER_SELFTEST) == 0U) {
        lv_screen_load(ctx->views.playback.screen);
    }
    if(ctx->state.dialog_layer_mask == 0U) {
        rg_playback_restore_focus(ctx);
    }
}

/* 删除二次确认弹窗按键：UP/DOWN 切换确定(0)/取消(1)，ENTER 确认或取消 */
static void pb_delete_dlg_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    rg_app_ctx_t * ctx = rg_app_ctx();
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_playback_view_t * pv = &ctx->views.playback;
    uint8_t btn_idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        st->pb_delete_btn_index = (btn_idx == 0U) ? 1U : 0U;
        lv_obj_t * target = (st->pb_delete_btn_index == 0U) ? pv->delete_ok : pv->delete_cancel;
        if(target != NULL) lv_group_focus_obj(target);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    char target_file[64];
    snprintf(target_file, sizeof(target_file), "%s", st->pb_delete_target);
    st->pb_delete_confirm_open = false;
    st->pb_delete_btn_index = 1U;
    st->pb_delete_target[0] = '\0';
    rg_playback_view_hide_delete_dialog(pv);
    rg_playback_restore_focus(ctx);

    if(btn_idx == 0U && target_file[0] != '\0') {
        (void)ui_ipc_send_delete_media_file(target_file);
    }
}

/* 一次性对非 NULL 槽位挂统一按键回调（实际仅挂已创建的那一套条目池，
 * 未创建池的 root 为 NULL 会自动跳过）；
 * 步进框挂在 num_label 上——入焦点组的是 label 而非容器 */
void rg_playback_ctrl_bind(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_playback_view_t * pv = &ctx->views.playback;

    lv_obj_add_event_cb(pv->btn_all.root, pb_slot_event_cb, LV_EVENT_ALL, NULL);
    for(int f = 0; f < 5; f++) {
        lv_obj_add_event_cb(pv->spins[f].num_label, pb_slot_event_cb, LV_EVENT_ALL, NULL);
    }
    lv_obj_add_event_cb(pv->btn_search.root, pb_slot_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(pv->btn_mode_play.root, pb_slot_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(pv->btn_mode_delete.root, pb_slot_event_cb, LV_EVENT_ALL, NULL);
    for(uint32_t i = 0; i < RG_PB_THUMB_MAX_ROWS; i++) {
        if(pv->thumb_cards[i].root != NULL) {
            lv_obj_add_event_cb(pv->thumb_cards[i].root, pb_slot_event_cb, LV_EVENT_ALL, NULL);
        }
    }
    for(uint32_t i = 0; i < RG_PB_TABLE_MAX_ROWS; i++) {
        if(pv->table_rows[i].root != NULL) {
            lv_obj_add_event_cb(pv->table_rows[i].root, pb_slot_event_cb, LV_EVENT_ALL, NULL);
        }
    }
    lv_obj_add_event_cb(pv->btn_back.root, pb_slot_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(pv->btn_prev.root, pb_slot_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(pv->btn_next.root, pb_slot_event_cb, LV_EVENT_ALL, NULL);

    if(pv->delete_ok != NULL) {
        lv_obj_add_event_cb(pv->delete_ok, pb_delete_dlg_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    }
    if(pv->delete_cancel != NULL) {
        lv_obj_add_event_cb(pv->delete_cancel, pb_delete_dlg_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    }

    lv_obj_add_event_cb(pv->video_page, video_play_event_cb, LV_EVENT_ALL, NULL);
}

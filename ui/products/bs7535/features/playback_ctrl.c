/*
 * playback_ctrl.c —— BS7535 方案 5A（4x2 纯 5:4 缩略图网格 + 筛选浮层 + 删除 + 全屏播放）控制实现。
 */
#include "ui/products/bs7535/features/playback_ctrl.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/clock_timer.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/i18n.h"
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/products/bs7535/features/menu_nav.h"

#include <stdio.h>
#include <string.h>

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

static bool request_page(ui_media_browser_state_t * playback, uint32_t start_index,
                         const ui_media_filter_t * filter, bool filter_enabled)
{
    if(!ui_media_request_begin(playback, start_index, filter, filter_enabled)) return false;
    UiRequestGetMediaFileList req;
    ui_media_build_list_request(playback, start_index, &req);
    if(ui_ipc_send_get_media_file_list(&req) != ROE_SUCCESS) {
        ui_media_request_abort(playback);
        return false;
    }
    return true;
}

/* 相邻播放跟踪：9.7 响应只有 result、不带文件名/方向，UI 须自己记住
 * 已发送的方向（连按排队、响应按序消费）与当前播放的绝对序号；
 * 成功才推进，失败不动。全屏文件名/序号/元信息与退出焦点都以此为准。 */
#define BS_PB_ADJ_QUEUE_CAP 16U
static uint8_t  s_adj_dirs[BS_PB_ADJ_QUEUE_CAP];
static uint8_t  s_adj_head;
static uint8_t  s_adj_count;
static uint32_t s_playing_abs;
static bool     s_playing_valid;

static void adj_track_reset(void)
{
    s_adj_head = 0U;
    s_adj_count = 0U;
    s_playing_valid = false;
}

static bool adj_queue_push(uint8_t direction)
{
    if(s_adj_count >= BS_PB_ADJ_QUEUE_CAP) return false;
    s_adj_dirs[(s_adj_head + s_adj_count) % BS_PB_ADJ_QUEUE_CAP] = direction;
    s_adj_count++;
    return true;
}

static bool adj_queue_pop(uint8_t * direction)
{
    if(s_adj_count == 0U) return false;
    *direction = s_adj_dirs[s_adj_head];
    s_adj_head = (uint8_t)((s_adj_head + 1U) % BS_PB_ADJ_QUEUE_CAP);
    s_adj_count--;
    return true;
}

static uint32_t adj_page_rows(const bs_state_t * st)
{
    uint32_t rows = st->playback.paging.page_rows;
    return (rows > 0U) ? rows : BS_PB_PAGE_SIZE_VAL;
}

static void adj_track_begin(const bs_state_t * st, uint32_t row)
{
    uint32_t page = st->playback.paging.page;
    s_adj_head = 0U;
    s_adj_count = 0U;
    s_playing_abs = ((page > 0U) ? (page - 1U) : 0U) * adj_page_rows(st) + row;
    s_playing_valid = true;
}

/* 把选中项/恢复行对齐到 s_playing_abs；目标在另一页时先拉那一页列表，
 * 列表回来前不刷全屏信息，避免拿旧页同行条目冒充新文件。 */
static void adj_apply_abs(bs_app_ctx_t * ctx)
{
    bs_state_t * st = &ctx->state;
    if(!s_playing_valid) return;
    uint32_t total = st->playback.paging.total_files;
    if(total == 0U) return;
    if(s_playing_abs >= total) s_playing_abs = total - 1U;
    uint32_t rows = adj_page_rows(st);
    uint32_t row = s_playing_abs % rows;
    uint32_t target_page = s_playing_abs / rows + 1U;
    st->playback_selected = (uint8_t)row;
    st->playback.restore_row = (uint16_t)row;
    if(target_page != st->playback.paging.page) {
        (void)request_page(&st->playback, (target_page - 1U) * rows,
                           &st->playback.active_filter, st->playback.filter_enabled);
        return;
    }
    bs_sync_ui(ctx);
}

static void rebuild_pb_focus(bs_app_ctx_t * ctx, lv_obj_t * preferred)
{
    if(ctx == NULL) return;
    bs_playback_view_t * pv = &ctx->views.playback;
    bs_state_t * st = &ctx->state;

    if(st->in_fullscreen_play) {
        (void)ui_focus_set_list(&pv->fullscreen_layer, 1U, pv->fullscreen_layer);
        return;
    }

    if(st->pb_filter_open) {
        (void)ui_focus_set_list(pv->filter_rows, 8U, pv->filter_rows[st->pb_filter_focus < 8U ? st->pb_filter_focus : 0U]);
        return;
    }

    _Static_assert(3 + BS_PB_PAGE_SIZE_VAL + 2 <= 16, "objs[16] too small for page size");
    lv_obj_t * objs[16];
    uint32_t n = 0U;
    objs[n++] = pv->btn_filter.root;
    objs[n++] = pv->btn_refresh.root;
    objs[n++] = pv->btn_del_mode.root;

    uint32_t cnt = st->playback.paging.item_count;
    if(cnt > BS_PB_PAGE_SIZE_VAL) cnt = BS_PB_PAGE_SIZE_VAL;
    for(uint32_t i = 0; i < cnt; i++) {
        objs[n++] = pv->cards[i].card;
    }

    objs[n++] = pv->btn_prev.root;
    objs[n++] = pv->btn_next.root;

    lv_obj_t * tgt = preferred;
    if(tgt == NULL) {
        tgt = (cnt > 0U && st->playback_selected < cnt) ? pv->cards[st->playback_selected].card : pv->btn_filter.root;
    }
    (void)ui_focus_set_list(objs, n, tgt);
}

static void sync_selected_from_focus(bs_app_ctx_t * ctx)
{
    lv_obj_t * foc = ui_focus_get_focused();
    uint32_t cnt = ctx->state.playback.paging.item_count;
    if(cnt > BS_PB_PAGE_SIZE_VAL) cnt = BS_PB_PAGE_SIZE_VAL;
    for(uint32_t i = 0; i < cnt; i++) {
        if(ctx->views.playback.cards[i].card == foc) {
            ctx->state.playback_selected = (uint8_t)i;
            break;
        }
    }
}

static void on_pb_widget_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_state_t * st = &ctx->state;
    if(!st->in_playback_page || st->in_fullscreen_play || st->pb_filter_open) return;

    lv_obj_t * tgt = lv_event_get_target_obj(e);
    uint32_t key = lv_event_get_key(e);

    if(key == LV_KEY_UP) {
        (void)ui_focus_prev();
        sync_selected_from_focus(ctx);
        bs_sync_ui(ctx);
        return;
    }
    if(key == LV_KEY_DOWN) {
        (void)ui_focus_next();
        sync_selected_from_focus(ctx);
        bs_sync_ui(ctx);
        return;
    }
    if(key == LV_KEY_ESC) {
        bs_playback_exit(ctx, true);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    bs_playback_view_t * pv = &ctx->views.playback;
    if(tgt == pv->btn_filter.root) {
        st->pb_filter_open = true;
        st->pb_filter_focus = 0U;
        st->pb_filter_lock = false;
        bs_sync_ui(ctx);
        rebuild_pb_focus(ctx, NULL);
    } else if(tgt == pv->btn_refresh.root) {
        uint32_t start = ui_media_page_start_index(&st->playback);
        (void)request_page(&st->playback, start, &st->playback.active_filter, st->playback.filter_enabled);
    } else if(tgt == pv->btn_del_mode.root) {
        st->playback.mode = (st->playback.mode == UI_MEDIA_MODE_DELETE)
                            ? UI_MEDIA_MODE_PLAY : UI_MEDIA_MODE_DELETE;
        bs_sync_ui(ctx);
    } else if(tgt == pv->btn_prev.root) {
        if(st->playback.paging.page > 1U) {
            uint32_t start = (st->playback.paging.page - 2U) * st->playback.paging.page_rows;
            (void)request_page(&st->playback, start, &st->playback.active_filter, st->playback.filter_enabled);
        }
    } else if(tgt == pv->btn_next.root) {
        if(st->playback.paging.page < st->playback.paging.page_count) {
            uint32_t start = st->playback.paging.page * st->playback.paging.page_rows;
            (void)request_page(&st->playback, start, &st->playback.active_filter, st->playback.filter_enabled);
        }
    } else {
        uint32_t cnt = st->playback.paging.item_count;
        if(cnt > BS_PB_PAGE_SIZE_VAL) cnt = BS_PB_PAGE_SIZE_VAL;
        for(uint32_t i = 0; i < cnt; i++) {
            if(tgt == pv->cards[i].card) {
                st->playback_selected = (uint8_t)i;
                st->playback.restore_row = (uint16_t)i;
                const char * fn = st->playback_items[i].filename;
                if(fn[0] == '\0') break;
                if(st->playback.mode == UI_MEDIA_MODE_DELETE) {
                    snprintf(ctx->pb_delete_file, sizeof(ctx->pb_delete_file), "%s", fn);
                    bs_open_modal(ctx, BS_MODAL_PB_DELETE, "dlgPbDelete", "delete", "cancel", true);
                } else {
                    adj_track_begin(st, i);
                    if(ui_ipc_send_play_media_file(fn) != ROE_SUCCESS) {
                        adj_track_reset();
                    }
                }
                break;
            }
        }
    }
}

static void on_filter_row_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_state_t * st = &ctx->state;
    if(!st->pb_filter_open) return;

    uint32_t key = lv_event_get_key(e);
    uint8_t r = st->pb_filter_focus;

    if(st->pb_filter_lock) {
        if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
            int delta = (key == LV_KEY_UP) ? +1 : -1;
            if(r == 0U) {
                st->playback.filter.file_type =
                    (int8_t)bs_state_step_int(st->playback.filter.file_type, delta, -1, 2, true);
            } else if(r >= 1U && r <= 5U) {
                ui_media_adjust_filter_field(&st->playback, (ui_media_filter_field_t)(r - 1U), delta);
            }
            bs_sync_ui(ctx);
        } else if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
            st->pb_filter_lock = false;
            bs_sync_ui(ctx);
        }
        return;
    }

    if(key == LV_KEY_UP) {
        st->pb_filter_focus = (uint8_t)bs_state_step_int((int)r, -1, 0, 7, true);
        bs_sync_ui(ctx);
        rebuild_pb_focus(ctx, NULL);
    } else if(key == LV_KEY_DOWN) {
        st->pb_filter_focus = (uint8_t)bs_state_step_int((int)r, +1, 0, 7, true);
        bs_sync_ui(ctx);
        rebuild_pb_focus(ctx, NULL);
    } else if(key == LV_KEY_ENTER) {
        if(r <= 5U) {
            st->pb_filter_lock = true;
            bs_sync_ui(ctx);
        } else {
            ui_media_filter_t filter = st->playback.filter;
            if(r == 6U) fill_filter_with_now(&filter);
            bool filter_enabled = r != 6U && filter.year != UI_MEDIA_YEAR_ALL;
            if(request_page(&st->playback, 0U, &filter, filter_enabled)) {
                if(r == 6U) st->playback.filter = filter;
                st->pb_filter_open = false;
                bs_sync_ui(ctx);
                rebuild_pb_focus(ctx, ctx->views.playback.btn_filter.root);
            }
        }
    } else if(key == LV_KEY_ESC) {
        st->pb_filter_open = false;
        bs_sync_ui(ctx);
        rebuild_pb_focus(ctx, ctx->views.playback.btn_filter.root);
    }
}

static void on_fullscreen_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    if(!ctx->state.in_fullscreen_play) return;

    uint32_t key = lv_event_get_key(e);
    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        /* 队列满时不再发请求，避免切了文件却无方向记录可对齐 */
        if(s_adj_count >= BS_PB_ADJ_QUEUE_CAP) return;
        UiRequestPlayAdjacentMediaFile req = { (key == LV_KEY_DOWN) ? 1U : 0U };
        if(ui_ipc_send_play_adjacent_media_file(&req) == ROE_SUCCESS) {
            (void)adj_queue_push((uint8_t)req.direction);
        }
    } else if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
        (void)ui_ipc_send_stop_media_file_play();
    }
}

void bs_playback_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_playback_view_t * pv = &ctx->views.playback;
    lv_obj_add_event_cb(pv->btn_filter.root, on_pb_widget_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(pv->btn_refresh.root, on_pb_widget_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(pv->btn_del_mode.root, on_pb_widget_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(pv->btn_prev.root, on_pb_widget_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(pv->btn_next.root, on_pb_widget_key, LV_EVENT_KEY, ctx);
    for(uint32_t i = 0; i < BS_PB_PAGE_SIZE_VAL; i++) {
        lv_obj_add_event_cb(pv->cards[i].card, on_pb_widget_key, LV_EVENT_KEY, ctx);
    }
    for(uint32_t r = 0; r < 8U; r++) {
        lv_obj_add_event_cb(pv->filter_rows[r], on_filter_row_key, LV_EVENT_KEY, ctx);
    }
    lv_obj_add_event_cb(pv->fullscreen_layer, on_fullscreen_key, LV_EVENT_KEY, ctx);
}

void bs_playback_enter(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;
    st->page = BS_PAGE_PLAYBACK;
    st->in_playback_page = true;
    st->in_fullscreen_play = false;
    st->pb_filter_open = false;
    st->pb_filter_lock = false;
    st->playback_selected = 0U;
    adj_track_reset();
    ui_media_state_init(&st->playback, BS_PB_PAGE_SIZE_VAL);
    fill_filter_with_now(&st->playback.filter);
    st->playback.active_filter = st->playback.filter;
    st->playback.filter_enabled = false;
    memset(st->playback_items, 0, sizeof(st->playback_items));

    bs_sync_ui(ctx);
    rebuild_pb_focus(ctx, ctx->views.playback.btn_filter.root);
    (void)request_page(&st->playback, 0U, &st->playback.filter, false);
}

void bs_playback_exit(bs_app_ctx_t * ctx, bool return_to_l1)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;
    bs_playback_release_all_thumbs(&ctx->views.playback);
    adj_track_reset();
    ui_media_request_abort(&st->playback);
    st->in_playback_page = false;
    st->in_fullscreen_play = false;
    st->pb_filter_open = false;
    st->pb_filter_lock = false;
    (void)ui_ipc_send_exit_playback_list();
    if(return_to_l1) {
        bs_menu_nav_open_page(ctx, BS_PAGE_L1);
        /* 返回焦点恢复：进入回放前 open_page 已记下 L1 所在行（如 08 媒体回放），
         * 退出时 open_page 会归零，这里恢复该行，使「从哪进、回哪」。 */
        st->focus_row = st->return_focus[BS_PAGE_L1];
        bs_menu_nav_refresh(ctx);
    } else {
        bs_sync_ui(ctx);
    }
}

void bs_playback_confirm_delete(bs_app_ctx_t * ctx)
{
    if(ctx == NULL || ctx->pb_delete_file[0] == '\0') return;
    (void)ui_ipc_send_delete_media_file(ctx->pb_delete_file);
}

ROE_S32 bs_playback_on_rsp_file_list(const ui_ipc_media_list_t * list)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || list == NULL) return ROE_FAILURE;
    bs_state_t * st = &ctx->state;
    if(!st->in_playback_page) return ROE_SUCCESS;
    if(list->result != 0U) {
        ui_media_request_abort(&st->playback);
        return ROE_FAILURE;
    }

    uint32_t cnt = list->count;
    if(cnt > BS_PB_PAGE_SIZE_VAL) cnt = BS_PB_PAGE_SIZE_VAL;
    if(!ui_media_apply_page_response(&st->playback, list->total_count, cnt)) {
        return ROE_SUCCESS;
    }

    bs_playback_release_all_thumbs(&ctx->views.playback);
    memset(st->playback_items, 0, sizeof(st->playback_items));

    char tdir[UI_THUMB_PATH_MAX];
    ui_thumb_dir_index_t idx;
    bool has_idx = false;
    if(ui_thumb_build_dir(st->resources.album, st->resources.thumbnail, tdir, sizeof(tdir))) {
        has_idx = ui_thumb_dir_index_build(&idx, tdir);
    }

    for(uint32_t i = 0; i < cnt; i++) {
        st->playback_items[i] = list->items[i];
        bool decoded = false;
        if(has_idx && list->items[i].filename[0] != '\0') {
            char tpath[UI_THUMB_PATH_MAX];
            if(ui_thumb_resolve_path(&idx, list->items[i].filename, tpath, sizeof(tpath))) {
                decoded = ui_thumb_load_to_image(ctx->views.playback.cards[i].thumb_img,
                                                 &ctx->views.playback.cards[i].img_slot, tpath);
            }
        }
        lv_obj_set_hidden(ctx->views.playback.cards[i].fallback_icon, decoded);
    }

    if(has_idx) ui_thumb_dir_index_free(&idx);

    if(s_playing_valid && st->in_fullscreen_play) {
        uint32_t rows = adj_page_rows(st);
        uint32_t total = st->playback.paging.total_files;
        if(total > 0U && s_playing_abs >= total) s_playing_abs = total - 1U;
        st->playback_selected = (uint8_t)(s_playing_abs % rows);
        st->playback.restore_row = (uint16_t)(s_playing_abs % rows);
        if(total > 0U && s_playing_abs / rows + 1U != st->playback.paging.page) {
            /* 连按跨页时先回来的可能是中间页：再拉当前播放所在页，
             * 本次不刷全屏信息，避免文件名与播放内容对不上 */
            (void)request_page(&st->playback, (s_playing_abs / rows) * rows,
                               &st->playback.active_filter, st->playback.filter_enabled);
            return ROE_SUCCESS;
        }
    } else if(cnt == 0U) {
        st->playback_selected = 0U;
    } else if(st->playback_selected >= cnt) {
        st->playback_selected = (uint8_t)(cnt - 1U);
    }

    bs_sync_ui(ctx);
    if(!st->pb_filter_open && !st->in_fullscreen_play &&
       ui_popup_stack_depth(&ctx->views.popup_stack) == 0U) {
        rebuild_pb_focus(ctx, NULL);
    }
    return ROE_SUCCESS;
}

ROE_S32 bs_playback_on_rsp_delete(const UiResponseDeleteMediaFile * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastFailed"), true);
        return ROE_FAILURE;
    }
    bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastDeleted"), false);
    ui_media_browser_state_t * playback = &ctx->state.playback;
    uint32_t start = ui_media_delete_start_index(playback->paging.page, playback->paging.page_rows,
                                                 playback->paging.item_count);
    (void)request_page(playback, start, &playback->active_filter, playback->filter_enabled);
    return ROE_SUCCESS;
}

ROE_S32 bs_playback_on_rsp_play(const UiResponsePlayMediaFile * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        adj_track_reset();
        return ROE_FAILURE;
    }
    ctx->state.in_fullscreen_play = true;
    ctx->state.page = BS_PAGE_PLAYBACK_FULL;
    bs_sync_ui(ctx);
    rebuild_pb_focus(ctx, ctx->views.playback.fullscreen_layer);
    return ROE_SUCCESS;
}

/* 9.7 相邻播放响应：按发送顺序消费方向，成功才推进绝对序号（首尾回绕，
 * 与主控/模拟器行为一致），再对齐选中项并刷新全屏信息 */
ROE_S32 bs_playback_on_rsp_adjacent(const UiResponsePlayAdjacentMediaFile * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    uint8_t direction = 0U;
    if(!adj_queue_pop(&direction)) return ROE_SUCCESS;
    if(res->result != 0U || !s_playing_valid || !ctx->state.in_fullscreen_play) {
        return ROE_SUCCESS;
    }
    uint32_t total = ctx->state.playback.paging.total_files;
    if(total == 0U) return ROE_SUCCESS;
    if(s_playing_abs >= total) s_playing_abs = total - 1U;
    s_playing_abs = (direction != 0U) ? (s_playing_abs + 1U) % total
                                      : (s_playing_abs + total - 1U) % total;
    adj_apply_abs(ctx);
    return ROE_SUCCESS;
}

static void exit_fullscreen_to_grid(bs_app_ctx_t * ctx)
{
    if(ctx == NULL || !ctx->state.in_fullscreen_play) return;
    bs_state_t * st = &ctx->state;
    st->in_fullscreen_play = false;
    st->page = BS_PAGE_PLAYBACK;
    bool need_page = false;
    uint32_t target_start = 0U;
    if(s_playing_valid) {
        /* 焦点回到最后播放的文件；它在另一页时退出后补拉那一页，
         * 列表响应回来会按 playback_selected 重建焦点 */
        uint32_t rows = adj_page_rows(st);
        uint32_t total = st->playback.paging.total_files;
        if(total > 0U && s_playing_abs >= total) s_playing_abs = total - 1U;
        st->playback_selected = (uint8_t)(s_playing_abs % rows);
        st->playback.restore_row = (uint16_t)(s_playing_abs % rows);
        if(total > 0U && s_playing_abs / rows + 1U != st->playback.paging.page) {
            need_page = true;
            target_start = (s_playing_abs / rows) * rows;
        }
    } else if(st->playback.restore_row < st->playback.paging.item_count) {
        st->playback_selected = (uint8_t)st->playback.restore_row;
    }
    adj_track_reset();
    bs_sync_ui(ctx);
    rebuild_pb_focus(ctx, NULL);
    if(need_page) {
        (void)request_page(&st->playback, target_start,
                           &st->playback.active_filter, st->playback.filter_enabled);
    }
}

ROE_S32 bs_playback_on_rsp_stop(const UiResponseStopMediaFilePlay * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0U) return ROE_FAILURE;
    exit_fullscreen_to_grid(ctx);
    return ROE_SUCCESS;
}

void bs_playback_on_notify_play_operate(uint8_t action)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    if(action == 0U && ctx->state.in_fullscreen_play) {
        exit_fullscreen_to_grid(ctx);
    }
}

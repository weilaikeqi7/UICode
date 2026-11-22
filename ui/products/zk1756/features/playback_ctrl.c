#include "ui/products/zk1756/features/playback_ctrl.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/clock_timer.h"
#include "ui/kit/focus_mgr.h"
#include "ui/kit/media_browser/media_paging.h"
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/products/zk1756/features/menu_nav.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static uint32_t get_event_key(lv_event_t * e)
{
    uint32_t * k = (uint32_t *)lv_event_get_param(e);
    if(k != NULL) return *k;
    lv_indev_t * indev = lv_event_get_indev(e);
    return (indev != NULL) ? lv_indev_get_key(indev) : lv_indev_get_key(lv_indev_active());
}

static void format_file_size(int64_t bytes, char * buf, size_t buf_size)
{
    static const char * const k_units[] = { "B", "KB", "MB", "GB", "TB", "PB", "EB" };
    int u = 0;
    double val = (double)bytes;
    while(u < 6 && fabs(val) >= 1024.0) {
        val /= 1024.0;
        u++;
    }
    snprintf(buf, buf_size, "%.2f%s", val, k_units[u]);
}

static void format_duration_hms(int32_t seconds, char * buf, size_t buf_size)
{
    if(seconds < 0) seconds = 0;
    uint32_t h = (uint32_t)seconds / 3600U;
    uint32_t m = ((uint32_t)seconds % 3600U) / 60U;
    uint32_t s = (uint32_t)seconds % 60U;
    snprintf(buf, buf_size, "%02u:%02u:%02u", (unsigned)h, (unsigned)m, (unsigned)s);
}

static void format_create_time(uint32_t epoch_sec, char * buf, size_t buf_size)
{
    time_t t = (time_t)epoch_sec;
    struct tm tm_buf;
#if defined(_WIN32)
    bool ok = (localtime_s(&tm_buf, &t) == 0);
#else
    bool ok = (localtime_r(&t, &tm_buf) != NULL);
#endif
    if(ok) {
        strftime(buf, buf_size, "%Y-%m-%d %H:%M:%S", &tm_buf);
    } else {
        snprintf(buf, buf_size, "----");
    }
}

static void send_list_query(zk_app_ctx_t * ctx,
                            bool filter_enabled,
                            ui_media_req_kind_t req_kind,
                            zk_pb_focus_target_t focus_target,
                            uint32_t start_index)
{
    ui_media_browser_state_t * pb = &ctx->state.playback;
    pb->filter_enabled = filter_enabled;
    pb->pending_req = req_kind;
    ctx->state.playback_pending_focus = (uint8_t)focus_target;
    if(req_kind == UI_MEDIA_REQ_INITIAL) {
        pb->paging.page = 1U;
    }

    UiRequestGetMediaFileList req;
    ui_media_build_list_request(pb, start_index, &req);
    (void)ui_ipc_send_get_media_file_list(&req);
}

void zk_playback_enter(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    ui_media_browser_state_t * pb = &ctx->state.playback;

    ui_datetime_t now;
    (void)ui_clock_now(&now);
    pb->filter.year = (int16_t)now.year;
    pb->filter.month = (int8_t)now.month;
    pb->filter.day = (int8_t)now.day;
    pb->filter.hour = (int8_t)now.hour;
    pb->filter.minute = (int8_t)now.minute;
    pb->filter.second = (int8_t)now.second;
    pb->filter.file_type = -1;
    pb->filter_enabled = false;
    pb->mode = UI_MEDIA_MODE_PLAY;
    pb->pending_req = UI_MEDIA_REQ_INITIAL;
    pb->paging.page = 1U;
    pb->paging.page_count = 0U;
    pb->paging.total_files = 0U;
    pb->paging.item_count = 0U;
    pb->restore_row = 0U;
    ctx->state.playback_pending_focus = (uint8_t)ZK_PB_FOCUS_FIRST_ROW;

    zk_playback_view_t * pv = &ctx->views.playback;
    zk_playback_view_sync_filters(pv, pb);
    zk_playback_view_refresh_modes(pv, pb);
    zk_playback_view_update_pager(pv, pb);

    UiRequestGetMediaFileList req;
    ui_media_build_list_request(pb, 0U, &req);
    (void)ui_ipc_send_get_media_file_list(&req);

    /* 隐藏分划板叠加层 */
    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(ctx->state.reticle_overlay_state[i] == 1U &&
           ctx->views.status_bar.reticle_overlay_boxes[i] != NULL) {
            lv_obj_set_hidden(ctx->views.status_bar.reticle_overlay_boxes[i], true);
        }
    }
    ctx->state.in_playback_page = true;
    ctx->state.playback_page_active = true;

    lv_screen_load(pv->screen);
    zk_playback_view_rebuild_focus(pv, pv->btn_all.root);
}

void zk_playback_leave(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    ctx->state.in_playback_page = false;
    ctx->state.playback_page_active = false;

    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(ctx->state.reticle_overlay_state[i] == 1U &&
           ctx->views.status_bar.reticle_overlay_boxes[i] != NULL) {
            lv_obj_set_hidden(ctx->views.status_bar.reticle_overlay_boxes[i], false);
        }
    }

    lv_screen_load(ctx->views.main_screen);
    zk_menu_focus_top_page(ctx, 2U, ctx->views.menu.row_playback.root);
}

/* ---- 1. 顶层 Playback 入口与回放列表页交互 ---- */
static void top_playback_event_cb(lv_event_t * e)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        zk_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src), "Playback");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER) {
        zk_playback_enter(ctx);
    } else if(key == LV_KEY_ESC) {
        lv_obj_set_state(m->row_playback.root, LV_STATE_USER_1, false);
        zk_menu_hide_top(ctx);
    }
}

static void pb_all_search_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    bool is_search = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) (void)ui_focus_next();
    else if(key == LV_KEY_DOWN) (void)ui_focus_prev();
    else if(key == LV_KEY_ENTER) {
        send_list_query(ctx,
                        is_search,
                        UI_MEDIA_REQ_INITIAL,
                        is_search ? ZK_PB_FOCUS_SEARCH : ZK_PB_FOCUS_FIRST_ROW,
                        0U);
    }
}

static void pb_spin_key_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_pb_spin_t * spin = (zk_pb_spin_t *)lv_event_get_user_data(e);
    if(spin == NULL) return;

    uint32_t key = get_event_key(e);
    bool editing = zk_playback_view_is_spin_editing(spin);

    if(!editing) {
        if(key == LV_KEY_UP) (void)ui_focus_next();
        else if(key == LV_KEY_DOWN) (void)ui_focus_prev();
        else if(key == LV_KEY_ENTER) zk_playback_view_set_spin_editing(spin, true);
        return;
    }

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        ui_media_adjust_filter_field(&ctx->state.playback, spin->field, (key == LV_KEY_UP) ? 1 : -1);
        zk_playback_view_sync_filters(&ctx->views.playback, &ctx->state.playback);
    } else if(key == LV_KEY_ENTER) {
        zk_playback_view_set_spin_editing(spin, false);
    }
}

static void pb_mode_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    ui_media_mode_t mode = (ui_media_mode_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) (void)ui_focus_next();
    else if(key == LV_KEY_DOWN) (void)ui_focus_prev();
    else if(key == LV_KEY_ENTER) {
        ctx->state.playback.mode = mode;
        zk_playback_view_refresh_modes(&ctx->views.playback, &ctx->state.playback);
    }
}

static void pb_item_row_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint16_t idx = (uint16_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key != LV_KEY_ENTER) return;

    if(idx >= ctx->views.playback.active_count || idx >= UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) return;
    const char * filename = ctx->state.playback_files[idx];
    if(filename[0] == '\0') return;

    ctx->state.playback.restore_row = idx;
    if(ctx->state.playback.mode == UI_MEDIA_MODE_PLAY) {
        (void)ui_ipc_send_play_media_file(filename);
    } else {
        ctx->state.playback_pending_focus = (uint8_t)ZK_PB_FOCUS_FIRST_ROW;
        (void)ui_ipc_send_delete_media_file(filename);
    }
}

static void pb_pager_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint32_t action = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key != LV_KEY_ENTER) return;

    ui_media_browser_state_t * pb = &ctx->state.playback;
    if(action == 0U) { /* Back */
        zk_playback_leave(ctx);
        (void)ui_ipc_send_exit_playback_list();
    } else if(action == 1U) { /* Prev */
        if(pb->paging.page <= 1U) return;
        uint32_t target_page = pb->paging.page - 1U;
        send_list_query(ctx,
                        pb->filter_enabled,
                        UI_MEDIA_REQ_PREV,
                        ZK_PB_FOCUS_PREV,
                        (target_page - 1U) * pb->paging.page_rows);
    } else if(action == 2U) { /* Next */
        if(pb->paging.page == 0U || pb->paging.page >= pb->paging.page_count) return;
        uint32_t target_page = pb->paging.page + 1U;
        send_list_query(ctx,
                        pb->filter_enabled,
                        UI_MEDIA_REQ_NEXT,
                        ZK_PB_FOCUS_NEXT,
                        (target_page - 1U) * pb->paging.page_rows);
    }
}

static void playbar_key_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    uint32_t key = get_event_key(e);
    if(key == LV_KEY_UP) {
        UiRequestPlayAdjacentMediaFile req = { .direction = 1U };
        (void)ui_ipc_send_play_adjacent_media_file(&req);
    } else if(key == LV_KEY_DOWN) {
        UiRequestPlayAdjacentMediaFile req = { .direction = 0U };
        (void)ui_ipc_send_play_adjacent_media_file(&req);
    } else if(key == LV_KEY_ENTER) {
        (void)ui_ipc_send_stop_media_file_play();
    }
}

void zk_playback_ctrl_bind(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    zk_playback_view_t * pv = &ctx->views.playback;

    lv_obj_add_event_cb(ctx->views.menu.row_playback.root, top_playback_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_add_event_cb(pv->btn_all.root, pb_all_search_cb, LV_EVENT_KEY, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(pv->btn_search.root, pb_all_search_cb, LV_EVENT_KEY, (void *)(uintptr_t)1U);

    for(int f = 0; f < 5; f++) {
        lv_obj_add_event_cb(pv->spins[f].value, pb_spin_key_cb, LV_EVENT_KEY, &pv->spins[f]);
    }

    lv_obj_add_event_cb(pv->btn_mode_play.root, pb_mode_btn_cb, LV_EVENT_KEY,
                        (void *)(uintptr_t)UI_MEDIA_MODE_PLAY);
    lv_obj_add_event_cb(pv->btn_mode_delete.root, pb_mode_btn_cb, LV_EVENT_KEY,
                        (void *)(uintptr_t)UI_MEDIA_MODE_DELETE);

    if(pv->is_thumb_view) {
        for(uint32_t i = 0; i < ZK_PB_THUMB_MAX_ROWS; i++) {
            lv_obj_add_event_cb(pv->thumb_cards[i].root, pb_item_row_cb,
                                LV_EVENT_KEY, (void *)(uintptr_t)i);
        }
    } else {
        for(uint32_t i = 0; i < ZK_PB_TABLE_MAX_ROWS; i++) {
            lv_obj_add_event_cb(pv->table_rows[i].root, pb_item_row_cb,
                                LV_EVENT_KEY, (void *)(uintptr_t)i);
        }
    }

    lv_obj_add_event_cb(pv->btn_back.root, pb_pager_btn_cb, LV_EVENT_KEY, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(pv->btn_prev.root, pb_pager_btn_cb, LV_EVENT_KEY, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(pv->btn_next.root, pb_pager_btn_cb, LV_EVENT_KEY, (void *)(uintptr_t)2U);

    lv_obj_add_event_cb(pv->playbar_screen, playbar_key_cb, LV_EVENT_KEY, NULL);
}

/* ---- 2. 4 条媒体响应实现 ---- */
ROE_S32 zk_playback_on_rsp_file_list(const ui_ipc_media_list_t * view)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || view == NULL) return ROE_FAILURE;
    if(view->result != 0U) {
        UI_LOG_WARN("[PLAYBACK] file list response result:%u", (unsigned)view->result);
        return ROE_FAILURE;
    }

    zk_playback_view_t * pv = &ctx->views.playback;
    ui_media_browser_state_t * pb = &ctx->state.playback;

    uint16_t count = view->count;
    uint16_t limit = (uint16_t)pb->paging.page_rows;
    if(limit > ZK_PB_MAX_ITEMS) limit = ZK_PB_MAX_ITEMS;
    if(count > limit) count = limit;

    /* 每页单次构建缩略图目录索引（消除旧版 12 次重复目录枚举） */
    ui_thumb_dir_index_t dir_idx;
    memset(&dir_idx, 0, sizeof(dir_idx));
    bool has_thumb_dir = false;
    if(pv->is_thumb_view) {
        char lv_dir[UI_THUMB_PATH_MAX];
        if(ui_thumb_build_dir(ctx->state.resources.album,
                              ctx->state.resources.thumbnail,
                              lv_dir,
                              sizeof(lv_dir))) {
            has_thumb_dir = ui_thumb_dir_index_build(&dir_idx, lv_dir);
        }
    }

    zk_pb_view_item_t view_items[ZK_PB_MAX_ITEMS];
    memset(view_items, 0, sizeof(view_items));

    for(uint16_t i = 0; i < count; i++) {
        const ui_ipc_media_item_t * src = &view->items[i];
        memcpy(ctx->state.playback_files[i], src->filename, sizeof(ctx->state.playback_files[i]));
        ctx->state.playback_files[i][sizeof(ctx->state.playback_files[i]) - 1U] = '\0';
        memcpy(view_items[i].file, src->filename, sizeof(view_items[i].file));
        view_items[i].file[sizeof(view_items[i].file) - 1U] = '\0';
        format_file_size(src->size, view_items[i].size, sizeof(view_items[i].size));
        format_duration_hms(src->duration, view_items[i].duration, sizeof(view_items[i].duration));
        format_create_time(src->create_time, view_items[i].time, sizeof(view_items[i].time));
        view_items[i].media_type = src->type;

        if(pv->is_thumb_view && has_thumb_dir) {
            (void)ui_thumb_resolve_path(&dir_idx,
                                        src->filename,
                                        view_items[i].thumb_path,
                                        sizeof(view_items[i].thumb_path));
        }
    }
    if(has_thumb_dir) {
        ui_thumb_dir_index_free(&dir_idx);
    }

    ui_media_apply_page_response(pb, view->total_count, count);
    zk_playback_view_set_items(pv, view_items, count);
    zk_playback_view_update_storage(pv, view->total_count);
    zk_playback_view_update_pager(pv, pb);

    if(!ctx->state.playback_page_active) {
        ctx->state.playback_pending_focus = (uint8_t)ZK_PB_FOCUS_KEEP;
        return ROE_SUCCESS;
    }

    lv_obj_t * target = NULL;
    zk_pb_focus_target_t focus_kind = (zk_pb_focus_target_t)ctx->state.playback_pending_focus;
    switch(focus_kind) {
    case ZK_PB_FOCUS_FIRST_ROW:
        target = (count > 0U) ? zk_playback_view_item_obj(pv, 0U) : pv->btn_all.root;
        break;
    case ZK_PB_FOCUS_SEARCH:
        target = pv->btn_search.root;
        break;
    case ZK_PB_FOCUS_PREV:
        target = pv->btn_prev.root;
        break;
    case ZK_PB_FOCUS_NEXT:
        target = pv->btn_next.root;
        break;
    case ZK_PB_FOCUS_KEEP:
    default:
        target = ui_focus_get_focused();
        break;
    }

    zk_playback_view_rebuild_focus(pv, target);
    ctx->state.playback_pending_focus = (uint8_t)ZK_PB_FOCUS_KEEP;
    return ROE_SUCCESS;
}

ROE_S32 zk_playback_on_rsp_delete(const UiResponseDeleteMediaFile * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        UI_LOG_WARN("[PLAYBACK] delete failed result:%u", (unsigned)res->result);
        return ROE_FAILURE;
    }

    ui_media_browser_state_t * pb = &ctx->state.playback;
    int32_t next_page = (int32_t)pb->paging.page;
    uint32_t start_idx = ui_media_delete_start_index((int32_t)pb->paging.page,
                                                     pb->paging.page_rows,
                                                     pb->paging.item_count,
                                                     &next_page);
    pb->paging.page = (uint32_t)next_page;
    send_list_query(ctx, pb->filter_enabled, UI_MEDIA_REQ_REFRESH, ZK_PB_FOCUS_FIRST_ROW, start_idx);
    return ROE_SUCCESS;
}

ROE_S32 zk_playback_on_rsp_play(const UiResponsePlayMediaFile * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        UI_LOG_WARN("[PLAYBACK] play failed result:%u", (unsigned)res->result);
        return ROE_FAILURE;
    }

    lv_obj_t * pb_scr = ctx->views.playback.playbar_screen;
    lv_screen_load(pb_scr);
    (void)ui_focus_set_list(&pb_scr, 1U, pb_scr);
    return ROE_SUCCESS;
}

ROE_S32 zk_playback_on_rsp_stop(const UiResponseStopMediaFilePlay * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        UI_LOG_WARN("[PLAYBACK] stop failed result:%u", (unsigned)res->result);
        return ROE_FAILURE;
    }

    zk_playback_view_t * pv = &ctx->views.playback;
    ui_media_browser_state_t * pb = &ctx->state.playback;

    lv_screen_load(pv->screen);
    lv_obj_t * target = NULL;
    if(pb->restore_row < pv->active_count) {
        target = zk_playback_view_item_obj(pv, pb->restore_row);
    }
    if(target == NULL && pv->active_count > 0U) {
        target = zk_playback_view_item_obj(pv, 0U);
    }
    if(target == NULL) {
        target = pv->btn_all.root;
    }
    zk_playback_view_rebuild_focus(pv, target);
    return ROE_SUCCESS;
}

#include "ui/products/rg26c/features/playback_ctrl.h"
#include "ui/base/keypad_indev.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/features/menu_ctrl.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static void send_media_query(rg_app_ctx_t * ctx, uint32_t start_index)
{
    if(ctx == NULL) return;
    UiRequestGetMediaFileList req;
    ui_media_build_list_request(&ctx->state.playback, start_index, &req);
    (void)ui_ipc_send_get_media_file_list(&req);
}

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

    uint8_t total_slots = rg_playback_view_focus_count(st);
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

void rg_playback_enter_from_menu(rg_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    rg_playback_view_t * pv = &ctx->views.playback;

    ui_media_filter_reset(&st->playback.filter);
    st->playback.filter_enabled = false;
    st->playback.mode = UI_MEDIA_MODE_PLAY;
    st->playback.pending_req = UI_MEDIA_REQ_INITIAL;
    st->pb_focus_index = 0U;
    st->pb_item_state = 0U;
    st->in_playback_list = true;
    st->in_video_play = false;

    rg_playback_view_sync_filters(pv, &st->playback);
    rg_playback_view_refresh_modes(pv, &st->playback);
    rg_playback_view_update_pager(pv, &st->playback);

    lv_screen_load(pv->screen);
    rg_playback_restore_focus(ctx);
    send_media_query(ctx, 0U);
}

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
                ui_media_filter_reset(&st->playback.filter);
                st->playback.filter_enabled = false;
                st->playback.pending_req = UI_MEDIA_REQ_INITIAL;
                rg_playback_view_sync_filters(pv, &st->playback);
                send_media_query(ctx, 0U);
            } else if(idx >= 1U && idx <= 5U) { /* 日期步进框 */
                st->pb_item_state = 1U;
                rg_playback_restore_focus(ctx);
            } else if(idx == 6U) { /* 搜索 */
                st->playback.filter_enabled = true;
                st->playback.pending_req = UI_MEDIA_REQ_INITIAL;
                send_media_query(ctx, 0U);
            } else if(idx == 7U) { /* 播放模式 */
                st->playback.mode = UI_MEDIA_MODE_PLAY;
                rg_playback_view_refresh_modes(pv, &st->playback);
            } else if(idx == 8U) { /* 删除模式 */
                st->playback.mode = UI_MEDIA_MODE_DELETE;
                rg_playback_view_refresh_modes(pv, &st->playback);
            } else if(idx >= 9U && idx < 9U + item_cnt) { /* 媒体条目 */
                uint16_t k = (uint16_t)(idx - 9U);
                const char * fn = st->playback_files[k];
                if(fn[0] != '\0') {
                    if(st->playback.mode == UI_MEDIA_MODE_PLAY) {
                        (void)ui_ipc_send_play_media_file(fn);
                    } else {
                        (void)ui_ipc_send_delete_media_file(fn);
                    }
                }
            } else if(idx == 9U + item_cnt) { /* 返回 */
                st->in_playback_list = false;
                lv_screen_load(ctx->views.osd.main_screen);
                rg_menu_return_to_top(ctx, RG_MENU_PLAYBACK);
                (void)ui_ipc_send_exit_playback_list();
            } else if(idx == 9U + item_cnt + 1U) { /* 上一页 */
                if(st->playback.paging.page > 1U) {
                    st->playback.pending_req = UI_MEDIA_REQ_PREV;
                    uint32_t start_idx = ui_media_page_start_index(&st->playback);
                    send_media_query(ctx, start_idx);
                }
            } else if(idx == 9U + item_cnt + 2U) { /* 下一页 */
                if(st->playback.paging.page < st->playback.paging.page_count) {
                    st->playback.pending_req = UI_MEDIA_REQ_NEXT;
                    uint32_t start_idx = ui_media_page_start_index(&st->playback);
                    send_media_query(ctx, start_idx);
                }
            }
        }
    } else {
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

void rg_playback_on_rsp_file_list(rg_app_ctx_t * ctx, const ui_ipc_media_list_t * list)
{
    if(ctx == NULL || list == NULL) return;
    rg_state_t * st = &ctx->state;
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
    if(st->in_playback_list) {
        rg_playback_restore_focus(ctx);
    }
}

void rg_playback_on_rsp_delete(rg_app_ctx_t * ctx, const UiResponseDeleteMediaFile * res)
{
    (void)res;
    if(ctx == NULL) return;
    rg_state_t * st = &ctx->state;
    int32_t new_page = (int32_t)st->playback.paging.page;
    uint32_t start_idx = ui_media_delete_start_index((int32_t)st->playback.paging.page,
                                                     st->playback.paging.page_rows,
                                                     st->playback.paging.item_count,
                                                     &new_page);
    st->playback.paging.page = (uint32_t)new_page;
    st->playback.pending_req = UI_MEDIA_REQ_REFRESH;
    send_media_query(ctx, start_idx);
}

void rg_playback_on_rsp_play(rg_app_ctx_t * ctx, const UiResponsePlayMediaFile * res)
{
    (void)res;
    if(ctx == NULL) return;
    ctx->state.in_video_play = true;
    lv_screen_load(ctx->views.playback.video_screen);
    rg_playback_restore_focus(ctx);
}

void rg_playback_on_rsp_stop(rg_app_ctx_t * ctx, const UiResponseStopMediaFilePlay * res)
{
    (void)res;
    if(ctx == NULL) return;
    ctx->state.in_video_play = false;
    ctx->state.in_playback_list = true;
    lv_screen_load(ctx->views.playback.screen);
    rg_playback_restore_focus(ctx);
}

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

    lv_obj_add_event_cb(pv->video_page, video_play_event_cb, LV_EVENT_ALL, NULL);
}

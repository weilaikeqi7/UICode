/*
 * playback_ctrl.c — 回放页控制器：媒体列表浏览、筛选、分页、播放与删除
 *
 * 业务职责：
 *   - enter：以当前系统时间初始化筛选条件（默认不启用筛选、Play 模式），
 *     发 9.3 列表请求后切到回放屏幕；同时隐藏主屏分划叠加层（leave 时恢复）。
 *   - 列表交互：All/Search 按钮触发查询（Search 才启用日期筛选）；
 *     5 个年/月/日/时/分 spinner 编辑态内 UP/DOWN 步进筛选字段（月/日/时/分
 *     环形回绕含"不限"档，年份在 [2024, 2199] 钳位不回绕，级联/夹取由 kit 的
 *     media_paging 处理）；Play/Delete 模式切换决定行 ENTER 是发播放还是发删除。
 *   - 焦点链与按键约定：回放列表与全屏播放条均不处理 LV_KEY_ESC（列表通过 Back
 *     按钮退出，播放条通过 ENTER 停止）；列表完整焦点链顺序为：
 *     ALL -> 5 个筛选框（年/月/日/时/分）-> Search -> Preview Mode -> Delete Mode ->
 *     当前页数据行/缩略卡 -> Back -> Previous -> Next。
 *   - 分页：页码推进完全由响应驱动（pending_req 状态机，见 media_paging.h），
 *     Prev/Next 只发请求并预置焦点落点，本地不改页码。
 *   - 全屏播放：播放成功响应才切 playbar 屏幕；playbar 上 UP=上一个文件、
 *     DOWN=下一个（协议 direction 0 上一个/1 下一个），ENTER 停止；
 *     停止成功响应切回列表并恢复 restore_row 记录的选中行。
 *   - 删除：删除成功响应后按 delete_start_index 计算重拉起点（末页删空
 *     自动回退一页），发 REFRESH 查询回刷列表。
 *
 * 与其他层关系：文件名缓存于 state.playback_files（行 ENTER 按页内下标取名），
 * 列表/缩略图渲染由 playback_view 完成，缩略图路径解析走 kit/thumb_loader；
 * 4 条响应经 zk_ipc_bridge 适配后调本文件 on_rsp_* 实现。
 */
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

/* 取按键值：优先事件参数（可编程注入），退回事件 indev / 当前活动 indev */
static uint32_t get_event_key(lv_event_t * e)
{
    uint32_t * k = (uint32_t *)lv_event_get_param(e);
    if(k != NULL) return *k;
    lv_indev_t * indev = lv_event_get_indev(e);
    return (indev != NULL) ? lv_indev_get_key(indev) : lv_indev_get_key(lv_indev_active());
}

/* 字节数按 1024 进制格式化（B..EB，保留两位小数）；u<6 防单位表越界 */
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

/* 创建时间 epoch 秒 → 本地时区 "YYYY-MM-DD HH:MM:SS"；失败显示 ---- 占位。
 * Windows/POSIX 分别用线程安全的 localtime_s / localtime_r */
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

/* 统一的列表查询发送口：记录筛选开关 + pending_req + 响应后焦点落点，
 * INITIAL 查询回到第 1 页；start_index 为协议起始条目序号（0-based） */
static void send_list_query(zk_app_ctx_t * ctx,
                            bool filter_enabled,
                            ui_media_req_kind_t req_kind,
                            zk_pb_focus_target_t focus_target,
                            uint32_t start_index)
{
    ui_media_browser_state_t * pb = &ctx->state.playback;
    if(!ui_media_request_begin(pb)) return; /* 已有请求在途：丢弃连按 */
    pb->filter_enabled = filter_enabled;
    pb->pending_req = req_kind;
    ctx->state.playback_pending_focus = (uint8_t)focus_target;
    if(req_kind == UI_MEDIA_REQ_INITIAL) {
        pb->paging.page = 1U;
    }

    UiRequestGetMediaFileList req;
    ui_media_build_list_request(pb, start_index, &req);
    if(ui_ipc_send_get_media_file_list(&req) != ROE_SUCCESS) ui_media_request_abort(pb);
}

/* 进入回放页：筛选条件预填当前时间（仅作 Search 编辑起点，filter_enabled=false
 * 时协议忽略日期部分）、file_type=-1 不限类型；重置分页并首发列表请求 */
void zk_playback_enter(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    ui_media_browser_state_t * pb = &ctx->state.playback;

    ui_datetime_t now;
    if(!ui_clock_now(&now)) { memset(&now, 0, sizeof(now)); now.year = 2025; now.month = 1; now.day = 1; } /* 时钟不可用：回退固定起点 */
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
    pb->req_in_flight = true; pb->req_sent_tick = lv_tick_get();
    ui_media_build_list_request(pb, 0U, &req);
    if(ui_ipc_send_get_media_file_list(&req) != ROE_SUCCESS) ui_media_request_abort(pb);

    /* 隐藏分划板叠加层 */
    for(uint32_t i = 0; i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        if(ctx->state.reticle_overlay_state[i] == 1U &&
           ctx->views.status_bar.reticle_overlay_boxes[i] != NULL) {
            lv_obj_set_hidden(ctx->views.status_bar.reticle_overlay_boxes[i], true);
        }
    }
    ctx->state.in_playback_page = true;
    ctx->state.playback_page_active = true;
    ctx->state.playback_delete_confirm_open = false;
    ctx->state.playback_delete_target[0] = '\0';
    zk_playback_view_hide_delete_dialog(pv);
    zk_playback_view_clear_spin_editing(pv);

    lv_screen_load(pv->screen);
    zk_playback_view_rebuild_focus(pv, pv->btn_all.root);
}

/* 退出回放页：恢复分划叠加层显隐，切回主屏并把焦点还给顶层 Playback 行
 * （page_idx=2 即第 3 窗，0-based） */
void zk_playback_leave(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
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

    lv_screen_load(ctx->views.main_screen);
    zk_menu_focus_top_page(ctx, 2U, ctx->views.menu.row_playback.root);
}

/* 停止播放后从播放条退回回放列表（不退出回放页面）：切回列表屏，
 * 焦点落回 restore_row 记录的文件行；行越界退回 0 行，空列表退回 All 按钮。
 * 仅在回放页有效且当前确在播放条时动作，其它情况忽略。 */
void zk_playback_return_to_list(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    zk_playback_view_t * pv = &ctx->views.playback;
    ui_media_browser_state_t * pb = &ctx->state.playback;
    if(!ctx->state.in_playback_page || !ctx->state.playback_page_active ||
       pv->playbar_screen == NULL || lv_screen_active() != pv->playbar_screen) {
        return;
    }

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
}

/* ---- 1. 顶层 Playback 入口与回放列表页交互 ---- */
static void top_playback_event_cb(lv_event_t * e)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        zk_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src), "playBack");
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

/* All/Search 共用回调（user_data 非 0=Search）：All 查全部，
 * Search 启用日期筛选；查询后焦点分别落首行 / Search 按钮 */
static void pb_all_search_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    bool is_search = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) (void)ui_focus_prev();
    else if(key == LV_KEY_DOWN) (void)ui_focus_next();
    else if(key == LV_KEY_ESC) {
        zk_playback_leave(ctx);
        (void)ui_ipc_send_exit_playback_list();
    }
    else if(key == LV_KEY_ENTER) {
        send_list_query(ctx,
                        is_search,
                        UI_MEDIA_REQ_INITIAL,
                        is_search ? ZK_PB_FOCUS_SEARCH : ZK_PB_FOCUS_FIRST_ROW,
                        0U);
    }
}

/* 年/月/日/时/分 5 个筛选 spinner 回调（user_data=zk_pb_spin_t*）：ENTER 切换编辑态，
 * 编辑态内 UP/DOWN 步进字段（月/日/时/分环形回绕含"不限"档，年份在 [2024, 2199] 钳位不回绕，
 * 大小月夹取由 kit 处理），只改本地筛选条件，按 Search 才真正生效 */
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
        if(key == LV_KEY_UP) (void)ui_focus_prev();
        else if(key == LV_KEY_DOWN) (void)ui_focus_next();
        else if(key == LV_KEY_ESC) {
            zk_playback_leave(ctx);
            (void)ui_ipc_send_exit_playback_list();
        }
        else if(key == LV_KEY_ENTER) zk_playback_view_set_spin_editing(spin, true);
        return;
    }

    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        ui_media_adjust_filter_field(&ctx->state.playback, spin->field, (key == LV_KEY_UP) ? 1 : -1);
        zk_playback_view_sync_filters(&ctx->views.playback, &ctx->state.playback);
    } else if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
        zk_playback_view_set_spin_editing(spin, false);
    }
}

/* Play/Delete 模式按钮（user_data=ui_media_mode_t）：纯本地切换，
 * 决定文件行 ENTER 的行为是播放还是删除 */
static void pb_mode_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    ui_media_mode_t mode = (ui_media_mode_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) (void)ui_focus_prev();
    else if(key == LV_KEY_DOWN) (void)ui_focus_next();
    else if(key == LV_KEY_ESC) {
        zk_playback_leave(ctx);
        (void)ui_ipc_send_exit_playback_list();
    }
    else if(key == LV_KEY_ENTER) {
        ctx->state.playback.mode = mode;
        zk_playback_view_refresh_modes(&ctx->views.playback, &ctx->state.playback);
    }
}

/* 文件行/缩略卡 ENTER（user_data=页内下标）：按当前模式发播放或删除；
 * 播放前记 restore_row 供停止后恢复选中行，删除的列表回刷在删除响应里做 */
static void pb_item_row_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint16_t idx = (uint16_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_ESC) {
        zk_playback_leave(ctx);
        (void)ui_ipc_send_exit_playback_list();
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(idx >= ctx->views.playback.active_count || idx >= UI_MAX_MEDIA_FILE_NUM_ONE_PAGE) return;
    const char * filename = ctx->state.playback_files[idx];
    if(filename[0] == '\0') return;

    ctx->state.playback.restore_row = idx;
    if(ctx->state.playback.mode == UI_MEDIA_MODE_PLAY) {
        (void)ui_ipc_send_play_media_file(filename);
    } else {
        snprintf(ctx->state.playback_delete_target,
                 sizeof(ctx->state.playback_delete_target), "%s", filename);
        ctx->state.playback_delete_confirm_open = true;
        zk_playback_view_t * pv = &ctx->views.playback;
        zk_playback_view_show_delete_dialog(pv, ctx->state.playback_delete_target);
        lv_obj_t * btns[2] = {
            pv->delete_dialog.ok_btn.root,
            pv->delete_dialog.cancel_btn.root,
        };
        /* 默认焦点落在 Cancel，防误删 */
        (void)ui_focus_set_list(btns, 2U, btns[1]);
    }
}

/* 回放删除二次确认弹窗按键：UP/DOWN 切换 OK/Cancel，ESC 或 Cancel 关窗恢复原条目焦点，
 * OK 关窗并发删除请求 */
static void pb_delete_dlg_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_next(); return; }
    if(key != LV_KEY_ENTER && key != LV_KEY_ESC) return;

    zk_playback_view_t * pv = &ctx->views.playback;
    char target_file[UI_IPC_FILENAME_MAX];
    snprintf(target_file, sizeof(target_file), "%s", ctx->state.playback_delete_target);
    ctx->state.playback_delete_confirm_open = false;
    ctx->state.playback_delete_target[0] = '\0';
    zk_playback_view_hide_delete_dialog(pv);

    lv_obj_t * restore = zk_playback_view_item_obj(pv, ctx->state.playback.restore_row);
    if(restore == NULL) restore = pv->btn_all.root;
    zk_playback_view_rebuild_focus(pv, restore);

    if(key == LV_KEY_ENTER && is_ok && target_file[0] != '\0') {
        ctx->state.playback_pending_focus = (uint8_t)ZK_PB_FOCUS_FIRST_ROW;
        (void)ui_ipc_send_delete_media_file(target_file);
    }
}

/* Back/Prev/Next 共用回调（user_data=0/1/2）。翻页只发 PREV/NEXT 请求
 * （start_index=目标页首条序号），页码推进在列表响应里完成；
 * Back 退出回放页并通知主控退出回放列表（9.4） */
static void pb_pager_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL) return;
    uint32_t action = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = get_event_key(e);

    if(key == LV_KEY_UP) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_ESC) {
        zk_playback_leave(ctx);
        (void)ui_ipc_send_exit_playback_list();
        return;
    }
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

/* 全屏播放条按键：UP=上一个、DOWN=下一个（协议 direction 0 上一个/1 下一个，
 * 9.7 相邻播放请求发后由主控驱动播放切换，本桥未订阅 on_play_adjacent_media）；
 * ENTER 与 ESC（主控 MAIN_MENU_OPERATE(0,0)）均发停止播放（9.8）。 */
static void playbar_key_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    uint32_t key = get_event_key(e);
    if(key == LV_KEY_UP) {
        UiRequestPlayAdjacentMediaFile req = { .direction = 0U };
        (void)ui_ipc_send_play_adjacent_media_file(&req);
    } else if(key == LV_KEY_DOWN) {
        UiRequestPlayAdjacentMediaFile req = { .direction = 1U };
        (void)ui_ipc_send_play_adjacent_media_file(&req);
    } else if(key == LV_KEY_ENTER || key == LV_KEY_ESC) {
        (void)ui_ipc_send_stop_media_file_play();
    }
}

/* 绑定回放相关全部回调；表格视图与缩略图视图二选一绑定行回调
 * （is_thumb_view 由启动参数 -v/--playview 决定，每页行数不同） */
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

    if(pv->delete_dialog.ok_btn.root != NULL) {
        lv_obj_add_event_cb(pv->delete_dialog.ok_btn.root, pb_delete_dlg_btn_cb,
                            LV_EVENT_KEY, (void *)(uintptr_t)1U);
    }
    if(pv->delete_dialog.cancel_btn.root != NULL) {
        lv_obj_add_event_cb(pv->delete_dialog.cancel_btn.root, pb_delete_dlg_btn_cb,
                            LV_EVENT_KEY, (void *)(uintptr_t)0U);
    }

    lv_obj_add_event_cb(pv->playbar_screen, playbar_key_cb, LV_EVENT_KEY, NULL);
}

/* ---- 2. 4 条媒体响应实现 ---- */
/* 9.3 列表响应：截断到本页容量 → 缓存文件名到 state.playback_files →
 * 格式化大小/时长/时间 → 缩略图视图解析缩略图路径 → apply_page_response
 * 推进页码 → 刷视图 → 按预置落点重建焦点环并消费 playback_pending_focus。
 * 回放页未激活时只更新数据不动焦点（后台迟到响应） */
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

    if(!ctx->state.playback_page_active || ctx->state.playback_delete_confirm_open) {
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

/* 9.5 删除成功响应：按删除后本页剩余条数计算重拉起点（末页删空回退一页），
 * 发 REFRESH 查询回刷列表，焦点落首行。
 * 注意：UI_MEDIA_REQ_REFRESH 响应到达时 apply_page_response 会保持当前页码不再推进/回退，
 * 因此必须在发送 REFRESH 请求前先更新 pb->paging.page = next_page。 */
ROE_S32 zk_playback_on_rsp_delete(const UiResponseDeleteMediaFile * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(!ctx->state.in_playback_page || !ctx->state.playback_page_active) {
        return ROE_SUCCESS;
    }
    if(res->result != 0U) {
        UI_LOG_WARN("[PLAYBACK] delete failed result:%u", (unsigned)res->result);
        if(!ctx->state.playback_delete_confirm_open) {
            zk_playback_view_t * pv = &ctx->views.playback;
            lv_obj_t * target = zk_playback_view_item_obj(pv, ctx->state.playback.restore_row);
            if(target == NULL && pv->active_count > 0U) target = zk_playback_view_item_obj(pv, 0U);
            if(target == NULL) target = pv->btn_all.root;
            zk_playback_view_rebuild_focus(pv, target);
        }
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

/* 9.6 播放成功响应：切到全屏播放条屏幕，焦点环只含屏幕本身
 * （全部按键由 playbar_key_cb 统一处理，无子控件导航） */
ROE_S32 zk_playback_on_rsp_play(const UiResponsePlayMediaFile * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        UI_LOG_WARN("[PLAYBACK] play failed result:%u", (unsigned)res->result);
        return ROE_FAILURE;
    }
    if(!ctx->state.in_playback_page || !ctx->state.playback_page_active) {
        return ROE_SUCCESS;
    }
    if(ctx->state.playback_delete_confirm_open) {
        ctx->state.playback_delete_confirm_open = false;
        ctx->state.playback_delete_target[0] = '\0';
        zk_playback_view_hide_delete_dialog(&ctx->views.playback);
    }

    lv_obj_t * pb_scr = ctx->views.playback.playbar_screen;
    lv_screen_load(pb_scr);
    (void)ui_focus_set_list(&pb_scr, 1U, pb_scr);
    return ROE_SUCCESS;
}

/* 9.8 停止播放成功响应：切回列表屏幕，焦点恢复 restore_row 记录的选中行；
 * 行越界（如播放期间被删）退回首行，空列表退回 All 按钮 */
ROE_S32 zk_playback_on_rsp_stop(const UiResponseStopMediaFilePlay * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        UI_LOG_WARN("[PLAYBACK] stop failed result:%u", (unsigned)res->result);
        return ROE_FAILURE;
    }
    zk_playback_return_to_list(ctx);
    return ROE_SUCCESS;
}

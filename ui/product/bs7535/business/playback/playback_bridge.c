//
// 播放列表页 —— 协议桥接层实现
//
// 所有「响应到达后该做什么」的判断集中在这里，IPC 层不再持有业务状态。
//

#include "playback_bridge.h"
#include "ui/ipc/media_response_port.h"

#include "playback_page.h"
#include "playback_state.h"

#include "ui.h"
#include "ui/core/ui_focus_manager.h"
#include "ui/ipc/requests/request_sender.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* 单条文件名缓冲：展示与后续播放/删除共用同一份完整数据。 */
typedef struct {
    char name[PB_FILE_NAME_MAX];
    char size[32];
    char duration[16];
    char time[32];
    uint8_t type; /* UiMediaFileInfo.type：0 照片 / 1 视频 / 2 音频 */
} pb_row_text_t;

static pb_row_text_t s_row_text[PB_MAX_ROWS];

/* ------------------------------------------------------------------ */
/* 格式化                                                              */
/* ------------------------------------------------------------------ */

static void format_size(int64_t bytes, char * buf, size_t buf_size)
{
    static const char * units[] = {"B", "KB", "MB", "GB", "TB", "PB", "EB"};
    int unit_index = 0;
    double value = (double)bytes;

    while(unit_index < 6 && fabs(value) >= 1024.0) {
        value /= 1024.0;
        unit_index++;
    }
    lv_snprintf(buf, buf_size, "%.2f%s", value, units[unit_index]);
}

static void format_duration(int32_t seconds, char * buf, size_t buf_size)
{
    if(seconds < 0) seconds = 0;
    uint32_t hours = (uint32_t)seconds / 3600U;
    uint32_t mins = ((uint32_t)seconds % 3600U) / 60U;
    uint32_t secs = (uint32_t)seconds % 60U;
    lv_snprintf(buf, buf_size, "%02u:%02u:%02u", (unsigned)hours, (unsigned)mins, (unsigned)secs);
}

static void format_time(uint32_t create_time, char * buf, size_t buf_size)
{
    time_t t = (time_t)create_time;
    struct tm * tm_info = localtime(&t);
    if(tm_info != NULL) {
        strftime(buf, buf_size, "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        lv_snprintf(buf, buf_size, "----");
    }
}

/* ------------------------------------------------------------------ */
/* 进入 / 离开                                                         */
/* ------------------------------------------------------------------ */

void playback_bridge_enter(void)
{
    if(!playback_page_is_ready()) {
        LV_LOG_ERROR("[PLAYBACK] page is not initialized");
        return;
    }

    pb_state_t * st = pb_state();

    /* 用当前时间填充过滤条件（与原实现一致）。 */
    time_t rawtime;
    time(&rawtime);
    struct tm * now = localtime(&rawtime);
    if(now != NULL) {
        st->filter.year = (int16_t)(now->tm_year + 1900);
        st->filter.month = (int8_t)(now->tm_mon + 1);
        st->filter.day = (int8_t)now->tm_mday;
        st->filter.hour = (int8_t)now->tm_hour;
        st->filter.minute = (int8_t)now->tm_min;
        st->filter.second = (int8_t)now->tm_sec;
    }
    st->filter.file_type = -1;
    st->filter_enabled = false;
    st->mode = PB_MODE_PLAY;
    st->pending_request = PB_REQ_INITIAL;
    st->pending_focus = PB_FOCUS_FIRST_ROW;
    st->paging.page = 1;
    st->paging.page_count = 0;
    st->paging.total_files = 0;
    st->paging.item_count = 0;
    st->restore_row = 0;

    playback_page_sync_filter_ui();
    playback_page_refresh_mode_buttons();
    playback_page_update_pager();

    /* 首次请求：不带过滤条件（ALL），与原实现 find_type=2 等价。 */
    UiRequestGetMediaFileList request;
    pb_state_build_request(st, 0, &request);
    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &request);

    playback_page_show();
}

void playback_bridge_leave(void)
{
    playback_page_hide();
}

bool playback_bridge_is_active(void)
{
    return g_app.play_page_flag != 0;
}

/* ------------------------------------------------------------------ */
/* 列表响应                                                            */
/* ------------------------------------------------------------------ */

ROE_S32 playback_bridge_on_file_list(UiResponseGetMediaFileList * result, UiMediaFileInfo ** file_info)
{
    if(result == NULL || !playback_page_is_ready()) return ROE_FAILURE;

    /*
     * 迟到的响应不能劫持焦点。
     * 用户可能已经按 Back 回到菜单，此时若重建焦点组并 focus 到不可见
     * 屏幕上的行，键盘导航会整体失灵。播放页不在前台时照常更新数据，
     * 但不重建焦点组、不改焦点。
     */
    bool page_active = (g_app.play_page_flag != 0);

    pb_state_t * st = pb_state();
    uint16_t count = result->fileCount;

    /*
     * 双重上限：
     *   PB_MAX_ROWS   静态数组容量（12），绝对不可越界
     *   每页条数      当前视图的分页大小（表格 10 / 缩略图 12）
     *
     * 主控若不遵守 requestCount 多返回条目，这里按视图截断，
     * 避免缩略图视图渲染出第 13 张卡片破坏 4x3 布局。
     * 分页状态也按截断后的条数计算，保证页码与显示内容一致。
     */
    const uint16_t page_rows = pb_model_page_rows();
    uint16_t limit = (page_rows < PB_MAX_ROWS) ? page_rows : PB_MAX_ROWS;
    if(count > limit) {
        LV_LOG_WARN("[PLAYBACK] file count:%u exceeds page capacity:%u, truncating",
                    (unsigned)count, (unsigned)limit);
        count = limit;
    }

    /* 先解析到本地缓冲，避免长期持有报文裸指针。 */
    for(uint16_t i = 0; i < count; i++) {
        const UiMediaFileInfo * info = file_info[i];
        if(info == NULL) {
            count = i;
            break;
        }

        size_t name_len = info->nameLength;
        if(name_len >= sizeof(s_row_text[i].name)) {
            name_len = sizeof(s_row_text[i].name) - 1;
        }
        memcpy(s_row_text[i].name, info->name, name_len);
        s_row_text[i].name[name_len] = '\0';

        s_row_text[i].type = info->type;
        format_size(info->size, s_row_text[i].size, sizeof(s_row_text[i].size));
        format_duration(info->duration, s_row_text[i].duration, sizeof(s_row_text[i].duration));
        format_time(info->createTime, s_row_text[i].time, sizeof(s_row_text[i].time));
    }

    /* 更新分页状态并消费 pending_request。 */
    pb_state_apply_page(st, result->totalCount, count);

    /* 渲染条目；缩略图视图额外拼出「相册路径 + 缩略图相对路径 + 文件名」。 */
    pb_item_t items[PB_MAX_ROWS];
    static char thumb_path[PB_MAX_ROWS][APP_PATH_MAX];

    bool thumb_view = (playback_page_view_mode() == PLAYBACK_VIEW_THUMBNAIL);
    for(uint16_t i = 0; i < count; i++) {
        items[i].file = s_row_text[i].name;
        items[i].size = s_row_text[i].size;
        items[i].duration = s_row_text[i].duration;
        items[i].time = s_row_text[i].time;
        items[i].media_type = s_row_text[i].type;
        items[i].thumb_path = NULL;

        if(thumb_view && pb_state_thumbnail_path(st, s_row_text[i].name, thumb_path[i], APP_PATH_MAX)) {
            items[i].thumb_path = thumb_path[i];
        }
    }
    playback_page_set_rows(items, count);
    playback_page_update_storage(result->totalCount);
    playback_page_update_pager();

    /* 页面不在前台：数据已更新，等下次进入时再建焦点组。 */
    if(!page_active) {
        st->pending_focus = PB_FOCUS_KEEP;
        return ROE_SUCCESS;
    }

    /* 恢复焦点到语义位置，而不是下标。 */
    lv_obj_t * target = NULL;
    switch(st->pending_focus) {
    case PB_FOCUS_FIRST_ROW:
        if(count > 0) target = playback_page_item_obj(0);
        break;
    case PB_FOCUS_SEARCH:
        target = playback_page_focus_to_slot(PB_SLOT_SEARCH);
        break;
    case PB_FOCUS_PREV:
        target = playback_page_btn_prev() != NULL ? playback_page_btn_prev()->root : NULL;
        break;
    case PB_FOCUS_NEXT:
        target = playback_page_btn_next() != NULL ? playback_page_btn_next()->root : NULL;
        break;
    case PB_FOCUS_KEEP:
    default:
        break;
    }

    if(target != NULL) {
        ui_focus_group_focus(target);
    } else if(st->pending_focus == PB_FOCUS_FIRST_ROW) {
        /* 空列表：焦点退回 ALL，保持焦点组非空。 */
        lv_obj_t * all = playback_page_focus_to_slot(PB_SLOT_ALL);
        if(all != NULL) ui_focus_group_focus(all);
    }

    st->pending_focus = PB_FOCUS_KEEP;
    return ROE_SUCCESS;
}

/* ------------------------------------------------------------------ */
/* 删除响应                                                            */
/* ------------------------------------------------------------------ */

ROE_S32 playback_bridge_on_delete(UiResponseDeleteMediaFile * result)
{
    if(result == NULL) return ROE_FAILURE;

    if(result->result != 0U) {
        LV_LOG_WARN("[PLAYBACK] delete failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }

    if(!playback_page_is_ready()) return ROE_FAILURE;

    pb_state_t * st = pb_state();

    /* 删除后按「本页剩余条数」决定是否回退一页，再刷新。 */
    st->pending_request = PB_REQ_REFRESH;
    st->pending_focus = PB_FOCUS_FIRST_ROW;

    UiRequestGetMediaFileList request;
    pb_state_build_request(st, pb_state_page_start_index(st), &request);
    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &request);

    return ROE_SUCCESS;
}

/* ------------------------------------------------------------------ */
/* 播放 / 停止响应                                                     */
/* ------------------------------------------------------------------ */

ROE_S32 playback_bridge_on_play(UiResponsePlayMediaFile * result)
{
    if(result == NULL) return ROE_FAILURE;

    if(result->result != 0U) {
        LV_LOG_WARN("[PLAYBACK] play failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }

    if(keypad_group == NULL || ui_play_bar_page == NULL) {
        LV_LOG_ERROR("[PLAYBACK] play bar controls are not initialized");
        return ROE_FAILURE;
    }

    ui_focus_group_clear();
    ui_focus_group_add(ui_play_bar_page);
    lv_screen_load(ui_play_bar_page);
    return ROE_SUCCESS;
}

ROE_S32 playback_bridge_on_stop(UiResponseStopMediaFilePlay * result)
{
    if(result == NULL) return ROE_FAILURE;

    if(result->result != 0U) {
        LV_LOG_WARN("[PLAYBACK] stop failed result:%u", (unsigned)result->result);
        return ROE_FAILURE;
    }

    if(!playback_page_is_ready()) return ROE_FAILURE;

    /*
     * 先切屏再建焦点组：ui_focus_group_add() 内部用 lv_obj_is_valid()
     * （LVGL 9.5 中即 lv_obj_is_in_widget_tree），屏幕未加载时会被拒绝。
     */
    lv_screen_load(playback_page_root());
    playback_page_rebuild_focus_list();

    /* 聚焦回「之前播放的那一条」，序号在进入播放前记录。 */
    lv_obj_t * target = NULL;
    pb_state_t * st = pb_state();
    if(st->restore_row < st->paging.item_count) {
        target = playback_page_item_obj(st->restore_row);
    }
    if(target == NULL && st->paging.item_count > 0) {
        target = playback_page_item_obj(0);
    }
    if(target == NULL) target = playback_page_focus_to_slot(PB_SLOT_ALL);
    if(target != NULL) ui_focus_group_focus(target);

    return ROE_SUCCESS;
}

/* 共享层媒体响应端口的实现表（由 ui_app.c 里 ui_ipc_media_response_register 注册）。 */
static const ui_ipc_media_response_ops_t s_playback_media_ops = {
    .on_file_list = playback_bridge_on_file_list,
    .on_delete = playback_bridge_on_delete,
    .on_play = playback_bridge_on_play,
    .on_stop = playback_bridge_on_stop,
};

const ui_ipc_media_response_ops_t * playback_bridge_media_ops(void)
{
    return &s_playback_media_ops;
}
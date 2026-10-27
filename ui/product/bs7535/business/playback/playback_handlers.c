//
// 播放列表页 —— 按键事件
//
// 合并了原 playback_events.c 与 playback_navigation.c 的全部 ui_event_*。
//
// 与旧实现的关键差异：
//   1. 事件回调的 user_data 是【控件结构体指针】，不再靠数组下标识别身份。
//      => 新增/删除控件不会让已有回调错位。
//   2. 步进控件自带 field 字段，上下键直接改对应过滤条件，
//      不再 switch(playlist_state.current_index)。
//   3. 列表行保存完整文件名，播放/删除用 row->file 而不是回读 label 文本。
//

#include "playback_handlers.h"

#include "playback_page.h"
#include "playback_state.h"

#include "ui.h"
#include "ui/core/ui_focus_manager.h"
#include "ui/ipc/requests/request_sender.h"

#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* 内部工具                                                            */
/* ------------------------------------------------------------------ */

static uint32_t event_key(lv_event_t * e)
{
    /* LVGL 的 LV_EVENT_KEY 会把 group_send_data 的键码作为 param 传入。
     * 先用事件参数，避免 lv_indev_active() 指向鼠标/模拟器按钮等其它设备。 */
    uint32_t * key = (uint32_t *)lv_event_get_param(e);
    if(key != NULL) return *key;

    lv_indev_t * indev = lv_event_get_indev(e);
    return indev != NULL ? lv_indev_get_key(indev) : 0;
}

/* 上下键在整页循环移动焦点。编辑态时不移动（交给步进自己）。 */
static void handle_nav_key(uint32_t key)
{
    if(key == LV_KEY_UP) {
        ui_focus_group_next();
    } else if(key == LV_KEY_DOWN) {
        ui_focus_group_prev();
    }
}

/* 发送列表请求。filter_enabled 决定是否带上过滤条件。 */
static void request_file_list(bool filter_enabled, pb_request_t req, pb_focus_target_t focus)
{
    pb_state_t * st = pb_state();
    UiRequestGetMediaFileList request;

    st->filter_enabled = filter_enabled;
    st->pending_request = req;
    st->pending_focus = focus;

    /* 首次/条件搜索从第一页开始。 */
    if(req == PB_REQ_INITIAL) {
        st->paging.page = 1;
    }

    pb_state_build_request(st, pb_state_page_start_index(st), &request);
    UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &request);
}

/* ------------------------------------------------------------------ */
/* ALL 按钮                                                            */
/* ------------------------------------------------------------------ */

void pb_event_all(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        handle_nav_key(key);
        break;
    case LV_KEY_ENTER:
        /* ALL = 不带过滤条件，从第一页重查。 */
        request_file_list(false, PB_REQ_INITIAL, PB_FOCUS_FIRST_ROW);
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* Search 按钮                                                         */
/* ------------------------------------------------------------------ */

void pb_event_search(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        handle_nav_key(key);
        break;
    case LV_KEY_ENTER:
        /* Search = 带上当前过滤条件，从第一页查。 */
        request_file_list(true, PB_REQ_INITIAL, PB_FOCUS_SEARCH);
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* 数值步进（年/月/日/时/分）                                           */
/* ------------------------------------------------------------------ */

static void sync_spin_from_state(pb_spin_t * spin, uint8_t field)
{
    char buf[16];
    pb_state_filter_text(pb_state(), field, buf, sizeof(buf));
    pb_spin_set_text(spin, buf);
}

void pb_event_spin(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    pb_spin_t * spin = lv_event_get_user_data(e);
    if(spin == NULL) return;

    uint8_t field = spin->field;
    if(field >= 6) return;

    uint32_t key = event_key(e);

    if(!pb_spin_is_editing(spin)) {
        switch(key) {
        case LV_KEY_UP:
        case LV_KEY_DOWN:
            handle_nav_key(key);
            break;
        case LV_KEY_ENTER:
            /* 进入调整态：显示上下箭头 */
            lv_obj_add_state(spin->value, LV_STATE_USER_1);
            pb_spin_set_editing(spin, true);
            break;
        default:
            break;
        }
        return;
    }

    /* 调整态 */
    switch(key) {
    case LV_KEY_UP:
        pb_state_adjust_field(pb_state(), field, +1);
        sync_spin_from_state(spin, field);
        break;
    case LV_KEY_DOWN:
        pb_state_adjust_field(pb_state(), field, -1);
        sync_spin_from_state(spin, field);
        break;
    case LV_KEY_ENTER:
        /* 退出调整态 */
        lv_obj_clear_state(spin->value, LV_STATE_USER_1);
        pb_spin_set_editing(spin, false);
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* 模式按钮                                                            */
/* ------------------------------------------------------------------ */

void pb_event_mode_play(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        handle_nav_key(key);
        break;
    case LV_KEY_ENTER:
        pb_state()->mode = PB_MODE_PLAY;
        playback_page_refresh_mode_buttons();
        break;
    default:
        break;
    }
}

void pb_event_mode_delete(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        handle_nav_key(key);
        break;
    case LV_KEY_ENTER:
        pb_state()->mode = PB_MODE_DELETE;
        playback_page_refresh_mode_buttons();
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* 列表行                                                              */
/* ------------------------------------------------------------------ */

void pb_event_list_row(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    /* 两种视图（表格行 / 缩略图卡片）共用：user_data 是完整文件名。 */
    const char * file = (const char *)lv_event_get_user_data(e);
    if(file == NULL || file[0] == '\0') return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        handle_nav_key(key);
        break;
    case LV_KEY_ENTER: {
        /* 记录条目序号：从播放条返回时恢复焦点用。 */
        int16_t item_index = playback_page_item_index_of(lv_event_get_current_target(e));
        if(item_index >= 0) pb_state()->restore_row = (uint16_t)item_index;

        if(pb_state()->mode == PB_MODE_PLAY) {
            UiIpcSendPlayMediaFileRequest(global_parameters.send_msg_queue_id, (const ROE_S8 *)file);
        } else {
            UiIpcSendDeleteMediaFileRequest(global_parameters.send_msg_queue_id, (const ROE_S8 *)file);
            pb_state()->pending_focus = PB_FOCUS_FIRST_ROW;
        }
        break;
    }
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* 分页                                                                */
/* ------------------------------------------------------------------ */

void pb_event_back(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        handle_nav_key(key);
        break;
    case LV_KEY_ENTER:
        playback_page_hide();
        UiIpcSendExitPlaybackListRequest(global_parameters.send_msg_queue_id);
        break;
    default:
        break;
    }
}

void pb_event_prev_page(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        handle_nav_key(key);
        break;
    case LV_KEY_ENTER: {
        pb_state_t * st = pb_state();
        if(st->paging.page <= 1) break;

        /* 只设置意图，页码由 pb_state_apply_page() 在响应到达时统一调整。
         * 这里不能先改 page，否则会被扣两次。 */
        st->pending_request = PB_REQ_PREV;
        st->pending_focus = PB_FOCUS_PREV;

        uint32_t target = st->paging.page - 1;
        UiRequestGetMediaFileList request;
        pb_state_build_request(st, (target - 1) * pb_model_page_rows(), &request);
        UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &request);
        break;
    }
    default:
        break;
    }
}

void pb_event_next_page(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        handle_nav_key(key);
        break;
    case LV_KEY_ENTER: {
        pb_state_t * st = pb_state();
        if(st->paging.page == 0 || st->paging.page >= st->paging.page_count) break;

        /* 同上：页码留给 pb_state_apply_page() 调整。 */
        st->pending_request = PB_REQ_NEXT;
        st->pending_focus = PB_FOCUS_NEXT;
        uint32_t target = st->paging.page + 1;

        UiRequestGetMediaFileList request;
        pb_state_build_request(st, (target - 1) * pb_model_page_rows(), &request);
        UiIpcSendGetMediaFileListRequest(global_parameters.send_msg_queue_id, &request);
        break;
    }
    default:
        break;
    }
}

/* 播放条页面的单一焦点对象承接上/下/停止按键。 */
static bool s_playbar_events_bound;

void pb_playbar_bind_events(void)
{
    if(s_playbar_events_bound || ui_play_bar_page == NULL) return;
    lv_obj_add_event_cb(ui_play_bar_page, pb_event_playbar_key, LV_EVENT_KEY, NULL);
    s_playbar_events_bound = true;
}

void pb_event_playbar_key(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;

    uint32_t key = event_key(e);
    switch(key) {
    case LV_KEY_UP:
        UiIpcSendPlayAdjacentMediaFileRequest(global_parameters.send_msg_queue_id, 1);
        break;
    case LV_KEY_DOWN:
        UiIpcSendPlayAdjacentMediaFileRequest(global_parameters.send_msg_queue_id, 0);
        break;
    case LV_KEY_ENTER:
        UiIpcSendStopMediaFilePlayRequest(global_parameters.send_msg_queue_id);
        break;
    default:
        break;
    }
}
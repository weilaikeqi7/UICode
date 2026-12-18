/*
 * media_paging 实现：分页/筛选纯函数状态机。
 * 状态流转（pending_req 消费复位）见 media_paging.h 文件头。
 * 无全局状态、无 LVGL 依赖；所有函数对 NULL 入参静默容错。
 */
#include "ui/kit/media_browser/media_paging.h"
#include "ui/ipc/protocol/protocol.h"

#include <stdio.h>
#include <string.h>

#include "lvgl/lvgl.h"

bool ui_media_request_begin(ui_media_browser_state_t * st)
{
    if(st == NULL) return false;
    if(st->req_in_flight && lv_tick_elaps(st->req_sent_tick) < UI_MEDIA_REQ_TIMEOUT_MS) {
        return false;
    }
    st->req_in_flight = true;
    st->req_sent_tick = lv_tick_get();
    return true;
}

void ui_media_request_abort(ui_media_browser_state_t * st)
{
    if(st == NULL) return;
    st->req_in_flight = false;
    st->pending_req = UI_MEDIA_REQ_INITIAL;
    st->req_in_flight = false;
}

/* 当月天数：month 非法（含 0=不限）时按 31 处理，供筛选「日」字段做上限夹取。 */
int8_t ui_media_days_in_month(int16_t year, int8_t month)
{
    switch(month) {
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    case 2:
        if((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) return 29;
        return 28;
    default:
        return 31;
    }
}

void ui_media_filter_reset(ui_media_filter_t * f)
{
    if(f == NULL) return;
    f->year = UI_MEDIA_YEAR_ALL;
    f->month = 0;
    f->day = 0;
    f->hour = -1;
    f->minute = -1;
    f->second = -1;
    f->file_type = -1;
}

void ui_media_state_init(ui_media_browser_state_t * st, uint32_t page_rows)
{
    if(st == NULL) return;
    memset(st, 0, sizeof(*st));
    ui_media_filter_reset(&st->filter);
    st->paging.page_rows = (page_rows > 0U && page_rows <= UI_MAX_MEDIA_FILE_NUM_ONE_PAGE)
                               ? page_rows
                               : UI_MAX_MEDIA_FILE_NUM_ONE_PAGE;
}

/* 构造 9.3 列表请求。日期筛选是「前缀式」：协议要求上级字段不限时，
 * 下级字段必须一并置不限，因此逐级判断、遇不限即提前 return。 */
void ui_media_build_list_request(const ui_media_browser_state_t * st,
                                 uint32_t start_index,
                                 UiRequestGetMediaFileList * out_req)
{
    if(st == NULL || out_req == NULL) return;
    memset(out_req, 0, sizeof(*out_req));

    out_req->year = UI_MEDIA_YEAR_ALL;
    out_req->month = 0;
    out_req->day = 0;
    out_req->hour = -1;
    out_req->minute = -1;
    out_req->second = -1;
    out_req->requestedFileType = st->filter.file_type;
    out_req->startIndex = start_index;
    out_req->requestCount = (ROE_U8)(st->paging.page_rows > 0U ? st->paging.page_rows : 12U); /* 12 = 协议单页上限 UI_MAX_MEDIA_FILE_NUM_ONE_PAGE */

    if(!st->filter_enabled) return;
    if(st->filter.year == UI_MEDIA_YEAR_ALL) return; /* 年不限 => 月/日/时/分保持默认不限 */
    out_req->year = st->filter.year;
    if(st->filter.month == 0) return;
    out_req->month = st->filter.month;
    if(st->filter.day == 0) return;
    out_req->day = st->filter.day;
    if(st->filter.hour == -1) return;
    out_req->hour = st->filter.hour;
    if(st->filter.minute == -1) return;
    out_req->minute = st->filter.minute;
}

/* 状态机核心：列表响应到达后先更新总数/页数，再按 pending_req 推进页码，
 * 最后消费复位为 INITIAL —— 迟到或重复的响应不会再触发翻页。
 * 页码约定：0=空列表；非空时夹取到 [1, page_count]。 */
void ui_media_apply_page_response(ui_media_browser_state_t * st,
                                  uint32_t total_files,
                                  uint32_t item_count)
{
    if(st == NULL) return;
    uint32_t rows = st->paging.page_rows > 0U ? st->paging.page_rows : 12U;

    st->paging.total_files = total_files;
    st->paging.item_count = item_count;
    st->paging.page_count = (total_files == 0U) ? 0U : ((total_files + rows - 1U) / rows); /* 向上取整求页数 */

    switch(st->pending_req) {
    case UI_MEDIA_REQ_PREV:
        if(st->paging.page > 1U) st->paging.page--;
        break;
    case UI_MEDIA_REQ_NEXT:
        if(st->paging.page < st->paging.page_count) st->paging.page++;
        break;
    case UI_MEDIA_REQ_REFRESH:
        if(st->paging.page > st->paging.page_count && st->paging.page_count > 0U) {
            st->paging.page = st->paging.page_count; /* 刷新/删除后总页数可能缩水，夹到最后一页 */
        }
        break;
    case UI_MEDIA_REQ_INITIAL:
    default:
        break;
    }

    st->pending_req = UI_MEDIA_REQ_INITIAL;
    st->req_in_flight = false;

    if(total_files == 0U) {
        st->paging.page = 0U;
    } else if(st->paging.page == 0U) {
        st->paging.page = 1U;
    }

    if(st->paging.page > st->paging.page_count) {
        st->paging.page = st->paging.page_count;
    }
}

uint32_t ui_media_page_start_index(const ui_media_browser_state_t * st)
{
    if(st == NULL || st->paging.page == 0U) return 0U;
    uint32_t rows = st->paging.page_rows > 0U ? st->paging.page_rows : 12U;
    return (st->paging.page - 1U) * rows;
}

/* 删除一条后重拉列表的起始序号：本页只剩这一条且不是第一页时回退一页，
 * 避免停在空页；用 int32 中间量并夹 0，杜绝 page=0/1 时无符号下溢回绕。 */
uint32_t ui_media_delete_start_index(int32_t page, uint32_t page_rows,
                                     uint32_t cur_items, int32_t * out_page)
{
    int32_t target = page;
    if(cur_items <= 1U && target > 1) {
        target--;
    }
    int32_t start = (target - 1) * (int32_t)page_rows;
    if(start < 0) start = 0;
    if(out_page != NULL) *out_page = target;
    return (uint32_t)start;
}

/* 步进调整筛选字段：月/日/时/分在「不限档 + 合法值」构成的环上回绕，
 * 年份在 [2024, 2199] 边界钳位不回绕；上级变不限时级联清空下级（与请求构造的前缀式筛选保持一致）。 */
void ui_media_adjust_filter_field(ui_media_browser_state_t * st,
                                  ui_media_filter_field_t field,
                                  int step)
{
    if(st == NULL || step == 0) return;

    switch(field) {
    case UI_MEDIA_FIELD_YEAR: {
        int y = st->filter.year + step;
        if(y > UI_MEDIA_YEAR_MAX) y = UI_MEDIA_YEAR_MAX;
        if(y < UI_MEDIA_YEAR_ALL) y = UI_MEDIA_YEAR_ALL; /* 年份不回绕：2024 既是「不限」也是下限 */
        st->filter.year = (int16_t)y;
        if(y == UI_MEDIA_YEAR_ALL) {
            st->filter.month = 0;
            st->filter.day = 0;
            st->filter.hour = -1;
            st->filter.minute = -1;
        } else if(st->filter.month > 0) {
            int8_t max_d = ui_media_days_in_month(st->filter.year, st->filter.month);
            if(st->filter.day > max_d) st->filter.day = max_d; /* 换年后 2/29 之类日期夹到当月末 */
        }
        break;
    }
    case UI_MEDIA_FIELD_MONTH: {
        int m = st->filter.month + step;
        if(m > 12) m = 0;  /* 0 = 不限，参与环形回绕：12 -> 不限 -> 1 */
        if(m < 0) m = 12;
        st->filter.month = (int8_t)m;
        if(m == 0) {
            st->filter.day = 0;
            st->filter.hour = -1;
            st->filter.minute = -1;
        } else {
            int8_t max_d = ui_media_days_in_month(st->filter.year, st->filter.month);
            if(st->filter.day > max_d) st->filter.day = max_d;
        }
        break;
    }
    case UI_MEDIA_FIELD_DAY: {
        int8_t max_d = ui_media_days_in_month(st->filter.year, st->filter.month);
        int d = st->filter.day + step;
        if(d > max_d) d = 0;
        if(d < 0) d = max_d;
        st->filter.day = (int8_t)d;
        if(d == 0) {
            st->filter.hour = -1;
            st->filter.minute = -1;
        }
        break;
    }
    case UI_MEDIA_FIELD_HOUR: {
        int h = st->filter.hour + step;
        if(h > 23) h = -1; /* -1 = 不限，环形：23 -> 不限 -> 0 */
        if(h < -1) h = 23;
        st->filter.hour = (int8_t)h;
        if(h == -1) st->filter.minute = -1;
        break;
    }
    case UI_MEDIA_FIELD_MINUTE: {
        int min = st->filter.minute + step;
        if(min > 59) min = -1;
        if(min < -1) min = 59;
        st->filter.minute = (int8_t)min;
        break;
    }
    default:
        break;
    }
}

/* 生成筛选字段的显示文本：不限档用 all_label（产品传入已翻译的「全部」），
 * 年份完整 4 位，其余字段补零两位（%02d）。 */
void ui_media_filter_text(const ui_media_browser_state_t * st,
                          ui_media_filter_field_t field,
                          const char * all_label,
                          char * buf,
                          uint32_t buf_size)
{
    if(st == NULL || buf == NULL || buf_size == 0U) return;
    const char * all_str = (all_label != NULL) ? all_label : "All";

    int val = 0;
    bool unlimited = false;
    switch(field) {
    case UI_MEDIA_FIELD_YEAR:
        val = st->filter.year;
        unlimited = (st->filter.year == UI_MEDIA_YEAR_ALL);
        break;
    case UI_MEDIA_FIELD_MONTH:
        val = st->filter.month;
        unlimited = (st->filter.month == 0);
        break;
    case UI_MEDIA_FIELD_DAY:
        val = st->filter.day;
        unlimited = (st->filter.day == 0);
        break;
    case UI_MEDIA_FIELD_HOUR:
        val = st->filter.hour;
        unlimited = (st->filter.hour == -1);
        break;
    case UI_MEDIA_FIELD_MINUTE:
        val = st->filter.minute;
        unlimited = (st->filter.minute == -1);
        break;
    default:
        buf[0] = '\0';
        return;
    }

    if(unlimited) {
        snprintf(buf, buf_size, "%s", all_str);
    } else if(field == UI_MEDIA_FIELD_YEAR) {
        snprintf(buf, buf_size, "%d", val);
    } else {
        snprintf(buf, buf_size, "%02d", val);
    }
}

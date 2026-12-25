/*
 * media_paging 实现：分页/筛选纯函数状态机。
 * 状态流转见 media_paging.h 文件头。
 * 无全局状态；所有函数对 NULL 入参静默容错。
 */
#include "ui/kit/media_browser/media_paging.h"
#include "ui/ipc/protocol/protocol.h"

#include <stdio.h>
#include <string.h>

#include "lvgl/lvgl.h"

bool ui_media_request_begin(ui_media_browser_state_t * st,
                            uint32_t start_index,
                            const ui_media_filter_t * filter,
                            bool filter_enabled)
{
    if(st == NULL) return false;
    if(st->req_in_flight && lv_tick_elaps(st->req_sent_tick) < UI_MEDIA_REQ_TIMEOUT_MS) {
        return false;
    }
    st->req_superseded = st->req_in_flight;
    st->requested_start_index = start_index;
    st->pending_filter = (filter != NULL) ? *filter : st->filter;
    st->pending_filter_enabled = filter_enabled;
    st->req_in_flight = true;
    st->req_sent_tick = lv_tick_get();
    return true;
}

void ui_media_request_abort(ui_media_browser_state_t * st)
{
    if(st == NULL) return;
    st->req_in_flight = false;
    st->req_superseded = false;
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
    st->active_filter = st->filter;
    st->pending_filter = st->filter;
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

    const ui_media_filter_t * f = st->req_in_flight ? &st->pending_filter : &st->filter;
    bool enabled = st->req_in_flight ? st->pending_filter_enabled : st->filter_enabled;

    out_req->year = UI_MEDIA_YEAR_ALL;
    out_req->month = 0;
    out_req->day = 0;
    out_req->hour = -1;
    out_req->minute = -1;
    out_req->second = -1;
    out_req->requestedFileType = f->file_type;
    out_req->startIndex = start_index;
    out_req->requestCount = (ROE_U8)(st->paging.page_rows > 0U ? st->paging.page_rows : 12U); /* 12 = 协议单页上限 UI_MAX_MEDIA_FILE_NUM_ONE_PAGE */

    if(!enabled) return;
    if(f->year == UI_MEDIA_YEAR_ALL) return; /* 年不限 => 月/日/时/分保持默认不限 */
    out_req->year = f->year;
    if(f->month == 0) return;
    out_req->month = f->month;
    if(f->day == 0) return;
    out_req->day = f->day;
    if(f->hour == -1) return;
    out_req->hour = f->hour;
    if(f->minute == -1) return;
    out_req->minute = f->minute;
}

/* 仅接受对应在途请求的响应；超时顶替后若条目数与当前请求不符则视为迟到旧包丢弃。 */
bool ui_media_apply_page_response(ui_media_browser_state_t * st,
                                  uint32_t total_files,
                                  uint32_t item_count)
{
    if(st == NULL || !st->req_in_flight) return false;
    uint32_t rows = st->paging.page_rows > 0U ? st->paging.page_rows : 12U;

    if(st->req_superseded) {
        uint32_t expected = 0U;
        if(st->requested_start_index < total_files) {
            uint32_t rem = total_files - st->requested_start_index;
            expected = rem < rows ? rem : rows;
        }
        if(item_count != expected) {
            st->req_superseded = false;
            return false;
        }
    }

    st->paging.total_files = total_files;
    st->paging.item_count = item_count;
    st->paging.page_count = total_files / rows + (total_files % rows != 0U);
    st->active_filter = st->pending_filter;
    st->filter_enabled = st->pending_filter_enabled;

    if(total_files == 0U) {
        st->paging.page = 0U;
    } else {
        /* 先夹取到最后一条，避免极端起始条目的页码计算溢出。 */
        uint32_t index = st->requested_start_index < total_files
                         ? st->requested_start_index : total_files - 1U;
        st->paging.page = index / rows + 1U;
    }
    ui_media_request_abort(st);
    return true;
}

uint32_t ui_media_page_start_index(const ui_media_browser_state_t * st)
{
    if(st == NULL || st->paging.page == 0U) return 0U;
    uint32_t rows = st->paging.page_rows > 0U ? st->paging.page_rows : 12U;
    return (st->paging.page - 1U) * rows;
}

/* 删除一条后重拉列表的起始序号：本页只剩这一条且不是第一页时回退一页，
 * 避免停在空页。 */
uint32_t ui_media_delete_start_index(uint32_t page, uint32_t page_rows,
                                     uint32_t cur_items)
{
    if(page <= 1U) return 0U;
    uint32_t previous_pages = page - 1U;
    if(cur_items <= 1U) previous_pages--;
    return previous_pages * page_rows;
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

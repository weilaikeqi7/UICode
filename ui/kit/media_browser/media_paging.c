#include "ui/kit/media_browser/media_paging.h"
#include "ui/ipc/protocol/protocol.h"

#include <stdio.h>
#include <string.h>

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
    out_req->requestCount = (ROE_U8)(st->paging.page_rows > 0U ? st->paging.page_rows : 12U);

    if(!st->filter_enabled) return;
    if(st->filter.year == UI_MEDIA_YEAR_ALL) return;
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

void ui_media_apply_page_response(ui_media_browser_state_t * st,
                                  uint32_t total_files,
                                  uint32_t item_count)
{
    if(st == NULL) return;
    uint32_t rows = st->paging.page_rows > 0U ? st->paging.page_rows : 12U;

    st->paging.total_files = total_files;
    st->paging.item_count = item_count;
    st->paging.page_count = (total_files == 0U) ? 0U : ((total_files + rows - 1U) / rows);

    switch(st->pending_req) {
    case UI_MEDIA_REQ_PREV:
        if(st->paging.page > 1U) st->paging.page--;
        break;
    case UI_MEDIA_REQ_NEXT:
        if(st->paging.page < st->paging.page_count) st->paging.page++;
        break;
    case UI_MEDIA_REQ_REFRESH:
        if(st->paging.page > st->paging.page_count && st->paging.page_count > 0U) {
            st->paging.page = st->paging.page_count;
        }
        break;
    case UI_MEDIA_REQ_INITIAL:
    default:
        break;
    }

    st->pending_req = UI_MEDIA_REQ_INITIAL;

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

void ui_media_adjust_filter_field(ui_media_browser_state_t * st,
                                  ui_media_filter_field_t field,
                                  int step)
{
    if(st == NULL || step == 0) return;

    switch(field) {
    case UI_MEDIA_FIELD_YEAR: {
        int y = st->filter.year + step;
        if(y > UI_MEDIA_YEAR_MAX) y = UI_MEDIA_YEAR_MAX;
        if(y < UI_MEDIA_YEAR_ALL) y = UI_MEDIA_YEAR_ALL;
        st->filter.year = (int16_t)y;
        if(y == UI_MEDIA_YEAR_ALL) {
            st->filter.month = 0;
            st->filter.day = 0;
            st->filter.hour = -1;
            st->filter.minute = -1;
        } else if(st->filter.month > 0) {
            int8_t max_d = ui_media_days_in_month(st->filter.year, st->filter.month);
            if(st->filter.day > max_d) st->filter.day = max_d;
        }
        break;
    }
    case UI_MEDIA_FIELD_MONTH: {
        int m = st->filter.month + step;
        if(m > 12) m = 0;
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
        if(h > 23) h = -1;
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

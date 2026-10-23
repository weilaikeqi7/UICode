//
// 播放列表页 —— 领域状态实现
//
// 纯逻辑，不引用 LVGL。请求体构造与页码计算集中在这里，
// IPC 响应层与事件层都只调用这些函数，不再各自重算。
//

#include "playback_state.h"

#include <stdio.h>
#include <string.h>

static pb_state_t s_state;

pb_state_t * pb_state(void)
{
    return &s_state;
}

int8_t pb_state_days_in_month(int16_t year, int8_t month)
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

void pb_state_build_request(const pb_state_t * st, uint32_t start_index, UiRequestGetMediaFileList * request)
{
    if(st == NULL || request == NULL) return;

    memset(request, 0, sizeof(*request));

    /* 默认值：全部不限 */
    request->year = PB_YEAR_ALL;
    request->month = 0;
    request->day = 0;
    request->hour = -1;
    request->minute = -1;
    request->second = -1;
    request->requestedFileType = -1;
    request->startIndex = start_index;
    request->requestCount = PB_MAX_ROWS;

    if(!st->filter_enabled) return;

    /* 逐级生效：只有上级条件已确定，下级条件才参与过滤。
     * 与原有实现一致：年是哨兵则后面全部忽略。 */
    if(st->filter.year == PB_YEAR_ALL) return;
    request->year = st->filter.year;

    if(st->filter.month == 0) return;
    request->month = st->filter.month;

    if(st->filter.day == 0) return;
    request->day = st->filter.day;

    if(st->filter.hour == -1) return;
    request->hour = st->filter.hour;

    if(st->filter.minute == -1) return;
    request->minute = st->filter.minute;
}

uint32_t pb_state_page_start_index(const pb_state_t * st)
{
    if(st == NULL || st->paging.page == 0) return 0;
    return (st->paging.page - 1) * PB_MAX_ROWS;
}

void pb_state_apply_page(pb_state_t * st, uint32_t total_files, uint32_t item_count)
{
    if(st == NULL) return;

    st->paging.total_files = total_files;
    st->paging.item_count = item_count;

    /* 总页数 = ceil(total / 每页条数) */
    if(total_files == 0) {
        st->paging.page_count = 0;
    } else {
        st->paging.page_count = (total_files + PB_MAX_ROWS - 1) / PB_MAX_ROWS;
    }

    /* 按待处理请求调整页码。 */
    switch(st->pending_request) {
    case PB_REQ_PREV:
        if(st->paging.page > 1) st->paging.page--;
        break;
    case PB_REQ_NEXT:
        if(st->paging.page < st->paging.page_count) st->paging.page++;
        break;
    case PB_REQ_REFRESH:
        /* 删除后刷新：页码本身不变，只在「当前页已超出新的总页数」时回退
         * （例如删掉最后一页的唯一一条）。不能只看 item_count：
         * 删一条后本页仍有数据时页码不该动。 */
        if(st->paging.page > st->paging.page_count && st->paging.page_count > 0) {
            st->paging.page = st->paging.page_count;
        }
        break;
    case PB_REQ_INITIAL:
    default:
        break;
    }

    /* 消费请求类型，避免下一次响应重复调整页码。 */
    st->pending_request = PB_REQ_INITIAL;

    /* 空列表统一用 page = 0 表示。 */
    if(total_files == 0) {
        st->paging.page = 0;
    } else if(st->paging.page == 0) {
        st->paging.page = 1;
    }

    /* 页码不得超过总页数。 */
    if(st->paging.page > st->paging.page_count) {
        st->paging.page = st->paging.page_count;
    }
}

void pb_state_filter_text(const pb_state_t * st, uint8_t field, char * buf, uint32_t buf_size)
{
    if(st == NULL || buf == NULL || buf_size == 0) return;

    int value = 0;
    bool unlimited = false;

    switch(field) {
    case PB_FIELD_YEAR:
        value = st->filter.year;
        unlimited = (st->filter.year == PB_YEAR_ALL);
        break;
    case PB_FIELD_MONTH:
        value = st->filter.month;
        unlimited = (st->filter.month == 0);
        break;
    case PB_FIELD_DAY:
        value = st->filter.day;
        unlimited = (st->filter.day == 0);
        break;
    case PB_FIELD_HOUR:
        value = st->filter.hour;
        unlimited = (st->filter.hour == -1);
        break;
    case PB_FIELD_MINUTE:
        value = st->filter.minute;
        unlimited = (st->filter.minute == -1);
        break;
    default:
        buf[0] = '\0';
        return;
    }

    if(unlimited) {
        snprintf(buf, buf_size, "All");
    } else if(field == PB_FIELD_YEAR) {
        snprintf(buf, buf_size, "%d", value);
    } else {
        snprintf(buf, buf_size, "%02d", value);
    }
}

void pb_state_adjust_field(pb_state_t * st, uint8_t field, int step)
{
    if(st == NULL || step == 0) return;

    switch(field) {
    case PB_FIELD_YEAR: {
        int year = st->filter.year + step;
        if(year > 2199) year = 2199;
        if(year < PB_YEAR_ALL) year = PB_YEAR_ALL;
        st->filter.year = (int16_t)year;
        /* 年份回落到哨兵时，下级条件一并复位，避免残留无效组合。 */
        if(year == PB_YEAR_ALL) {
            st->filter.month = 0;
            st->filter.day = 0;
            st->filter.hour = -1;
            st->filter.minute = -1;
        }
        break;
    }
    case PB_FIELD_MONTH: {
        int month = st->filter.month + step;
        if(month > 12) month = 0;
        if(month < 0) month = 12;
        st->filter.month = (int8_t)month;
        if(month == 0) {
            st->filter.day = 0;
            st->filter.hour = -1;
            st->filter.minute = -1;
        } else {
            /* 月份变化后日期可能越界，收敛到当月最大天数。 */
            int8_t max_day = pb_state_days_in_month(st->filter.year, st->filter.month);
            if(st->filter.day > max_day) st->filter.day = max_day;
        }
        break;
    }
    case PB_FIELD_DAY: {
        int8_t max_day = pb_state_days_in_month(st->filter.year, st->filter.month);
        int day = st->filter.day + step;
        if(day > max_day) day = 0;
        if(day < 0) day = max_day;
        st->filter.day = (int8_t)day;
        if(day == 0) {
            st->filter.hour = -1;
            st->filter.minute = -1;
        }
        break;
    }
    case PB_FIELD_HOUR: {
        int hour = st->filter.hour + step;
        if(hour > 23) hour = -1;
        if(hour < -1) hour = 23;
        st->filter.hour = (int8_t)hour;
        if(hour == -1) st->filter.minute = -1;
        break;
    }
    case PB_FIELD_MINUTE: {
        int minute = st->filter.minute + step;
        if(minute > 59) minute = -1;
        if(minute < -1) minute = 59;
        st->filter.minute = (int8_t)minute;
        break;
    }
    default:
        break;
    }
}

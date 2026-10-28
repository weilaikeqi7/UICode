//
// 播放列表页 —— 领域状态实现
//
// 请求体构造、页码计算与缩略图路径解析集中在这里，
// IPC 响应层与事件层都只调用这些函数，不再各自重算。
//
// 注：缩略图路径需要枚举目录来匹配真实文件名，因此依赖 LVGL 的
// lv_fs_* 接口；其余函数仍是纯逻辑。
//

#include "playback_state.h"

#include <stdio.h>
#include <string.h>

#include "lvgl.h"
#include "ui/core/app_state.h"

static pb_state_t s_state;

pb_state_t * pb_state(void)
{
    return &s_state;
}

/*
 * 缩略图目录 = 相册绝对路径 + 缩略图相对路径。
 *
 * 例：album="/mnt/camera" thumbnail=".thumbs" -> "/mnt/camera/.thumbs"
 *
 * 前缀 "A:" 是 LVGL 文件系统驱动的盘符（lv_conf.h 中 LV_FS_STDIO_LETTER），
 * lv_fs_dir_open()/lv_image_set_src() 读文件时必须带；缺少盘符会失败。
 */
#define PB_FS_LETTER "A:"

bool pb_state_thumbnail_dir(const pb_state_t * st, char * out, uint32_t out_size)
{
    if(st == NULL || out == NULL || out_size == 0) return false;
    if(g_app.resources.album[0] == '\0') return false;

    int written = snprintf(out, out_size, "%s%s", PB_FS_LETTER, g_app.resources.album);
    if(written < 0 || (uint32_t)written >= out_size) return false;

    const char * dir = g_app.resources.thumbnail;
    if(dir == NULL) return true;

    while(*dir == '/') dir++;
    if(*dir == '\0') return true;

    size_t len = strlen(out);
    if(len > 0 && out[len - 1] != '/') {
        if(len + 1 >= out_size) return false;
        out[len++] = '/';
        out[len] = '\0';
    }
    if(len + strlen(dir) >= out_size) return false;
    strcat(out, dir);
    return true;
}

/* 取文件名的最后一段（去掉目录部分）。 */
static const char * path_basename(const char * path)
{
    const char * base = path;
    for(const char * p = path; *p != '\0'; p++) {
        if(*p == '/') base = p + 1;
    }
    return base;
}

/* 比较两个文件名的主干（忽略最后一个 '.' 之后的部分）。 */
static bool same_stem(const char * a, const char * b)
{
    const char * a_end = strrchr(a, '.');
    const char * b_end = strrchr(b, '.');
    size_t a_len = (a_end != NULL) ? (size_t)(a_end - a) : strlen(a);
    size_t b_len = (b_end != NULL) ? (size_t)(b_end - b) : strlen(b);

    return a_len == b_len && strncmp(a, b, a_len) == 0;
}

bool pb_state_thumbnail_path(const pb_state_t * st, const char * file, char * out, uint32_t out_size)
{
    if(st == NULL || out == NULL || out_size == 0 || file == NULL || file[0] == '\0') {
        return false;
    }

    char dir[APP_PATH_MAX];
    if(!pb_state_thumbnail_dir(st, dir, sizeof(dir))) return false;

    const char * target = path_basename(file);

    /*
     * 缩略图后缀不固定，按目录内容查找主文件名相同的真实文件。
     * 目录为空或未命中时，回退到 .jpg —— 主控行为稳定时二者等价，
     * 但回退能保证文件系统暂不可用时界面仍有尝试路径。
     */
    lv_fs_dir_t rddir;
    if(lv_fs_dir_open(&rddir, dir) == LV_FS_RES_OK) {
        char name[APP_PATH_MAX];
        while(lv_fs_dir_read(&rddir, name, sizeof(name)) == LV_FS_RES_OK) {
            if(name[0] == '\0') break;
            /* 跳过 . / .. 等目录项 */
            if(name[0] == '.') continue;

            if(same_stem(name, target)) {
                int written = snprintf(out, out_size, "%s/%s", dir, name);
                lv_fs_dir_close(&rddir);
                return written > 0 && (uint32_t)written < out_size;
            }
        }
        lv_fs_dir_close(&rddir);
    }

    /* 回退：主文件名 + .jpg */
    const char * dot = strrchr(target, '.');
    size_t stem_len = (dot != NULL) ? (size_t)(dot - target) : strlen(target);
    int written = snprintf(out, out_size, "%s/%.*s.jpg", dir, (int)stem_len, target);
    return written > 0 && (uint32_t)written < out_size;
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
    /* 每页条数随视图变化：表格 10 条，缩略图 12 条（4x3）。 */
    request->requestCount = (ROE_U8)pb_model_page_rows();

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
    return (st->paging.page - 1) * pb_model_page_rows();
}

void pb_state_apply_page(pb_state_t * st, uint32_t total_files, uint32_t item_count)
{
    if(st == NULL) return;

    st->paging.total_files = total_files;
    st->paging.item_count = item_count;

    /* 总页数 = ceil(total / 每页条数) */
    const uint32_t page_rows = pb_model_page_rows();
    if(total_files == 0) {
        st->paging.page_count = 0;
    } else {
        st->paging.page_count = (total_files + page_rows - 1) / page_rows;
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

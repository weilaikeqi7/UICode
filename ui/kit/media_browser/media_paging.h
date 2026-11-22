#ifndef UI_KIT_MEDIA_PAGING_H
#define UI_KIT_MEDIA_PAGING_H

#include "ui/ipc/protocol/wire_requests.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 线上协议沿用 2024 作为「不限年份」哨兵（与主控端严格一致）。 */
#define UI_MEDIA_YEAR_ALL 2024
#define UI_MEDIA_YEAR_MAX 2199

typedef enum {
    UI_MEDIA_FIELD_YEAR = 0,
    UI_MEDIA_FIELD_MONTH,
    UI_MEDIA_FIELD_DAY,
    UI_MEDIA_FIELD_HOUR,
    UI_MEDIA_FIELD_MINUTE,
} ui_media_filter_field_t;

typedef enum {
    UI_MEDIA_MODE_PLAY   = 0,
    UI_MEDIA_MODE_DELETE = 1,
} ui_media_mode_t;

typedef enum {
    UI_MEDIA_REQ_INITIAL = 0,
    UI_MEDIA_REQ_PREV,
    UI_MEDIA_REQ_NEXT,
    UI_MEDIA_REQ_REFRESH,
} ui_media_req_kind_t;

typedef struct {
    int16_t year;      /* UI_MEDIA_YEAR_ALL = 不限 */
    int8_t  month;     /* 0 = 不限 */
    int8_t  day;       /* 0 = 不限 */
    int8_t  hour;      /* -1 = 不限 */
    int8_t  minute;    /* -1 = 不限 */
    int8_t  second;    /* -1 = 不限 */
    int8_t  file_type; /* -1全部 / 0照片 / 1视频 / 2音频 */
} ui_media_filter_t;

typedef struct {
    uint32_t page;        /* 1-based；0 表示空列表 */
    uint32_t page_count;
    uint32_t total_files;
    uint32_t item_count;
    uint32_t page_rows;   /* 每页条数：表格 10 / 缩略图 12 */
} ui_media_paging_t;

typedef struct {
    ui_media_filter_t   filter;
    ui_media_paging_t   paging;
    ui_media_mode_t     mode;
    ui_media_req_kind_t pending_req;
    bool                filter_enabled;
    uint16_t            restore_row;
} ui_media_browser_state_t;

/* 闰年天数计算（同步供日期设置编辑器复用）。 */
int8_t ui_media_days_in_month(int16_t year, int8_t month);

void ui_media_state_init(ui_media_browser_state_t * st, uint32_t page_rows);
void ui_media_filter_reset(ui_media_filter_t * f);

/* 构造 9.3 获取媒体文件列表请求（保证请求体零初始化）。 */
void ui_media_build_list_request(const ui_media_browser_state_t * st,
                                 uint32_t start_index,
                                 UiRequestGetMediaFileList * out_req);

/* 响应到达后更新分页并【消费复位】pending_req，彻底杜绝乱序重复翻页。 */
void ui_media_apply_page_response(ui_media_browser_state_t * st,
                                  uint32_t total_files,
                                  uint32_t item_count);

uint32_t ui_media_page_start_index(const ui_media_browser_state_t * st);

/* 删除当前页一条记录后计算重新拉取的起始序号，并按需回退页码（绝不回绕下溢）。 */
uint32_t ui_media_delete_start_index(int32_t page, uint32_t page_rows,
                                     uint32_t cur_items, int32_t * out_page);

void ui_media_adjust_filter_field(ui_media_browser_state_t * st,
                                  ui_media_filter_field_t field,
                                  int step);

void ui_media_filter_text(const ui_media_browser_state_t * st,
                          ui_media_filter_field_t field,
                          const char * all_label,
                          char * buf,
                          uint32_t buf_size);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_MEDIA_PAGING_H */

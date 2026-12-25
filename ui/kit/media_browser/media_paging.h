/*
 * media_paging —— 回放浏览器分页/筛选纯函数状态机（Layer 3 media_browser）。
 *
 * 职责：维护回放文件列表的筛选条件（年/月/日/时/分 + 文件类型）、分页信息
 * 与「待决请求」状态，构造 9341 协议 9.3 获取媒体文件列表请求，并在响应
 * 到达时更新页码。状态由调用方持有，在途超时使用 LVGL tick，
 * 可由产品模拟器脱离目标板验证。
 *
 * 首页、筛选和翻页请求都登记发送时的 start_index。响应到达后
 * apply_page_response 用该起始条目计算并夹取页码，同时清除在途状态。
 *
 * 对外 API：state_init / filter_reset / build_list_request /
 *           apply_page_response / page_start_index / delete_start_index /
 *           adjust_filter_field / filter_text / days_in_month。
 *
 * 产品层用法：products/<name>/features/playback_ctrl.c 把
 * ui_media_browser_state_t 内嵌在回放状态里。IPC 桥收到列表响应后
 * 调 apply_page_response 再刷新视图。
 * restore_row 由产品维护（进入全屏播放前记下的行号，返回时恢复选中行）。
 *
 * 产品状态在 UI 线程读写，IPC 响应经事件队列转投 UI 线程处理。
 */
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
    ui_media_filter_t   filter;                 /* UI 编辑中的筛选条件 */
    ui_media_filter_t   active_filter;          /* 当前已显示列表对应的生效筛选条件 */
    ui_media_filter_t   pending_filter;         /* 在途请求携带的筛选条件（成功响应后提交） */
    ui_media_paging_t   paging;
    ui_media_mode_t     mode;
    uint32_t            requested_start_index;  /* 在途列表请求的起始条目，0 表示首页 */
    bool                filter_enabled;         /* 当前已显示列表是否启用日期筛选 */
    bool                pending_filter_enabled; /* 在途请求是否启用日期筛选 */
    uint16_t            restore_row;            /* 产品用：退出全屏播放后恢复的页内选中行 */
    bool                req_in_flight;          /* 列表请求已发出、响应未到 */
    bool                req_superseded;         /* 本次请求顶替了超时前序请求，需防旧包错页 */
    uint32_t            req_sent_tick;          /* 发出时刻（lv_tick），用于超时复位 */
} ui_media_browser_state_t;

#define UI_MEDIA_REQ_TIMEOUT_MS 3000U

/* 发列表请求前调用：已有请求在途且未超时返回 false（调用方应放弃本次请求，防连按乱序）；
 * 否则登记在途起始序号与待提交筛选条件并返回 true。发送失败时调用方须调 ui_media_request_abort 复位。 */
bool ui_media_request_begin(ui_media_browser_state_t * st,
                            uint32_t start_index,
                            const ui_media_filter_t * filter,
                            bool filter_enabled);
void ui_media_request_abort(ui_media_browser_state_t * st);

/* 闰年天数计算（同步供日期设置编辑器复用）。 */
int8_t ui_media_days_in_month(int16_t year, int8_t month);

void ui_media_state_init(ui_media_browser_state_t * st, uint32_t page_rows); /* page_rows 越界回落协议上限 12 */
void ui_media_filter_reset(ui_media_filter_t * f);                           /* 全部字段置「不限」哨兵值 */

/* 构造 9.3 获取媒体文件列表请求（保证请求体零初始化）。 */
void ui_media_build_list_request(const ui_media_browser_state_t * st,
                                 uint32_t start_index,
                                 UiRequestGetMediaFileList * out_req);

/* 成功响应更新列表计数、提交生效筛选条件并以已登记的起始条目计算页码。
 * 无在途请求或判定为被顶替超时请求的迟到旧包时返回 false，调用方应忽略该响应。 */
bool ui_media_apply_page_response(ui_media_browser_state_t * st,
                                  uint32_t total_files,
                                  uint32_t item_count);

/* 按当前显示页计算起始序号，适用于刷新当前页；
 * 翻页请求需由调用方按目标页自行计算 start_index。 */
uint32_t ui_media_page_start_index(const ui_media_browser_state_t * st);

/* 删除当前页一条记录后计算重新拉取的起始序号，并按需回退页码（绝不回绕下溢）。
 * cur_items 为删除前的当前页条目数。 */
uint32_t ui_media_delete_start_index(uint32_t page, uint32_t page_rows,
                                     uint32_t cur_items);

/* 步进调整筛选字段（step=±1）：月/日/时/分环形回绕（含「不限」档），
 * 年份在 [2024, 2199] 边界钳位不回绕（2024 即「不限」）；
 * 上级字段变「不限」时级联清空下级；年/月变化时按当月天数夹取「日」。 */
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

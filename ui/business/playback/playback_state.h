//
// 播放列表页 —— 领域状态
//
// 只描述「页面处于什么状态」，不引用 LVGL。
// 原来混在 PlayListState 里的五种职责拆开：
//   过滤条件 / 分页 / 模式 / 待处理请求 / 焦点恢复
//
// 关键修正：pending_request 在响应到达后【消费并复位】。
// 原实现 req_type 置位后不复位，请求失败或乱序响应会让页码被重复调整。
//

#ifndef UI_PLAYBACK_STATE_H
#define UI_PLAYBACK_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "ui/ipc/protocol/request_types.h"
#include "ui/business/playback/model/playback_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 年份哨兵 =「不限年份」。
 *
 * 注意：协议文档写的是「2025 表示匹配所有年、有效范围 2025-2199」，
 * 但现有实现一直发送 2024 作为哨兵且对端按此工作。本次重构保持线上
 * 行为不变，因此继续用 2024；如需改成 2025 必须与主控对端同步。
 */
#define PB_YEAR_ALL 2024

typedef enum {
    PB_MODE_PLAY = 0,
    PB_MODE_DELETE = 1,
} pb_mode_t;

/* 待处理的请求类型：决定响应到达后页码如何变化。 */
typedef enum {
    PB_REQ_INITIAL = 0, /* 首次/刷新：页码保持不变 */
    PB_REQ_PREV,        /* 上一页：page-- */
    PB_REQ_NEXT,        /* 下一页：page++ */
    PB_REQ_REFRESH,     /* 删除后刷新：页码按剩余条数回退 */
} pb_request_t;

/* 响应到达后焦点应落在哪里。 */
typedef enum {
    PB_FOCUS_FIRST_ROW = 0, /* 列表第一行（ALL 搜索） */
    PB_FOCUS_SEARCH,        /* Search 按钮（条件搜索） */
    PB_FOCUS_PREV,          /* Previous 按钮 */
    PB_FOCUS_NEXT,          /* Next 按钮 */
    PB_FOCUS_KEEP,          /* 保持当前焦点 */
} pb_focus_target_t;

typedef struct {
    int16_t year;     /* PB_YEAR_ALL 表示不限 */
    int8_t month;     /* 0 表示不限 */
    int8_t day;       /* 0 表示不限 */
    int8_t hour;      /* -1 表示不限 */
    int8_t minute;    /* -1 表示不限 */
    int8_t second;    /* -1 表示不限 */
    int8_t file_type; /* -1 全部 / 0 照片 / 1 视频 / 2 音频 */
} pb_filter_t;

typedef struct {
    uint32_t page;        /* 从 1 开始；0 表示无数据 */
    uint32_t page_count;  /* 总页数；0 表示无数据 */
    uint32_t total_files; /* 符合条件的文件总数 */
    uint32_t item_count;  /* 当前页实际条数 */
} pb_paging_t;

/* 3.1.2 资源路径信息：缩略图路径相对于相册路径。 */
#define PB_PATH_MAX 256

typedef struct {
    char album[PB_PATH_MAX];
    char thumbnail[PB_PATH_MAX]; /* 相对于 album */
    char reticle[PB_PATH_MAX];
    char translate[PB_PATH_MAX];
} pb_resource_paths_t;

typedef struct {
    pb_filter_t filter;
    pb_paging_t paging;
    pb_mode_t mode;
    pb_request_t pending_request;
    pb_focus_target_t pending_focus;
    bool filter_enabled;  /* ALL 用 false（忽略条件），Search 用 true */
    uint16_t restore_row; /* 从播放条返回时要恢复焦点的行号 */
    pb_resource_paths_t resources;
} pb_state_t;

/* 全局实例 */
pb_state_t * pb_state(void);

/* ---- 纯逻辑（无 LVGL，可单测） ---- */

/* 把过滤条件写进协议请求体。request 由调用方提供。 */
void pb_state_build_request(const pb_state_t * st, uint32_t start_index, UiRequestGetMediaFileList * request);

/* 响应到达后更新分页并【消费】pending_request。
 * total_files 来自报文 totalCount，item_count 是本页实际条数。 */
void pb_state_apply_page(pb_state_t * st, uint32_t total_files, uint32_t item_count);

/* 当前页第一条的全局序号，用于翻页请求与删除后刷新。 */
uint32_t pb_state_page_start_index(const pb_state_t * st);

/* 把内部过滤器渲染成界面文字（"All" / "05" / "2025"）。 */
void pb_state_filter_text(const pb_state_t * st, uint8_t field, char * buf, uint32_t buf_size);

/* 按步进量调整某个过滤字段。step=+1 / -1。
 * field 用 pb_field_t 的整数值（与 model 层一致）。 */
void pb_state_adjust_field(pb_state_t * st, uint8_t field, int step);

/* 某年某月的天数（考虑闰年）。 */
int8_t pb_state_days_in_month(int16_t year, int8_t month);

/*
 * 在缩略图目录下查找与媒体文件【主文件名】相同的真实文件。
 * 后缀不固定（可能是 .jpg/.jpeg/.png 等），因此必须按目录内容匹配。
 * 结果写入 out（PB_PATH_MAX）；未命中或路径未就绪返回 false。
 */
bool pb_state_thumbnail_path(const pb_state_t * st, const char * file, char * out, uint32_t out_size);

/* 缩略图目录的绝对路径（含 LVGL 盘符），供目录枚举使用。 */
bool pb_state_thumbnail_dir(const pb_state_t * st, char * out, uint32_t out_size);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_PLAYBACK_STATE_H */

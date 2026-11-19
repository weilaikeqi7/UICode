//
// 播放列表页 —— 页面层
//
// 页面持有全部 LVGL 对象，对外只暴露语义接口：
// 调用方不需要知道控件是 button 还是 spin，也不需要拿下标。
//

#ifndef UI_PLAYBACK_PAGE_H
#define UI_PLAYBACK_PAGE_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"
#include "business/playback/model/playback_model.h"
#include "business/playback/playback_state.h"
#include "business/playback/widgets/playback_widgets.h"
#include "ui/core/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 当前生效的列表呈现方式（来自 --playview 参数）。 */
PlaybackViewMode playback_page_view_mode(void);

/* 焦点槽：过滤栏 + 模式按钮用固定槽，列表行与分页按钮动态追加。 */
typedef struct {
    lv_obj_t * objects[PB_MAX_SLOTS + PB_MAX_ROWS + 4];
    uint16_t count;
} pb_focus_list_t;

/* ---- 生命周期 ---- */
void playback_page_init(void);
void playback_page_destroy(void);
void playback_page_show(void);
void playback_page_hide(void);
lv_obj_t * playback_page_root(void);
bool playback_page_is_ready(void);

/* ---- 控件访问（事件层用） ---- */
pb_button_t * playback_page_button(uint8_t slot);
pb_spin_t * playback_page_spin(uint8_t field);

/* 分页栏的三个按钮与指示器 */
pb_button_t * playback_page_btn_back(void);
pb_button_t * playback_page_btn_prev(void);
pb_button_t * playback_page_btn_next(void);
pb_button_t * playback_page_indicator(void);

/* ---- 焦点 ---- */
pb_focus_list_t * playback_page_focus_list(void);
void playback_page_rebuild_focus_list(void);
lv_obj_t * playback_page_focus_to_slot(uint8_t slot);

/* ---- 数据刷新 ---- */
/* 用新的文件列表替换当前页（会自动删除旧行）。超出一页的条目被忽略。
 * thumb_paths 仅在缩略图视图使用，可为 NULL。 */
/* 一条媒体文件在界面上需要的全部信息（两种视图共用）。 */
typedef struct {
    const char * file;        /* 完整文件名 */
    const char * size;        /* "1.60MB" */
    const char * duration;    /* "00:01:08" */
    const char * time;        /* "2026-10-26 18:05:28" */
    const char * thumb_path;  /* 缩略图绝对路径，可为 NULL */
    uint8_t media_type;       /* PB_MEDIA_* */
} pb_item_t;

void playback_page_set_rows(const pb_item_t * items, uint16_t count);

/* 当前页某一行（供事件层取完整文件名）。越界返回 NULL。 */
pb_list_row_t * playback_page_row(uint16_t index);

/* 当前页某个缩略图卡片；表格视图下返回 NULL。 */
pb_thumb_t * playback_page_thumb(uint16_t index);

/* 某个控件是本页第几个条目；不是条目则返回 -1。两种视图通用。 */
int16_t playback_page_item_index_of(lv_obj_t * obj);

/* 第 index 个条目的完整文件名（两种视图通用）。 */
const char * playback_page_item_file(uint16_t index);

/* 第 index 个条目的可聚焦控件（两种视图通用）。 */
lv_obj_t * playback_page_item_obj(uint16_t index);

/* 当前页行数 */
uint16_t playback_page_row_count(void);

/* 反查某个控件是不是列表行；是则返回行号，否则 -1。 */
int16_t playback_page_row_index_of(lv_obj_t * obj);

/* 存储信息标签 */
void playback_page_update_storage(uint32_t total_files);

/* 分页指示器 */
void playback_page_update_pager(void);

/* 模式按钮激活态：只改边框（青=激活/灰=未激活）。焦点态由控件自己维护。 */
void playback_page_refresh_mode_buttons(void);

/* 过滤条件变化后，把内部状态渲染到 5 个步进控件上。 */
void playback_page_sync_filter_ui(void);

/* 语言切换支持：重新翻译页面上的所有文本 */
void playback_page_relocalize(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_PLAYBACK_PAGE_H */

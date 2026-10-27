//
// 播放列表页 —— 按键事件声明
//
// 与 menu 模块的 event_internal.h 同构：这里是数据表 handler 字段的
// 前置声明来源。builder 创建控件时把对应的回调绑上去。
//

#ifndef UI_PLAYBACK_HANDLERS_H
#define UI_PLAYBACK_HANDLERS_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 过滤栏 */
void pb_event_all(lv_event_t * e);
void pb_event_search(lv_event_t * e);
void pb_event_spin(lv_event_t * e);

/* 模式按钮 */
void pb_event_mode_play(lv_event_t * e);
void pb_event_mode_delete(lv_event_t * e);

/* 列表行 */
void pb_event_list_row(lv_event_t * e);

/* 分页栏 */
void pb_event_back(lv_event_t * e);
void pb_event_prev_page(lv_event_t * e);
void pb_event_next_page(lv_event_t * e);

/* 播放条页面 */
void pb_playbar_bind_events(void);
void pb_event_playbar_key(lv_event_t * e);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_PLAYBACK_HANDLERS_H */

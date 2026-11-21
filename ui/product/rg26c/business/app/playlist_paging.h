//
// RG26C 播放列表分页算术。
//
// 单独成文件的原因：这段计算与控件、LVGL、IPC 无关，但要能脱离整棵 UI
// 直接单元测试（tools/tests/playlist_delete_index）。msgRes.c 只负责把
// 状态喂进来、把结果发出去。
//

#ifndef RG26C_PLAYLIST_PAGING_H
#define RG26C_PLAYLIST_PAGING_H

#include <stdint.h>

#include "ui/core/roe_types.h"

/*
 * 删除成功后重新拉取列表的起始序号。
 *
 * page      当前页（1 起；0 表示空列表）
 * rows      每页条数
 * items     本页当前条目数
 * page_io   输入当前页，输出调整后的页（可为 NULL）
 *
 * 本页只剩一条且不在第 1 页时退回上一页；返回值恒 >= 0，不会因为
 * 第 1 页退页而把序号算成负数再转成无符号巨大值。
 */
ROE_U32 playlist_delete_start_index(int32_t page, uint32_t rows, uint32_t items, int32_t * page_io);

#endif // RG26C_PLAYLIST_PAGING_H

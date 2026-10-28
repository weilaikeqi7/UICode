//
// RG26C 播放列表 —— 缩略图卡片
//
// 与 ZK1756/BS7535 的 pb_thumb 同一套思路：把 JPEG 整图解码到内存再交给
// LVGL 做 COVER 缩放（内置解码器是分块的，无法缩放/裁切）。
// 卡片结构：图片区（带边框）+ 右下角时长 + 下方文件名。
//

#ifndef UI_PLAYLIST_THUMB_H
#define UI_PLAYLIST_THUMB_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 文件名上限：协议里 fileNameLength 是 ROE_U8，留足余量。 */
#define UI_THUMB_FILE_MAX 64

/*
 * 卡片尺寸固定，不随画布变化。
 *
 * 缩略图源图是 160x120（4:3），图片区必须等比才不裁切：
 *   图片区 204x153 = 4:3，卡片高 = 153 + 文件名行 20 = 173
 *
 * 两种画布接法用同一尺寸（960x720 的画布把筛选栏上提、分页栏下移后
 * 可用高度 552 仍然放得下 3x173 + 2 个行距），这样切换接法时缩略图不会变大变小。
 */
#define UI_THUMB_IMG_W 204
#define UI_THUMB_IMG_H 153
#define UI_THUMB_CAPTION_H 20
#define UI_THUMB_CARD_H (UI_THUMB_IMG_H + UI_THUMB_CAPTION_H)

/* 网格行间距（列间距由剩余宽度均分）。 */
#define UI_THUMB_V_GAP 6

typedef struct {
    lv_obj_t* root;     /* 卡片整体：图片区 + 文件名行 */
    lv_obj_t* card;     /* 图片区，带边框，负责裁切 */
    lv_obj_t* image;    /* 缩略图，铺满 card */
    lv_obj_t* duration; /* 叠在 card 右下角 */
    lv_obj_t* caption;  /* card 下方文件名 */

    /* 整图解码缓冲：TJPGD 解到内存后再缩放，避免分块解码无法变换。 */
    lv_image_dsc_t dsc;
    uint8_t* data;

    char file[UI_THUMB_FILE_MAX];
} ui_thumb_t;

/*
 * 布局网格容器（4 列 x 3 行）：横向铺满画布、纵向居中对齐。
 * 卡片尺寸固定（见上面的常量），行/列间距由剩余空间均分，
 * 因此两种画布接法下缩略图大小完全一致。
 * 必须在创建卡片之前调用。
 */
void ui_thumb_grid_init(lv_obj_t* container, uint32_t canvas_w, lv_coord_t page_h, lv_coord_t pager_bottom);

/* 卡片尺寸（供布局/调试查询）。 */
lv_coord_t ui_thumb_card_width(void);
lv_coord_t ui_thumb_card_height(void);

ui_thumb_t* ui_thumb_create(lv_obj_t* parent);

/*
 * 填充卡片。
 *   thumb_dir  : 缩略图目录（协议下发，不带 A: 盘符），可为 NULL
 *   media_file : 媒体文件名（用来按主文件名匹配缩略图）
 *   duration   : 时长文本，NULL 表示不显示（照片）
 */
void ui_thumb_set(ui_thumb_t* thumb, const char* thumb_dir, const char* media_file, const char* duration);

/* 释放解码缓冲与包装结构，控件树由父容器删除。 */
void ui_thumb_free(ui_thumb_t* thumb);

/* 文件名（播放/删除时用，避免从 label 文本回读被裁断）。 */
const char* ui_thumb_file(const ui_thumb_t* thumb);

#ifdef __cplusplus
}
#endif

#endif /* UI_PLAYLIST_THUMB_H */

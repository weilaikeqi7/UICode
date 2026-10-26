//
// 播放列表页 —— 控件层
//
// 替代原来的 ui_comp_btn / ui_comp_dateitem / ui_comp_listitem / ui_comp_listlabel。
// 设计原则：
//   1. 每个控件是一个具名结构体，子对象用直接指针访问，
//      不再通过 ui_comp_get_child() 的运行时事件查表。
//   2. 视觉状态（聚焦/失焦）由控件自己维护，业务层只调语义接口。
//   3. 列表行结构体保存【完整文件名】，避免用 label 文本回读导致的截断误删。
//

#ifndef UI_PLAYBACK_WIDGETS_H
#define UI_PLAYBACK_WIDGETS_H

#include "lvgl.h"
#include "ui/business/playback/model/playback_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------- 按钮 ---------------- */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * label;
    uint8_t highlighted; /* 1 = 强制青框（模式按钮激活态用） */
} pb_button_t;

pb_button_t * pb_button_create(lv_obj_t * parent, const char * text, uint16_t width, uint16_t height);

/* 强制高亮态：激活的模式按钮用。焦点态仍由控件自身维护。 */
void pb_button_set_highlighted(pb_button_t * btn, bool highlighted);

/* 只有文字，不参与焦点检测（分页页码用） */
void pb_button_set_text(pb_button_t * btn, const char * text);

/* ---------------- 数值步进 ---------------- */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * up;    /* 上箭头，调整态可见 */
    lv_obj_t * value; /* 数字 */
    lv_obj_t * down;  /* 下箭头 */
    uint8_t field;    /* pb_field_t：这个步进对应哪个过滤字段 */
} pb_spin_t;

/* field 用 pb_field_t 的整数值；事件处理器据此直接改状态，无需查下标。 */
pb_spin_t * pb_spin_create(lv_obj_t * parent, const char * value, uint16_t width, uint8_t field);

/* 调整态：显示/隐藏上下箭头，并切换 USER_1 状态 */
void pb_spin_set_editing(pb_spin_t * spin, bool editing);
bool pb_spin_is_editing(const pb_spin_t * spin);
void pb_spin_set_text(pb_spin_t * spin, const char * text);

/* ---------------- 静态文本 ---------------- */
lv_obj_t * pb_label_create(lv_obj_t * parent, const char * text, uint16_t width, bool accent);

/* ---------------- 列表行 ---------------- */
typedef struct {
    lv_obj_t * root;
    lv_obj_t * cells[4]; /* Name / Size / Duration / Time */
    char file[PB_FILE_NAME_MAX]; /* 完整文件名，删除/播放时使用 */
} pb_list_row_t;

pb_list_row_t * pb_list_row_create(lv_obj_t * parent);

/* 填充一行。file 必须是完整文件名（超过显示宽度的部分由 LVGL 自动裁剪）。 */
void pb_list_row_set(pb_list_row_t * row, const char * file, const char * size, const char * duration, const char * time);

/* ---------------- 列表表头 ---------------- */
lv_obj_t * pb_list_header_create(lv_obj_t * parent);

/* ---------------- 缩略图卡片（--playview 1 使用） ---------------- */
typedef struct {
    lv_obj_t * root;     /* 248 x 166：上卡片 + 下文字行 */
    lv_obj_t * card;     /* 248 x 140，带边框 */
    lv_obj_t * thumb;    /* 248 x 140，缩略图铺满卡片 */
    lv_obj_t * duration; /* 卡片下方右侧；照片类不显示 */
    lv_obj_t * date;     /* 卡片下方左侧 */
    char file[PB_FILE_NAME_MAX];

    /* 整图解码缓冲：TJPGD 解码到内存后再缩放，避免分块解码无法变换。 */
    lv_image_dsc_t image;
    uint8_t * image_data;
} pb_thumb_t;

pb_thumb_t * pb_thumb_create(lv_obj_t * parent);

/* 释放整图解码缓冲与包装结构，并删除控件树。 */
void pb_thumb_destroy(pb_thumb_t * thumb);

/* 仅释放解码缓冲与包装结构，不删控件树
 * （用于父容器即将被 lv_obj_del 递归删除的场景）。 */
void pb_thumb_free(pb_thumb_t * thumb);

/* 媒体类型：与 UiMediaFileInfo.type 一致。 */
#define PB_MEDIA_PHOTO 0
#define PB_MEDIA_VIDEO 1
#define PB_MEDIA_AUDIO 2

/* 设置缩略图路径（可为 NULL，表示无图）与文字。
 * media_type 为 PB_MEDIA_*；照片没有时长，此时隐藏 duration 标签。 */
void pb_thumb_set(pb_thumb_t * thumb,
                  const char * image_path,
                  const char * duration,
                  const char * date,
                  const char * file,
                  uint8_t media_type);

/* ---------------- 通用 ---------------- */
/* 让控件不可聚焦但仍可显示 */
void pb_obj_set_focusable(lv_obj_t * obj, bool focusable);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_PLAYBACK_WIDGETS_H */

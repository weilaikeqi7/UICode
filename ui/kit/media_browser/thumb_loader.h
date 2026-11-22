#ifndef UI_KIT_THUMB_LOADER_H
#define UI_KIT_THUMB_LOADER_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_THUMB_PATH_MAX    512U
#define UI_THUMB_NAME_MAX    96U
#define UI_THUMB_INDEX_LIMIT 512U

/* 每页打开一次目录构建内存索引，避免一页 12 张缩略图重复 12 次全盘枚举。 */
typedef struct {
    char   dir[UI_THUMB_PATH_MAX];
    char * names;      /* count * UI_THUMB_NAME_MAX 连续池 */
    size_t count;
    bool   truncated;  /* 目录项超过上限时标记，未命中则回落单次扫描或 .jpg */
} ui_thumb_dir_index_t;

/* 单张整图 RGB888 缩略图解码句柄（支持 COVER 等比缩放与安全释放）。 */
typedef struct {
    lv_image_dsc_t dsc;
    uint8_t *      pixels;
} ui_thumb_image_t;

/* 拼接 LVGL 缩略图目录："A:<album>/<thumb_sub>"（已带 A: 则不重复加）。 */
bool ui_thumb_build_dir(const char * album_dir,
                        const char * thumb_sub,
                        char * out_dir,
                        size_t out_size);

/* 单次扫描目录构建索引（完成后调用 ui_thumb_dir_index_free 释放）。 */
bool ui_thumb_dir_index_build(ui_thumb_dir_index_t * idx, const char * lv_dir);
void ui_thumb_dir_index_free(ui_thumb_dir_index_t * idx);

/* 在索引中按主文件名匹配真实缩略图路径，未命中回落 "<dir>/<stem>.jpg"。 */
bool ui_thumb_resolve_path(const ui_thumb_dir_index_t * idx,
                           const char * media_file,
                           char * out_path,
                           size_t out_size);

/* 用 TJPGD 整图解码至 RGB888 并绑定到 LVGL 图像控件（先解绑旧缓冲再解码）。 */
bool ui_thumb_load_to_image(lv_obj_t * img_obj, ui_thumb_image_t * slot, const char * lv_path);

/* 严格先解除 LVGL 图像源引用再释放堆内存（根治 UAF）。 */
void ui_thumb_release(lv_obj_t * img_obj, ui_thumb_image_t * slot);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_THUMB_LOADER_H */

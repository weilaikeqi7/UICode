/*
 * thumb_loader —— TJPGD 整图 RGB888 缩略图解码器（Layer 3 media_browser）。
 *
 * 职责：为回放缩略图视图提供「目录索引 + 路径解析 + JPEG 解码上屏」三件套：
 *   1) ui_thumb_build_dir 拼 LVGL 路径 "A:<相册目录>/<缩略图子目录>"；
 *   2) ui_thumb_dir_index_build 每页扫一次目录建内存索引（避免一页 12 张
 *      缩略图各扫一遍磁盘），ui_thumb_resolve_path 按主文件名（去扩展名）
 *      匹配真实缩略图文件，未命中回落 "<stem>.jpg" 猜测路径；
 *   3) ui_thumb_load_to_image 用 TJPGD 整图解码为 RGB888 堆缓冲并绑定到
 *      lv_image 控件；ui_thumb_release 先解绑图像源再释放缓冲（防 UAF）。
 *
 * 对外 API：build_dir / dir_index_build / dir_index_free / resolve_path /
 *           load_to_image / release。
 *
 * 产品层用法：products/<name>/features/playback_ctrl.c 刷新缩略图页时
 *   build_dir -> dir_index_build -> 对每个可见文件 resolve_path +
 *   load_to_image；翻页/退出前对每个槽位 release，最后 dir_index_free。
 *
 * 所有权：索引 names 池与解码 pixels 均由 lv_malloc 分配；
 *   names 归索引所有（dir_index_free 释放），pixels 归 ui_thumb_image_t 槽位
 *   所有（release 释放）。lv_image_dsc_t 内嵌在槽位里，控件只引用不拷贝，
 *   因此槽位必须比控件引用存活得久，释放前必须先解绑（release 已保证顺序）。
 *
 * 线程约束：走 lv_fs 且操作 LVGL 对象，只能在 UI 线程调用；
 * 整图解码是同步阻塞的，超大 JPEG 会卡 UI（尺寸上限 4096x4096 兜底）。
 */
#ifndef UI_KIT_THUMB_LOADER_H
#define UI_KIT_THUMB_LOADER_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_THUMB_PATH_MAX    512U  /* LVGL 缩略图完整路径缓冲上限 */
#define UI_THUMB_NAME_MAX    96U   /* 单个文件名槽宽（定长池，超长文件名跳过） */
#define UI_THUMB_INDEX_LIMIT 512U  /* 内存索引条目上限，防超大目录耗尽内存 */

/* 每页打开一次目录构建内存索引，避免一页 12 张缩略图重复 12 次全盘枚举。 */
typedef struct {
    char   dir[UI_THUMB_PATH_MAX];
    char * names;      /* count * UI_THUMB_NAME_MAX 连续池 */
    size_t count;
    bool   truncated;  /* 目录超 512 项或 lv_realloc 扩容失败时标记，未命中则回落单次扫盘或 .jpg */
} ui_thumb_dir_index_t;

/* 单张整图 RGB888 缩略图解码句柄（支持 COVER 等比缩放与安全释放）。
 * pixels 与 dsc.data 指向同一块 lv_malloc 缓冲；缩放由产品对 img 控件设 COVER 完成，
 * 本模块只负责原尺寸解码。 */
typedef struct {
    lv_image_dsc_t dsc;
    uint8_t *      pixels;
} ui_thumb_image_t;

/* 拼接 LVGL 缩略图目录："A:<album>/<thumb_sub>"（已带 A: 则不重复加）。 */
bool ui_thumb_build_dir(const char * album_dir,
                        const char * thumb_sub,
                        char * out_dir,
                        size_t out_size);

/* 单次扫描目录构建索引（完成后调用 ui_thumb_dir_index_free 释放）。
 * 内部先 memset 清零，重复调用前须先 free 防内存泄漏；目录打不开仍返回 true 且 count==0。 */
bool ui_thumb_dir_index_build(ui_thumb_dir_index_t * idx, const char * lv_dir);
void ui_thumb_dir_index_free(ui_thumb_dir_index_t * idx);

/* 在索引中按主文件名匹配真实缩略图路径，未命中回落 "<dir>/<stem>.jpg"。 */
bool ui_thumb_resolve_path(const ui_thumb_dir_index_t * idx,
                           const char * media_file,
                           char * out_path,
                           size_t out_size);

/* UI 线程同步 TJPGD 基准 JPEG 整图解码至 RGB888 并绑定到 LVGL 图像控件；
 * 内部先调 ui_thumb_release 解绑并释放旧缓冲，首次调用前 slot 须零初始化。 */
bool ui_thumb_load_to_image(lv_obj_t * img_obj, ui_thumb_image_t * slot, const char * lv_path);

/* 严格先解除 LVGL 图像源引用再释放堆内存（根治 UAF）。 */
void ui_thumb_release(lv_obj_t * img_obj, ui_thumb_image_t * slot);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_THUMB_LOADER_H */

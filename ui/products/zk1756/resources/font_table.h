/*
 * zk1756 字体资源表接口：声明本产品全部字号槽位（zk_fonts_t）。
 * zk1756 是 1024x768 基准版式，槽位名中的数字即实际加载像素字号；
 * 镜像产品 bs7535(1280x1024) 沿用同一套槽位名但按 1.25x 放大加载，
 * 槽位名不改，以维持两产品视图代码镜像一致。
 */
#ifndef ZK1756_FONT_TABLE_H
#define ZK1756_FONT_TABLE_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_font_t * italic_24;
    lv_font_t * italic_32;
    lv_font_t * medium_15;
    lv_font_t * medium_18;
    lv_font_t * regular_13;
    lv_font_t * regular_15;
    lv_font_t * regular_18;
    lv_font_t * regular_20;
    lv_font_t * regular_24;
    lv_font_t * semibold_12;
    lv_font_t * semibold_18;
    lv_font_t * semibold_24;
} zk_fonts_t;

/*
 * 调用顺序与线程契约：
 * - zk_fonts_init() 须早于视图初始化（zk_views_init），zk_fonts_deinit() 须晚于视图释放（zk_views_deinit）；
 * - 全部接口仅限 UI 线程调用；缺字或 TTF 加载失败时由 font_loader 自动降级为 LV_FONT_DEFAULT。
 */
void zk_fonts_init(const char * fonts_path);
void zk_fonts_deinit(void);
const zk_fonts_t * zk_fonts(void);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_FONT_TABLE_H */

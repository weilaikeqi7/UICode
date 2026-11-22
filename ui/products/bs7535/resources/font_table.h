/*
 * bs7535 字体资源表接口：声明本产品全部字号槽位（bs_fonts_t）。
 * 注意：槽位名中的数字沿用基准产品 zk1756(1024x768) 的标称字号；
 * bs7535 为 1280x1024 的 1.25x 版式，实际加载像素在 font_table.c 的
 * 规格表中放大，槽位名不改，以维持两产品视图代码镜像一致。
 */
#ifndef BS7535_FONT_TABLE_H
#define BS7535_FONT_TABLE_H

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
} bs_fonts_t;

/*
 * 调用顺序与线程契约：
 * - bs_fonts_init() 须早于视图初始化（bs_views_init），bs_fonts_deinit() 须晚于视图释放（bs_views_deinit）；
 * - 全部接口仅限 UI 线程调用；缺字或 TTF 加载失败时由 font_loader 自动降级为 LV_FONT_DEFAULT。
 */
void bs_fonts_init(const char * fonts_path);
void bs_fonts_deinit(void);
const bs_fonts_t * bs_fonts(void);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_FONT_TABLE_H */

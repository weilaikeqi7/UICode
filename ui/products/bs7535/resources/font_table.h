/*
 * bs7535 字体资源表接口：声明本产品全部字号槽位（bs_fonts_t）。
 * 槽位名中的数字即 bs7535(1280x1024) 在 font_table.c 中实际加载的像素字号。
 */
#ifndef BS7535_FONT_TABLE_H
#define BS7535_FONT_TABLE_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_font_t * italic_30;
    lv_font_t * italic_40;
    lv_font_t * medium_19;
    lv_font_t * medium_22;
    lv_font_t * regular_16;
    lv_font_t * regular_19;
    lv_font_t * regular_22;
    lv_font_t * regular_25;
    lv_font_t * regular_30;
    lv_font_t * semibold_15;
    lv_font_t * semibold_22;
    lv_font_t * semibold_30;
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

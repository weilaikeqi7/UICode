/*
 * font_table.h —— rg26c 字体表单例
 *
 * 产品用到的全部字体指针集中于此（Inter 数字/拉丁 + MiSans 中文），
 * 视图经 rg_fonts() 取用，不直接引用 lv_font 全局变量。
 * 加载/回退链/释放由 ui/kit/font_loader 统一完成（见 font_table.c）。
 */
#ifndef RG26C_FONT_TABLE_H
#define RG26C_FONT_TABLE_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_font_t * inter_regular_13;
    lv_font_t * inter_regular_14;
    lv_font_t * inter_regular_16;
    lv_font_t * inter_regular_20;
    lv_font_t * inter_medium_12;
    lv_font_t * inter_medium_18;
    lv_font_t * inter_medium_24;
    lv_font_t * misans_regular_14;
    lv_font_t * misans_regular_16;
    lv_font_t * misans_medium_12;
    lv_font_t * misans_medium_14;
    lv_font_t * misans_medium_16;
    lv_font_t * misans_semibold_16;
} rg_fonts_t;

/* 从 fonts_path 目录按规格表加载 TTF（freetype），填充单例 */
void rg_fonts_init(const char * fonts_path);
void rg_fonts_deinit(void);
/* 取字体表单例；init 前各指针为 NULL，视图须先 init 再建 */
const rg_fonts_t * rg_fonts(void);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_FONT_TABLE_H */

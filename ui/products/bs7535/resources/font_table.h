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

void bs_fonts_init(const char * fonts_path);
void bs_fonts_deinit(void);
const bs_fonts_t * bs_fonts(void);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_FONT_TABLE_H */

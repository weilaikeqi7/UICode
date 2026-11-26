/*
 * font_table.h —— BS7535 纯 MiSans 三字重语义字号槽位声明。
 */
#ifndef BS7535_FONT_TABLE_H
#define BS7535_FONT_TABLE_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_font_t * reg_14;
    lv_font_t * reg_16;
    lv_font_t * reg_18;
    lv_font_t * reg_20;
    lv_font_t * reg_24;

    lv_font_t * med_16;
    lv_font_t * med_18;
    lv_font_t * med_20;
    lv_font_t * med_22;
    lv_font_t * med_24;

    lv_font_t * semi_18;
    lv_font_t * semi_20;
    lv_font_t * semi_24;
    lv_font_t * semi_28;
    lv_font_t * semi_32;
} bs_fonts_t;

void bs_fonts_init(const char * fonts_path);
void bs_fonts_deinit(void);
const bs_fonts_t * bs_fonts(void);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_FONT_TABLE_H */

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

void rg_fonts_init(const char * fonts_path);
void rg_fonts_deinit(void);
const rg_fonts_t * rg_fonts(void);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_FONT_TABLE_H */

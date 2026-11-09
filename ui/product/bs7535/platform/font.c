//
// Created by jinxing on 2026/1/14.
//

#include "font.h"

#include "lvgl/lvgl.h"

#include <stdio.h>

lv_font_t * ui_font_WebnarItalic24;
lv_font_t * ui_font_WebnarItalic32;
lv_font_t * ui_font_WebnarMedium15;
lv_font_t * ui_font_WebnarMedium18;
lv_font_t * ui_font_WebnarRegular13;
lv_font_t * ui_font_WebnarRegular15;
lv_font_t * ui_font_WebnarRegular18;
lv_font_t * ui_font_WebnarRegular20;
lv_font_t * ui_font_WebnarRegular24;
lv_font_t * ui_font_WebnarSemiBold12;
lv_font_t * ui_font_WebnarSemiBold18;
lv_font_t * ui_font_WebnarSemiBold24;

static int g_fonts_initialized;

static lv_font_t * load_font(const char * path, const char * file_name, uint16_t size)
{
    char font_path[1024];

    if(path == NULL || file_name == NULL) {
        LV_LOG_WARN("[FONT][DROP] invalid font path");
        return NULL;
    }

    int written = snprintf(font_path, sizeof(font_path), "%s%s", path, file_name);
    if(written < 0 || (size_t)written >= sizeof(font_path)) {
        LV_LOG_ERROR("[FONT][DROP] font path is too long: %s%s", path, file_name);
        return NULL;
    }

    lv_font_t * font = lv_freetype_font_create(font_path,
                                                LV_FREETYPE_FONT_RENDER_MODE_BITMAP,
                                                size,
                                                LV_FREETYPE_FONT_STYLE_NORMAL);
    if(font == NULL) {
        LV_LOG_WARN("[FONT][DROP] failed to load: %s", font_path);
    }
    return font;
}

static lv_font_t * create_font(const char * path, const char * file_name, uint16_t size)
{
    lv_font_t * primary = load_font(path, file_name, size);
    lv_font_t * fallback = load_font(path, "MiSans-Regular.ttf", size);
    if(primary != NULL) {
        primary->fallback = fallback;
        return primary;
    }
    if(fallback != NULL) return fallback;
    return (lv_font_t *)LV_FONT_DEFAULT;
}

void ui_font_init(void)
{
    if(g_fonts_initialized) return;

    /*
     * 字号 = ZK1756 原字号 × 1.25（方形点距，屏体尺寸相同）。
     * FreeType 是点阵渲染，只能取整；下方注释是 1.25 倍的精确值。
     */
    const char * path = app_args.fonts_path;
    ui_font_WebnarItalic24 = create_font(path, "Webnar-Italic.ttf", 30);    /* 24 -> 30.00 */
    ui_font_WebnarItalic32 = create_font(path, "Webnar-Italic.ttf", 40);    /* 32 -> 40.00 */
    ui_font_WebnarMedium15 = create_font(path, "Webnar-Medium.ttf", 19);    /* 15 -> 18.75 */
    ui_font_WebnarMedium18 = create_font(path, "Webnar-Medium.ttf", 22);    /* 18 -> 22.50 */
    ui_font_WebnarRegular13 = create_font(path, "Webnar-Regular.ttf", 16);  /* 13 -> 16.25 */
    ui_font_WebnarRegular15 = create_font(path, "Webnar-Regular.ttf", 19);  /* 15 -> 18.75 */
    ui_font_WebnarRegular18 = create_font(path, "Webnar-Regular.ttf", 22);  /* 18 -> 22.50 */
    ui_font_WebnarRegular20 = create_font(path, "Webnar-Regular.ttf", 25);  /* 20 -> 25.00 */
    ui_font_WebnarRegular24 = create_font(path, "Webnar-Regular.ttf", 30);  /* 24 -> 30.00 */
    ui_font_WebnarSemiBold12 = create_font(path, "Webnar-SemiBold.ttf", 15);/* 12 -> 15.00 */
    ui_font_WebnarSemiBold18 = create_font(path, "Webnar-SemiBold.ttf", 22);/* 18 -> 22.50 */
    ui_font_WebnarSemiBold24 = create_font(path, "Webnar-SemiBold.ttf", 30);/* 24 -> 30.00 */
    g_fonts_initialized = 1;
}

void ui_font_deinit(void)
{
#define DELETE_FONT(font) \
    do { \
        lv_font_t * current = (font); \
        while(current != NULL && current != LV_FONT_DEFAULT) { \
            lv_font_t * fallback = (lv_font_t *)current->fallback; \
            current->fallback = NULL; \
            lv_freetype_font_delete(current); \
            current = fallback; \
        } \
        (font) = NULL; \
    } while(0)

    DELETE_FONT(ui_font_WebnarItalic24);
    DELETE_FONT(ui_font_WebnarItalic32);
    DELETE_FONT(ui_font_WebnarMedium15);
    DELETE_FONT(ui_font_WebnarMedium18);
    DELETE_FONT(ui_font_WebnarRegular13);
    DELETE_FONT(ui_font_WebnarRegular15);
    DELETE_FONT(ui_font_WebnarRegular18);
    DELETE_FONT(ui_font_WebnarRegular20);
    DELETE_FONT(ui_font_WebnarRegular24);
    DELETE_FONT(ui_font_WebnarSemiBold12);
    DELETE_FONT(ui_font_WebnarSemiBold18);
    DELETE_FONT(ui_font_WebnarSemiBold24);

#undef DELETE_FONT
    g_fonts_initialized = 0;
}

//
// Created by 19108 on 25-7-23.
//

#include <stdio.h>
#include "lvgl/lvgl.h"
#include "platform/font.h"

char* FONTS_PATH = "A:./assets/fonts/";

lv_font_t* ui_font_interregularttf13;
lv_font_t* ui_font_InterRegularttf14;
lv_font_t* ui_font_InterRegularttf16;
lv_font_t* ui_font_InterRegularttf20;
lv_font_t* ui_font_InterMediumttf12;
lv_font_t* ui_font_InterMediumttf18;
lv_font_t* ui_font_InterMediumttf24;
lv_font_t* ui_font_MiSansRegularttf14;
lv_font_t* ui_font_MiSansRegularttf16;
lv_font_t* ui_font_MiSansMediumttf12;
lv_font_t* ui_font_MiSansMediumttf14;
lv_font_t* ui_font_MiSansMediumttf16;
lv_font_t* ui_font_MiSansSemiboldttf16;
lv_font_t* ui_font_MiSansArabicRegularttf14;
lv_font_t* ui_font_MiSansArabicRegularttf16;
lv_font_t* ui_font_MiSansArabicMediumttf12;
lv_font_t* ui_font_MiSansArabicMediumttf14;
lv_font_t* ui_font_MiSansArabicMediumttf16;
lv_font_t* ui_font_MiSansArabicSemiboldttf16;

void
ui_fonts_init(void) {
    char fonts_buff[256] = {0};
    // Initialize the fonts used in the UI
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "Inter-Regular.ttf");
    ui_font_interregularttf13 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 13, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "Inter-Regular.ttf");
    ui_font_InterRegularttf14 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "Inter-Regular.ttf");
    ui_font_InterRegularttf16 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "Inter-Regular.ttf");
    ui_font_InterRegularttf20 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 20, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "Inter-Medium.ttf");
    ui_font_InterMediumttf12 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 12, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "Inter-Medium.ttf");
    ui_font_InterMediumttf18 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 18, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "Inter-Medium.ttf");
    ui_font_InterMediumttf24 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 24, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSans-Regular.ttf");
    ui_font_MiSansRegularttf14 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSans-Regular.ttf");
    ui_font_MiSansRegularttf16 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSans-Medium.ttf");
    ui_font_MiSansMediumttf12 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 12, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSans-Medium.ttf");
    ui_font_MiSansMediumttf14 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSans-Medium.ttf");
    ui_font_MiSansMediumttf16 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSans-Semibold.ttf");
    ui_font_MiSansSemiboldttf16 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSansArabic-Regular.ttf");
    ui_font_MiSansArabicRegularttf14 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSansArabic-Regular.ttf");
    ui_font_MiSansArabicRegularttf16 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSansArabic-Medium.ttf");
    ui_font_MiSansArabicMediumttf12 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 12, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSansArabic-Medium.ttf");
    ui_font_MiSansArabicMediumttf14 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 14, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSansArabic-Medium.ttf");
    ui_font_MiSansArabicMediumttf16 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
    sprintf(fonts_buff, "%s%s", FONTS_PATH, "MiSansArabic-Semibold.ttf");
    ui_font_MiSansArabicSemiboldttf16 =
        lv_freetype_font_create(fonts_buff, LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 16, LV_FREETYPE_FONT_STYLE_NORMAL);
}

void
ui_fonts_deinit(void) {
    // Deinitialize the fonts used in the UI
    lv_freetype_font_delete(ui_font_interregularttf13);
    lv_freetype_font_delete(ui_font_InterRegularttf14);
    lv_freetype_font_delete(ui_font_InterRegularttf16);
    lv_freetype_font_delete(ui_font_InterRegularttf20);
    lv_freetype_font_delete(ui_font_MiSansMediumttf12);
    lv_freetype_font_delete(ui_font_InterMediumttf18);
    lv_freetype_font_delete(ui_font_InterMediumttf24);
    lv_freetype_font_delete(ui_font_MiSansRegularttf14);
    lv_freetype_font_delete(ui_font_MiSansRegularttf16);
    lv_freetype_font_delete(ui_font_MiSansMediumttf14);
    lv_freetype_font_delete(ui_font_MiSansMediumttf16);
    lv_freetype_font_delete(ui_font_MiSansSemiboldttf16);
    lv_freetype_font_delete(ui_font_MiSansArabicRegularttf14);
    lv_freetype_font_delete(ui_font_MiSansArabicRegularttf16);
    lv_freetype_font_delete(ui_font_MiSansArabicMediumttf12);
    lv_freetype_font_delete(ui_font_MiSansArabicMediumttf14);
    lv_freetype_font_delete(ui_font_MiSansArabicMediumttf16);
    lv_freetype_font_delete(ui_font_MiSansArabicSemiboldttf16);
}
/* Called by ui_app.c ui_fonts_init(); the path comes from --fontpath
 * (A: prefix already applied) and falls back to the built-in default. */
void
ui_fonts_set_path(const char* path) {
    static char s_fonts_path[512];
    if (path == NULL) {
        return;
    }
    snprintf(s_fonts_path, sizeof(s_fonts_path), "%s", path);
    FONTS_PATH = s_fonts_path;
}
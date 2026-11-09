#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
#define CHECK(condition) do { checks++; if(!(condition)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); exit(1); } } while(0)

#ifdef PRODUCT_FONT_REAL_BACKEND
#include "lvgl/lvgl.h"
#else
typedef struct test_font lv_font_t;
typedef struct { bool is_placeholder; uint32_t glyph; } lv_font_glyph_dsc_t;
struct test_font {
    const struct test_font * fallback;
    void * user_data;
    bool (*get_glyph_dsc)(const lv_font_t *, lv_font_glyph_dsc_t *, uint32_t, uint32_t);
    char path[1024];
    uint16_t size;
};

static lv_font_t builtin_font;
#define LV_FONT_DEFAULT (&builtin_font)
#define LV_FREETYPE_FONT_RENDER_MODE_BITMAP 0
#define LV_FREETYPE_FONT_STYLE_NORMAL 0
#define LV_LOG_WARN(...) ((void)0)
#define LV_LOG_ERROR(...) ((void)0)
static lv_font_t * allocations[48];
static unsigned live_fonts;
static unsigned calls;
static unsigned failed_call;
static bool missing_primary;
static bool missing_fallback;

static bool mock_get_glyph_dsc(const lv_font_t * font, lv_font_glyph_dsc_t * descriptor,
                               uint32_t letter, uint32_t letter_next)
{
    (void)font;
    (void)letter_next;
    descriptor->is_placeholder = false;
    descriptor->glyph = letter;
    return true;
}

static lv_font_t * lv_freetype_font_create(const char * path, int mode, uint16_t size, int style)
{
    CHECK(mode == 0 && style == 0);
    calls++;
    bool fallback = strstr(path, "MiSans-Regular.ttf") != NULL;
    if(calls == failed_call || (fallback ? missing_fallback : missing_primary)) return NULL;
    lv_font_t * font = calloc(1, sizeof(*font));
    CHECK(font != NULL);
    snprintf(font->path, sizeof(font->path), "%s", path);
    font->size = size;
    font->get_glyph_dsc = mock_get_glyph_dsc;
    for(unsigned index = 0; index < 48; index++) {
        if(allocations[index] == NULL) {
            allocations[index] = font;
            live_fonts++;
            return font;
        }
    }
    CHECK(false);
    return NULL;
}

static void lv_freetype_font_delete(lv_font_t * font)
{
    if(font == NULL) return;
    CHECK(font != LV_FONT_DEFAULT);
    CHECK(font->user_data == NULL && font->get_glyph_dsc == mock_get_glyph_dsc);
    CHECK(font->fallback == NULL);
    for(unsigned index = 0; index < 48; index++) {
        if(allocations[index] == font) {
            allocations[index] = NULL;
            live_fonts--;
            free(font);
            return;
        }
    }
    CHECK(false);
}
#endif

static struct {
    const char * fonts_path;
} app_args;

#include "product_font_source.h"

static lv_font_t ** font_globals[] = {
    &ui_font_WebnarItalic24, &ui_font_WebnarItalic32, &ui_font_WebnarMedium15,
    &ui_font_WebnarMedium18, &ui_font_WebnarRegular13, &ui_font_WebnarRegular15,
    &ui_font_WebnarRegular18, &ui_font_WebnarRegular20, &ui_font_WebnarRegular24,
    &ui_font_WebnarSemiBold12, &ui_font_WebnarSemiBold18, &ui_font_WebnarSemiBold24,
};

#ifdef PRODUCT_BS7535
static const uint16_t expected_sizes[] = {30, 40, 19, 22, 16, 19, 22, 25, 30, 15, 22, 30};
#else
static const uint16_t expected_sizes[] = {24, 32, 15, 18, 13, 15, 18, 20, 24, 12, 18, 24};
#endif

static void cleanup(void)
{
    ui_font_deinit();
    ui_font_deinit();
    for(unsigned index = 0; index < 12; index++) CHECK(*font_globals[index] == NULL);
#ifndef PRODUCT_FONT_REAL_BACKEND
    CHECK(live_fonts == 0);
    calls = 0;
    failed_call = 0;
    missing_primary = false;
    missing_fallback = false;
#endif
}

int main(int argument_count, char ** arguments)
{
    CHECK(argument_count == 2);
    app_args.fonts_path = arguments[1];
#ifdef PRODUCT_FONT_REAL_BACKEND
    static const char * names[] = {
        "Webnar-Italic.ttf", "Webnar-Italic.ttf", "Webnar-Medium.ttf", "Webnar-Medium.ttf",
        "Webnar-Regular.ttf", "Webnar-Regular.ttf", "Webnar-Regular.ttf", "Webnar-Regular.ttf",
        "Webnar-Regular.ttf", "Webnar-SemiBold.ttf", "Webnar-SemiBold.ttf", "Webnar-SemiBold.ttf",
    };
    lv_init();
#endif
    cleanup();
    for(unsigned cycle = 0; cycle < 3; cycle++) {
        ui_font_init();
        ui_font_init();
        for(unsigned index = 0; index < 12; index++) {
            lv_font_t * primary = *font_globals[index];
            CHECK(primary != NULL && primary != LV_FONT_DEFAULT);
            CHECK(primary->fallback != NULL);
            CHECK(primary->fallback->fallback == NULL);
#ifdef PRODUCT_FONT_REAL_BACKEND
            lv_font_glyph_dsc_t chinese;
            lv_font_glyph_dsc_t latin;
            CHECK(lv_font_get_glyph_dsc(primary, &chinese, 0x4E2D, 0));
            CHECK(!chinese.is_placeholder && chinese.resolved_font == primary->fallback);
            CHECK(lv_font_get_glyph_dsc(primary, &latin, 'A', 0));
            CHECK(!latin.is_placeholder && latin.resolved_font == primary);
            char reference_path[1024];
            snprintf(reference_path, sizeof(reference_path), "%s%s", arguments[1], names[index]);
            lv_font_t * reference = lv_freetype_font_create(reference_path,
                LV_FREETYPE_FONT_RENDER_MODE_BITMAP, expected_sizes[index], LV_FREETYPE_FONT_STYLE_NORMAL);
            CHECK(reference != NULL);
            lv_font_glyph_dsc_t original_latin;
            CHECK(lv_font_get_glyph_dsc(reference, &original_latin, 'A', 0));
            CHECK(original_latin.adv_w == latin.adv_w && original_latin.box_w == latin.box_w &&
                  original_latin.box_h == latin.box_h);
            CHECK(lv_font_get_line_height(reference) == lv_font_get_line_height(primary));
            lv_freetype_font_delete(reference);
#else
            CHECK(strstr(primary->path, "Webnar-") != NULL);
            CHECK(primary->size == expected_sizes[index]);
            CHECK(strstr(primary->fallback->path, "MiSans-Regular.ttf") != NULL);
            CHECK(primary->fallback->size == expected_sizes[index]);
#endif
        }
#ifndef PRODUCT_FONT_REAL_BACKEND
        CHECK(live_fonts == 24 && calls == 24);
#endif
        cleanup();
    }
#ifndef PRODUCT_FONT_REAL_BACKEND
    for(unsigned fault = 0; fault < 4; fault++) {
        missing_primary = (fault & 1) != 0;
        missing_fallback = (fault & 2) != 0;
        ui_font_init();
        for(unsigned index = 0; index < 12; index++) {
            lv_font_t * font = *font_globals[index];
            CHECK(font != NULL);
            if(fault == 3) CHECK(font == LV_FONT_DEFAULT);
            else {
                const char * expected[] = {"Webnar-", "MiSans-Regular.ttf"};
                for(unsigned family = 0; family < 2; family++) {
                    if(fault & (1U << family)) continue;
                    CHECK(font != NULL);
                    CHECK(font->size == expected_sizes[index]);
                    CHECK(strstr(font->path, expected[family]) != NULL);
                    font = (lv_font_t *)font->fallback;
                }
                CHECK(font == NULL);
            }
        }
        cleanup();
    }
    for(unsigned fault = 1; fault <= 24; fault++) {
        failed_call = fault;
        ui_font_init();
        for(unsigned index = 0; index < 12; index++) CHECK(*font_globals[index] != NULL);
        cleanup();
    }
    app_args.fonts_path = NULL;
    ui_font_init();
    for(unsigned index = 0; index < 12; index++) CHECK(*font_globals[index] == LV_FONT_DEFAULT);
    cleanup();
    char long_path[1100];
    memset(long_path, 'x', sizeof(long_path) - 1);
    long_path[sizeof(long_path) - 1] = '\0';
    app_args.fonts_path = long_path;
    ui_font_init();
    for(unsigned index = 0; index < 12; index++) CHECK(*font_globals[index] == LV_FONT_DEFAULT);
    cleanup();
#else
    lv_deinit();
#endif
    printf("%u font checks passed\n", checks);
    return 0;
}

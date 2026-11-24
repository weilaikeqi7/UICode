/*
 * bs7535 字体规格表：交公共 ui/kit/font_loader 表驱动加载。
 * 每行 = {目标槽位, 主 TTF, fallback1, fallback2, 像素字号}。
 * 槽位名中的数字即 bs7535(1280x1024) 实际加载的像素字号（15/16/19/22/25/30/40）。
 * 西文主字体 Webnar 缺中文字形时沿 fallback 链回退 MiSans，保证多语言覆盖。
 */
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/kit/font_loader.h"

static bs_fonts_t s_fonts;

static const ui_font_spec_t s_font_specs[] = {
    {&s_fonts.italic_30,   "Webnar-Italic.ttf",   "MiSans-Regular.ttf", NULL, 30},
    {&s_fonts.italic_40,   "Webnar-Italic.ttf",   "MiSans-Regular.ttf", NULL, 40},
    {&s_fonts.medium_19,   "Webnar-Medium.ttf",   "MiSans-Regular.ttf", NULL, 19},
    {&s_fonts.medium_22,   "Webnar-Medium.ttf",   "MiSans-Regular.ttf", NULL, 22},
    {&s_fonts.regular_16,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 16},
    {&s_fonts.regular_19,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 19},
    {&s_fonts.regular_22,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 22},
    {&s_fonts.regular_25,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 25},
    {&s_fonts.regular_30,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 30},
    {&s_fonts.semibold_15, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 15},
    {&s_fonts.semibold_22, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 22},
    {&s_fonts.semibold_30, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 30},
};

void bs_fonts_init(const char * fonts_path)
{
    ui_font_loader_init(fonts_path, s_font_specs, sizeof(s_font_specs) / sizeof(s_font_specs[0]));
}

void bs_fonts_deinit(void)
{
    ui_font_loader_deinit(s_font_specs, sizeof(s_font_specs) / sizeof(s_font_specs[0]));
}

const bs_fonts_t * bs_fonts(void)
{
    return &s_fonts;
}

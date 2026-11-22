/*
 * bs7535 字体规格表：交公共 ui/kit/font_loader 表驱动加载。
 * 每行 = {目标槽位, 主 TTF, fallback1, fallback2, 像素字号}。
 * 关键点：槽位名沿用基准字号（如 regular_13），但 bs7535 是 1.25x 缩放
 * 版式，实际像素按 1.25 倍取整共 7 档（12->15、13->16、15->19、18->22、
 * 20->25、24->30、32->40；其中 18×1.25=22.5 向下取 22），与 zk1756 的
 * 同名表仅字号列不同。西文主字体 Webnar 缺中文字形时沿
 * fallback 链回退 MiSans，保证多语言覆盖。
 */
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/kit/font_loader.h"

static bs_fonts_t s_fonts;

static const ui_font_spec_t s_font_specs[] = {
    {&s_fonts.italic_24,   "Webnar-Italic.ttf",   "MiSans-Regular.ttf", NULL, 30},
    {&s_fonts.italic_32,   "Webnar-Italic.ttf",   "MiSans-Regular.ttf", NULL, 40},
    {&s_fonts.medium_15,   "Webnar-Medium.ttf",   "MiSans-Regular.ttf", NULL, 19},
    {&s_fonts.medium_18,   "Webnar-Medium.ttf",   "MiSans-Regular.ttf", NULL, 22},
    {&s_fonts.regular_13,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 16},
    {&s_fonts.regular_15,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 19},
    {&s_fonts.regular_18,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 22},
    {&s_fonts.regular_20,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 25},
    {&s_fonts.regular_24,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 30},
    {&s_fonts.semibold_12, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 15},
    {&s_fonts.semibold_18, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 22},
    {&s_fonts.semibold_24, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 30},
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

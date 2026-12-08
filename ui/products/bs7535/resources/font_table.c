/*
 * font_table.c —— BS7535 纯 MiSans 字体表（Regular / Medium / Semibold 三字重）。
 */
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/kit/font_loader.h"

static bs_fonts_t s_fonts;

static const ui_font_spec_t s_font_specs[] = {
    {&s_fonts.reg_14,  "MiSans-Regular.ttf",  NULL, NULL, 14},
    {&s_fonts.reg_16,  "MiSans-Regular.ttf",  NULL, NULL, 16},
    {&s_fonts.reg_18,  "MiSans-Regular.ttf",  NULL, NULL, 18},
    {&s_fonts.reg_20,  "MiSans-Regular.ttf",  NULL, NULL, 20},
    {&s_fonts.reg_24,  "MiSans-Regular.ttf",  NULL, NULL, 24},

    {&s_fonts.med_16,  "MiSans-Medium.ttf",   "MiSans-Regular.ttf", NULL, 16},
    {&s_fonts.med_18,  "MiSans-Medium.ttf",   "MiSans-Regular.ttf", NULL, 18},
    {&s_fonts.med_20,  "MiSans-Medium.ttf",   "MiSans-Regular.ttf", NULL, 20},
    {&s_fonts.med_22,  "MiSans-Medium.ttf",   "MiSans-Regular.ttf", NULL, 22},
    {&s_fonts.med_24,  "MiSans-Medium.ttf",   "MiSans-Regular.ttf", NULL, 24},

    {&s_fonts.semi_18, "MiSans-Semibold.ttf", "MiSans-Regular.ttf", NULL, 18},
    {&s_fonts.semi_20, "MiSans-Semibold.ttf", "MiSans-Regular.ttf", NULL, 20},
    {&s_fonts.semi_24, "MiSans-Semibold.ttf", "MiSans-Regular.ttf", NULL, 24},
    {&s_fonts.semi_28, "MiSans-Semibold.ttf", "MiSans-Regular.ttf", NULL, 28},
    {&s_fonts.semi_32, "MiSans-Semibold.ttf", "MiSans-Regular.ttf", NULL, 32},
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

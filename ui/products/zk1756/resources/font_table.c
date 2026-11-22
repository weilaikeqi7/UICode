#include "ui/products/zk1756/resources/font_table.h"
#include "ui/kit/font_loader.h"

static zk_fonts_t s_fonts;

static const ui_font_spec_t s_font_specs[] = {
    {&s_fonts.italic_24,   "Webnar-Italic.ttf",   "MiSans-Regular.ttf", NULL, 24},
    {&s_fonts.italic_32,   "Webnar-Italic.ttf",   "MiSans-Regular.ttf", NULL, 32},
    {&s_fonts.medium_15,   "Webnar-Medium.ttf",   "MiSans-Regular.ttf", NULL, 15},
    {&s_fonts.medium_18,   "Webnar-Medium.ttf",   "MiSans-Regular.ttf", NULL, 18},
    {&s_fonts.regular_13,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 13},
    {&s_fonts.regular_15,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 15},
    {&s_fonts.regular_18,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 18},
    {&s_fonts.regular_20,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 20},
    {&s_fonts.regular_24,  "Webnar-Regular.ttf",  "MiSans-Regular.ttf", NULL, 24},
    {&s_fonts.semibold_12, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 12},
    {&s_fonts.semibold_18, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 18},
    {&s_fonts.semibold_24, "Webnar-SemiBold.ttf", "MiSans-Regular.ttf", NULL, 24},
};

void zk_fonts_init(const char * fonts_path)
{
    ui_font_loader_init(fonts_path, s_font_specs, sizeof(s_font_specs) / sizeof(s_font_specs[0]));
}

void zk_fonts_deinit(void)
{
    ui_font_loader_deinit(s_font_specs, sizeof(s_font_specs) / sizeof(s_font_specs[0]));
}

const zk_fonts_t * zk_fonts(void)
{
    return &s_fonts;
}

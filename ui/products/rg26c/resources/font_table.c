/*
 * font_table.c —— 字体规格表与加载入口（实现见 ui/kit/font_loader）
 *
 * 每行规格 = {输出指针槽, 主 TTF, 回退 1, 回退 2, 像素字号}；
 * 同一 TTF 不同字号是独立 lv_font_t 实例（freetype 按 size 建实例）。
 */
#include "ui/products/rg26c/resources/font_table.h"
#include "ui/kit/font_loader.h"

static rg_fonts_t s_fonts;

/*
 * RG26C 字体表：
 *   - Inter 系列挂载 MiSans -> MiSansArabic 二级回退链
 *   - MiSans 系列挂载 MiSansArabic 回退链
 * 业务层无需任何 locale == "ar" 手写字体分支即可自动渲染中/英/俄/阿四语字符，
 * 且 ui_font_loader_deinit 统一释放全部主字体与回退字体（修复原 InterMediumttf12 泄漏）。
 */
static const ui_font_spec_t s_font_specs[] = {
    {&s_fonts.inter_regular_13,  "Inter-Regular.ttf",   "MiSans-Regular.ttf",        "MiSansArabic-Regular.ttf", 13},
    {&s_fonts.inter_regular_14,  "Inter-Regular.ttf",   "MiSans-Regular.ttf",        "MiSansArabic-Regular.ttf", 14},
    {&s_fonts.inter_regular_16,  "Inter-Regular.ttf",   "MiSans-Regular.ttf",        "MiSansArabic-Regular.ttf", 16},
    {&s_fonts.inter_regular_20,  "Inter-Regular.ttf",   "MiSans-Regular.ttf",        "MiSansArabic-Regular.ttf", 20},
    {&s_fonts.inter_medium_12,   "Inter-Medium.ttf",    "MiSans-Medium.ttf",         "MiSansArabic-Medium.ttf",  12},
    {&s_fonts.inter_medium_18,   "Inter-Medium.ttf",    "MiSans-Medium.ttf",         "MiSansArabic-Medium.ttf",  18},
    {&s_fonts.inter_medium_24,   "Inter-Medium.ttf",    "MiSans-Medium.ttf",         "MiSansArabic-Medium.ttf",  24},
    {&s_fonts.misans_regular_14, "MiSans-Regular.ttf",  "MiSansArabic-Regular.ttf",  NULL,                       14},
    {&s_fonts.misans_regular_16, "MiSans-Regular.ttf",  "MiSansArabic-Regular.ttf",  NULL,                       16},
    {&s_fonts.misans_medium_12,  "MiSans-Medium.ttf",   "MiSansArabic-Medium.ttf",   NULL,                       12},
    {&s_fonts.misans_medium_14,  "MiSans-Medium.ttf",   "MiSansArabic-Medium.ttf",   NULL,                       14},
    {&s_fonts.misans_medium_16,  "MiSans-Medium.ttf",   "MiSansArabic-Medium.ttf",   NULL,                       16},
    {&s_fonts.misans_semibold_16,"MiSans-Semibold.ttf", "MiSansArabic-Semibold.ttf", NULL,                       16},
};

void rg_fonts_init(const char * fonts_path)
{
    ui_font_loader_init(fonts_path, s_font_specs, sizeof(s_font_specs) / sizeof(s_font_specs[0]));
}

void rg_fonts_deinit(void)
{
    ui_font_loader_deinit(s_font_specs, sizeof(s_font_specs) / sizeof(s_font_specs[0]));
}

const rg_fonts_t * rg_fonts(void)
{
    return &s_fonts;
}

#ifndef UI_KIT_FONT_LOADER_H
#define UI_KIT_FONT_LOADER_H

#include "lvgl/lvgl.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 声明式字体规格：支持主字体 + 最多两级 fallback 链（如 Inter -> MiSans -> MiSansArabic）。 */
typedef struct {
    lv_font_t ** target;
    const char * primary_file;
    const char * fallback_1;
    const char * fallback_2;
    uint16_t     size;
} ui_font_spec_t;

/* 幂等初始化字体表；若任意主/备字体缺失，自动降级至 LV_FONT_DEFAULT，保证绝不返回 NULL。 */
void ui_font_loader_init(const char * dir_path, const ui_font_spec_t * specs, size_t count);

/* 安全链式释放全部 FreeType 字体对象（永不释放 LV_FONT_DEFAULT），并将指针置 NULL。 */
void ui_font_loader_deinit(const ui_font_spec_t * specs, size_t count);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_FONT_LOADER_H */

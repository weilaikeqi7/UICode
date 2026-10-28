//
// Created by 19108 on 25-7-23.
//
// 迁入说明：原文件 ui/fonts/fonts.h 里 #include "ui/ui.h" 会造成 ui.h ↔ font.h
// 循环包含；这里改成自包含（只依赖 lvgl），字体句柄的 extern 声明仍留在 ui.h。
//

#ifndef RG26C_PLATFORM_FONT_H
#define RG26C_PLATFORM_FONT_H

#ifdef __cplusplus
extern "C" {
#endif

/* 运行期字体目录（由 ui_app.c 依据 --fontpath 设置）。 */
extern char * FONTS_PATH;

void ui_fonts_init(void);
void ui_fonts_deinit(void);

/* 必须在 ui_fonts_init() 之前调用。 */
void ui_fonts_set_path(const char * path);

#ifdef __cplusplus
}
#endif

#endif // RG26C_PLATFORM_FONT_H

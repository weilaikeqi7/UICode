/*
 * Layer 1 基础层：构建信息（当前只有构建时间戳）。
 * 时间戳由构建系统在每次构建时生成到 build_time_gen.h（CMake 经
 * cmake/build_time.cmake，GNU Make 经 Makefile 内的 printf 规则），
 * 本模块只做封装与打印，不依赖 LVGL，main 最早期即可安全调用。
 */
#ifndef UI_BASE_BUILD_INFO_H
#define UI_BASE_BUILD_INFO_H

#ifdef __cplusplus
extern "C" {
#endif

/* 返回构建时间字符串，格式 "YYYY-MM-DD HH:MM:SS"（构建机本地时间）。
 * 永不为 NULL：生成头缺失时返回 "unknown"。返回静态常量，可长期持有。 */
const char * ui_build_time(void);

/* 打印一行构建信息（UI_LOG_INFO，线程安全且立即 flush）。 */
void ui_build_info_log(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_BUILD_INFO_H */

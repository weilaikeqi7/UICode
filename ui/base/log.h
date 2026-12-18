/*
 * Layer 1 基础层：全工程统一的线程安全日志接口（实现在 log.c）。
 * 提供 UI_LOG_INFO/WARN/ERROR/USER 四级宏，自动附带 函数名/文件名/行号。
 * 被 base/ipc/kit/app/products 所有层使用；不依赖 LVGL，rx 线程也可安全调用。
 */
#ifndef UI_BASE_LOG_H
#define UI_BASE_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UI_LOG_LEVEL_INFO = 0,
    UI_LOG_LEVEL_WARN,
    UI_LOG_LEVEL_ERROR,
    UI_LOG_LEVEL_USER,
} ui_log_level_t;

/* 线程安全日志输出（输出到 stdout，完全不依赖 LVGL）：格式化在锁外栈缓冲完成，
 * 互斥锁仅串行化 fputs+fflush 输出，避免多线程日志行撕裂。
 * 截断上限：单条消息 1024B（含 NUL）、整行输出 1200B（含 NUL），超长自动截断。 */
void ui_log_write(ui_log_level_t level, const char * file, int line, const char * func,
                  const char * fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
    /* 让编译器按 printf 规则检查第 5 个参数起的格式串与可变参数是否匹配。 */
    __attribute__((format(printf, 5, 6)))
#endif
    ;

#define UI_LOG_INFO(fmt, ...) \
    ui_log_write(UI_LOG_LEVEL_INFO, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define UI_LOG_WARN(fmt, ...) \
    ui_log_write(UI_LOG_LEVEL_WARN, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define UI_LOG_ERROR(fmt, ...) \
    ui_log_write(UI_LOG_LEVEL_ERROR, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)
#define UI_LOG_USER(fmt, ...) \
    ui_log_write(UI_LOG_LEVEL_USER, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

#include <stddef.h>

/* 把字节流格式化为 "aa bb cc ..." 十六进制预览（最多 max_bytes 字节，超出附 " ..."）。
 * 线程安全（纯函数），out 总以 NUL 结尾。供 IPC 各层诊断日志共用。 */
void ui_log_format_hex(const unsigned char * bytes, size_t len, size_t max_bytes,
                       char * out, size_t out_size);

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_LOG_H */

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

/* 线程安全日志输出：通过互斥锁串行化格式化与打印，
 * 避免 receiver_thread 与 ui_thread 并发写 LVGL 日志状态或导致日志行撕裂。 */
void ui_log_write(ui_log_level_t level, const char * file, int line, const char * func,
                  const char * fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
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

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_LOG_H */

/*
 * Layer 1 基础层：ui_log_write 的实现，输出到 stdout。
 * 格式化在调用方栈缓冲完成（可多线程并行），互斥锁只保护最终整行输出，
 * 保证 rx 线程与 UI 线程并发打日志时行内容不互相撕裂。
 */
#include "ui/base/log.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static pthread_mutex_t s_log_mutex = PTHREAD_MUTEX_INITIALIZER;

static const char * level_tag(ui_log_level_t level)
{
    switch(level) {
    case UI_LOG_LEVEL_INFO:
        return "Info";
    case UI_LOG_LEVEL_WARN:
        return "Warn";
    case UI_LOG_LEVEL_ERROR:
        return "Error";
    case UI_LOG_LEVEL_USER:
    default:
        return "User";
    }
}

/* 取路径最后一段文件名；同时识别 '/' 与 '\\'，兼容 Windows 交叉编译时
 * __FILE__ 可能携带的反斜杠全路径。 */
static const char * short_basename(const char * path)
{
    if(path == NULL) return "";
    const char * base = path;
    for(const char * p = path; *p != '\0'; p++) {
        if(*p == '/' || *p == '\\') base = p + 1;
    }
    return base;
}

void ui_log_write(ui_log_level_t level, const char * file, int line, const char * func,
                  const char * fmt, ...)
{
    /* 消息体上限 1024B，整行缓冲 1200B 为 [级别]\t函数: (文件:行号) 装饰留余量；
     * 超长自动截断，绝不溢出。 */
    char msg[1024];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(msg, sizeof(msg), fmt ? fmt : "", args);
    va_end(args);
    if(n < 0) msg[0] = '\0';

    char line_buf[1200];
    int total = snprintf(line_buf, sizeof(line_buf), "[%s]\t%s: %s (%s:%d)\n",
                         level_tag(level), func ? func : "", msg, short_basename(file), line);
    if(total < 0) return;

    /* 锁内只做一次 fputs+fflush，尽量缩短临界区；fflush 保证真机串口即时可见。 */
    pthread_mutex_lock(&s_log_mutex);
    fputs(line_buf, stdout);
    fflush(stdout);
    pthread_mutex_unlock(&s_log_mutex);
}

void ui_log_format_hex(const unsigned char * bytes, size_t len, size_t max_bytes,
                       char * out, size_t out_size)
{
    if(out == NULL || out_size == 0U) return;
    out[0] = '\0';
    if(bytes == NULL || len == 0U) return;

    size_t limit = len < max_bytes ? len : max_bytes;
    size_t pos = 0U;
    for(size_t i = 0; i < limit; i++) {
        int written = snprintf(out + pos, out_size - pos, i == 0U ? "%02x" : " %02x", (unsigned)bytes[i]);
        if(written < 0 || (size_t)written >= out_size - pos) {
            pos = out_size - 1U;
            break;
        }
        pos += (size_t)written;
    }
    if(len > limit && pos + 4U < out_size) {
        (void)snprintf(out + pos, out_size - pos, " ...");
    }
}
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

    pthread_mutex_lock(&s_log_mutex);
    fputs(line_buf, stdout);
    fflush(stdout);
    pthread_mutex_unlock(&s_log_mutex);
}

#ifndef UI_KIT_CLOCK_TIMER_H
#define UI_KIT_CLOCK_TIMER_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int16_t year;
    int8_t  month;
    int8_t  day;
    int8_t  hour;
    int8_t  minute;
    int8_t  second;
} ui_datetime_t;

typedef void (*ui_clock_tick_cb_t)(const ui_datetime_t * now, void * ctx);

/* 跨平台线程安全获取当前本地时间（POSIX localtime_r / Win32 localtime_s）。 */
bool ui_clock_now(ui_datetime_t * out);

/* 1 秒定时刷新封装（支持单一共享时钟或各自独立定时器句柄）。 */
typedef struct {
    lv_timer_t *       timer;
    ui_clock_tick_cb_t cb;
    void *             ctx;
} ui_clock_timer_t;

void ui_clock_timer_start(ui_clock_timer_t * ct, uint32_t period_ms, ui_clock_tick_cb_t cb, void * ctx);
void ui_clock_timer_stop(ui_clock_timer_t * ct);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_CLOCK_TIMER_H */

#include "ui/kit/clock_timer.h"

#include <string.h>
#include <time.h>

bool ui_clock_now(ui_datetime_t * out)
{
    if(out == NULL) return false;
    time_t now = time(NULL);
    struct tm local_tm;
    memset(&local_tm, 0, sizeof(local_tm));

#if defined(_WIN32)
    if(localtime_s(&local_tm, &now) != 0) return false;
#else
    if(localtime_r(&now, &local_tm) == NULL) return false;
#endif

    out->year = (int16_t)(local_tm.tm_year + 1900);
    out->month = (int8_t)(local_tm.tm_mon + 1);
    out->day = (int8_t)local_tm.tm_mday;
    out->hour = (int8_t)local_tm.tm_hour;
    out->minute = (int8_t)local_tm.tm_min;
    out->second = (int8_t)local_tm.tm_sec;
    return true;
}

static void timer_trampoline(lv_timer_t * timer)
{
    ui_clock_timer_t * ct = (ui_clock_timer_t *)lv_timer_get_user_data(timer);
    if(ct == NULL || ct->cb == NULL) return;
    ui_datetime_t dt;
    if(ui_clock_now(&dt)) {
        ct->cb(&dt, ct->ctx);
    }
}

void ui_clock_timer_start(ui_clock_timer_t * ct, uint32_t period_ms, ui_clock_tick_cb_t cb, void * ctx)
{
    if(ct == NULL || cb == NULL) return;
    ui_clock_timer_stop(ct);
    ct->cb = cb;
    ct->ctx = ctx;
    ct->timer = lv_timer_create(timer_trampoline, period_ms > 0U ? period_ms : 1000U, ct);
    /* 启动后立即推一次时间，避免首秒空白。 */
    ui_datetime_t dt;
    if(ui_clock_now(&dt)) {
        cb(&dt, ctx);
    }
}

void ui_clock_timer_stop(ui_clock_timer_t * ct)
{
    if(ct == NULL) return;
    if(ct->timer != NULL) {
        lv_timer_delete(ct->timer);
        ct->timer = NULL;
    }
    ct->cb = NULL;
    ct->ctx = NULL;
}

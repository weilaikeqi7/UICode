/*
 * clock_timer —— 跨平台本地时钟 + LVGL 周期定时器封装（Layer 3 公共 UI 工具包）。
 *
 * 职责：
 *   - ui_clock_now()：线程安全地取当前本地时间（POSIX localtime_r / Win32 localtime_s），
 *     供 ARM 真机与 Windows 模拟器共用，可在任意线程调用。
 *   - ui_clock_timer_*：把「每 N 毫秒取一次时间并回调」封装成 LVGL 定时器，
 *     回调携带现成的 ui_datetime_t，界面无需自行格式化 time_t。
 *
 * 对外 API：ui_clock_now / ui_clock_timer_start / ui_clock_timer_stop。
 *
 * 产品层用法：product_descriptor.c 在视图创建后调用
 *   ui_clock_timer_start(&ctx->clock_timer, 1000U, on_clock_tick, ctx)
 * 驱动状态栏时钟每秒刷新；退出界面/产品 deinit 时调用 stop。
 *
 * 线程约束：LVGL 非线程安全，ui_clock_timer_start/stop 及回调只能在 UI 线程
 * （lv_timer_handler 所在线程）调用；仅 ui_clock_now 本身可跨线程使用。
 */
#ifndef UI_KIT_CLOCK_TIMER_H
#define UI_KIT_CLOCK_TIMER_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int16_t year;   /* 完整年份，如 2026（已加 1900） */
    int8_t  month;  /* 1..12（已加 1） */
    int8_t  day;
    int8_t  hour;
    int8_t  minute;
    int8_t  second;
} ui_datetime_t;

typedef void (*ui_clock_tick_cb_t)(const ui_datetime_t * now, void * ctx);

/* 跨平台线程安全获取当前本地时间（POSIX localtime_r / Win32 localtime_s）；失败返回 false 且不修改 out。 */
bool ui_clock_now(ui_datetime_t * out);

/* 周期定时刷新封装（支持任意毫秒周期，单一共享时钟或独立定时器句柄）。 */
typedef struct {
    lv_timer_t *       timer;
    ui_clock_tick_cb_t cb;
    void *             ctx;
} ui_clock_timer_t;

/*
 * 启动周期时钟：period_ms==0U 时回落 1000ms；启动后立即同步回调一次，避免首秒空白。
 * ct 由调用方提供存储（通常内嵌在产品上下文），内部 lv_timer 由本模块创建/销毁；
 * 内部先调 ui_clock_timer_stop(ct) 保证重复 start 不泄漏，因此首次调用前 ct 须零初始化，
 * 且定时期间不可移动或释放 ct（LVGL timer user_data 持有 ct 地址）。仅 UI 线程调用。
 */
void ui_clock_timer_start(ui_clock_timer_t * ct, uint32_t period_ms, ui_clock_tick_cb_t cb, void * ctx);
/* 停止并删除内部定时器，同时清空 cb/ctx，防止悬空回调。可重复调用。 */
void ui_clock_timer_stop(ui_clock_timer_t * ct);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_CLOCK_TIMER_H */

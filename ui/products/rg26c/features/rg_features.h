/*
 * RG26C 产品层——应用上下文聚合头。
 * rg_app_ctx_t 把状态（rg_state_t）、全部视图（rg_views_t）与定时器收拢为
 * 单一上下文，经 rg_app_ctx() 单例访问（定义在 product_descriptor.c）。
 * features/ 控制器与 ipc/ 桥接层均通过它读写状态、驱动视图。
 */
#ifndef RG26C_FEATURES_H
#define RG26C_FEATURES_H

#include "ui/kit/clock_timer.h"
#include "ui/products/rg26c/state/rg_state.h"
#include "ui/products/rg26c/views/rg_views.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    rg_state_t       state;
    rg_views_t       views;
    ui_clock_timer_t clock_timer;      /* kit 层 1 秒本地时钟，刷新 OSD 时间 */
    lv_timer_t *     self_test_timer;  /* 自检自动退出定时器（全过 1s / 异常 60s） */
    lv_obj_t *       saved_focus_before_dlg; /* 预留槽位；现焦点恢复由 restore_focus_after_global_dlg 按状态重建 */
} rg_app_ctx_t;

rg_app_ctx_t * rg_app_ctx(void);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_FEATURES_H */

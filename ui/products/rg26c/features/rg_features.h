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
    ui_clock_timer_t clock_timer;
    lv_timer_t *     self_test_timer;
    lv_obj_t *       saved_focus_before_dlg;
} rg_app_ctx_t;

rg_app_ctx_t * rg_app_ctx(void);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_FEATURES_H */

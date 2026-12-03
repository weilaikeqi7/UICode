/*
 * capture_ctrl.h —— BS7535 05 拍照与录像页（底栏操作项）控制器声明。
 */
#ifndef BS7535_CAPTURE_CTRL_H
#define BS7535_CAPTURE_CTRL_H

#include "ui/products/bs7535/features/bs_features.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 进入页面时调用：隐藏抽屉，焦点落到底栏两项。 */
void bs_capture_focus_enter(bs_app_ctx_t * ctx);

/* 页面内按键绑定（底栏「拍照」「录像」根节点）。 */
void bs_capture_bind(bs_app_ctx_t * ctx);

/* 拍照/录像动作：cmd 0=拍照，1=录像。 */
bool bs_capture_exec(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_CAPTURE_CTRL_H */

/*
 * rg_views.h —— rg26c 视图总装
 *
 * 聚合五块视图（边条/OSD/自检/菜单/回放）并统一 init/deinit/relocalize。
 * 注意层级关系：菜单视图直接建在 OSD 的 main_page 上（同屏叠加，
 * 不是独立 screen）；边条与录制盒在 lv_layer_top() 跨屏常驻。
 * 由 features 层的 rg_app_ctx_t 持有，产品装配层只调这三个入口。
 */
#ifndef RG26C_VIEWS_RG_VIEWS_H
#define RG26C_VIEWS_RG_VIEWS_H

#include "ui/kit/popup_stack.h"
#include "ui/products/rg26c/views/frame_bar_view.h"
#include "ui/products/rg26c/views/menu_view.h"
#include "ui/products/rg26c/views/osd_view.h"
#include "ui/products/rg26c/views/playback_view.h"
#include "ui/products/rg26c/views/self_test_view.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    rg_frame_bar_view_t frame_bar;
    rg_osd_view_t       osd;
    rg_self_test_view_t self_test;
    rg_menu_view_t      menu;
    rg_playback_view_t  playback;
    ui_popup_stack_t    popup_stack;
} rg_views_t;

/* 初始化全部视图并加载首屏：st 非 const 因自检启动时需置位 st->dialog_layer_mask；
 * Win 模拟器会给 lv_layer_bottom() 铺深灰底模拟视频画面，真机则置全透明供硬件视频直出 */
void rg_views_init(rg_views_t * views, rg_state_t * st);
void rg_views_deinit(rg_views_t * views);
void rg_views_relocalize(rg_views_t * views, const rg_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_RG_VIEWS_H */

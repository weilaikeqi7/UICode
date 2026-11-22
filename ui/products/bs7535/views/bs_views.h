/*
 * bs_views.h —— BS7535 产品视图层总装配入口。
 *
 * 呈现内容：聚合主屏与全部子视图（状态栏/姿态/自检/弹框/菜单/回放）及模态弹窗栈。
 * 交互关系：由 product_descriptor.c 的生命周期回调驱动；
 *           features 控制器与 ipc/bs_ipc_bridge.c 通过本结构体访问各子视图。
 * 生命周期：bs_views_init 创建全部 LVGL 对象，bs_views_deinit 统一销毁；
 *           bs_views_relocalize 在语言切换时全量重译文案。
 */
#ifndef BS7535_VIEWS_H
#define BS7535_VIEWS_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/bs7535/state/bs_state.h"
#include "ui/products/bs7535/views/attitude_view.h"
#include "ui/products/bs7535/views/dialogs_view.h"
#include "ui/products/bs7535/views/menu_view.h"
#include "ui/products/bs7535/views/playback_view.h"
#include "ui/products/bs7535/views/self_test_view.h"
#include "ui/products/bs7535/views/status_bar_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 视图总句柄：main_screen 为常规主屏；self_test、playback（含 screen + playbar_screen
 * 两块屏）、status_bar.osd_off_screen 各持独立 screen，由控制器或 IPC 桥按需 lv_screen_load 切换 */
typedef struct {
    lv_obj_t *           main_screen;
    bs_status_bar_view_t status_bar;
    bs_attitude_view_t   attitude;
    bs_self_test_view_t  self_test;
    bs_dialogs_view_t    dialogs;
    bs_menu_view_t       menu;
    bs_playback_view_t   playback;
    ui_popup_stack_t     popup_stack;
} bs_views_t;

/*
 * 创建全部视图对象：须在 LVGL display、keypad indev、字体表（bs_fonts_init）与 i18n
 * 初始化完成后于 UI 线程调用。启动参数 st->args.self_pass_index == 1 时直接加载自检屏，
 * 否则加载主屏。
 */
void bs_views_init(bs_views_t * views, const bs_state_t * st);
void bs_views_deinit(bs_views_t * views);
void bs_views_relocalize(bs_views_t * views, const bs_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_VIEWS_H */

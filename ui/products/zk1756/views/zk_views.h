/*
 * zk_views.h —— ZK1756 产品视图层总装配入口。
 *
 * 呈现内容：聚合主屏与全部子视图（状态栏/姿态/自检/弹框/菜单/回放）及模态弹窗栈。
 * 交互关系：由 product_descriptor.c 的生命周期回调驱动；
 *           features 控制器与 ipc/zk_ipc_bridge.c 通过本结构体访问各子视图。
 * 生命周期：zk_views_init 创建全部 LVGL 对象，zk_views_deinit 统一销毁；
 *           zk_views_relocalize 在语言切换时全量重译文案。
 */
#ifndef ZK1756_VIEWS_H
#define ZK1756_VIEWS_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/products/zk1756/views/attitude_view.h"
#include "ui/products/zk1756/views/dialogs_view.h"
#include "ui/products/zk1756/views/menu_view.h"
#include "ui/products/zk1756/views/playback_view.h"
#include "ui/products/zk1756/views/self_test_view.h"
#include "ui/products/zk1756/views/status_bar_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 视图总句柄：main_screen 为常规主屏；self_test、playback（含 screen + playbar_screen
 * 两块屏）、status_bar.osd_off_screen 各持独立 screen，由控制器或 IPC 桥按需 lv_screen_load 切换 */
typedef struct {
    lv_obj_t *           main_screen;
    zk_status_bar_view_t status_bar;
    zk_attitude_view_t   attitude;
    zk_self_test_view_t  self_test;
    zk_dialogs_view_t    dialogs;
    zk_menu_view_t       menu;
    zk_playback_view_t   playback;
    ui_popup_stack_t     popup_stack;
} zk_views_t;

/*
 * 创建全部视图对象：须在 LVGL display、keypad indev、字体表（zk_fonts_init）与 i18n
 * 初始化完成后于 UI 线程调用。启动参数 st->args.self_pass_index == 1 时直接加载自检屏，
 * 否则加载主屏。
 */
void zk_views_init(zk_views_t * views, const zk_state_t * st);
void zk_views_deinit(zk_views_t * views);
void zk_views_relocalize(zk_views_t * views, const zk_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_VIEWS_H */

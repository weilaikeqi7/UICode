/*
 * zk_views.c —— ZK1756 视图总装配：创建/销毁/重译全部子视图。
 *
 * 呈现内容：主屏（透明底，透出底层视频）+ 自检屏 + 回放屏 + OSD-Off 屏。
 * 交互关系：product_descriptor.c 在 ui_app 生命周期内调用本文件三个入口；
 *           子视图创建后由 features 控制器与 ipc/zk_ipc_bridge.c 刷新。
 * 生命周期：init 一次性构建全部对象（含隐藏层），deinit 按引用依赖顺序释放。
 */
#include "ui/products/zk1756/views/zk_views.h"
#include "ui/base/keypad_indev.h"
#include "ui/products/zk1756/views/theme_tokens.h"

#include <string.h>

/* 总装配：先建弹窗栈（依赖键盘 indev），再按依赖顺序建各子视图；
 * 全部层一次性预建（默认隐藏），运行期只做显隐切换，零动态分配 */
void zk_views_init(zk_views_t * views, const zk_state_t * st)
{
    if(views == NULL || st == NULL) return;
    memset(views, 0, sizeof(*views));

    ui_popup_stack_init(&views->popup_stack, ui_keypad_get_indev());

    /* 主屏全透明：真机视频由底层硬件图层渲染，LVGL 只画 OSD 叠加 */
    views->main_screen = lv_obj_create(NULL);
    lv_obj_set_scrollable(views->main_screen, false);
    lv_obj_set_style_bg_color(views->main_screen, lv_color_hex(ZK_COLOR_TRANSPARENT), 0);
    lv_obj_set_style_bg_opa(views->main_screen, 0, 0);

    zk_self_test_view_init(&views->self_test);
    zk_status_bar_view_init(&views->status_bar, views->main_screen);
    zk_attitude_view_init(&views->attitude, views->main_screen);
    zk_menu_view_init(&views->menu, views->main_screen, st);
    zk_dialogs_view_init(&views->dialogs, views->main_screen);
    zk_playback_view_init(&views->playback, st);

    /* 默认开启罗盘与姿态横滚/俯仰刻度 */
    zk_attitude_set_compass_visible(&views->attitude, st->compass_on);
    zk_attitude_set_tilt_visible(&views->attitude, st->tilt_on, false);
    zk_status_bar_update_reticle_summary(&views->status_bar, st);
    zk_status_bar_set_image_scene(&views->status_bar, st->ir_scenario);

    /* 启动参数 self_pass_index==1：开机进自检屏（0 则直接进主屏） */
    if(st->args.self_pass_index == 1) {
        lv_screen_load(views->self_test.screen);
    } else {
        lv_screen_load(views->main_screen);
    }

/* 模拟器无视频底层，bottom 层铺灰底模拟画面；真机保持透明露出视频层 */
#if defined(_WIN32) || defined(_WIN64)
    lv_obj_set_style_bg_color(lv_layer_bottom(), lv_color_hex(ZK_COLOR_SIM_BG), LV_PART_MAIN);
#else
    lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, LV_PART_MAIN);
#endif
}

/* 按引用依赖顺序释放（先弹窗栈，再各子视图与样式，最后删主屏）；
 * menu 无独立 deinit —— 其对象全部挂 main_screen，随主屏删除一并释放 */
void zk_views_deinit(zk_views_t * views)
{
    if(views == NULL) return;

    ui_popup_stack_deinit(&views->popup_stack);
    zk_dialogs_view_deinit(&views->dialogs);
    zk_self_test_view_deinit(&views->self_test);
    zk_playback_view_deinit(&views->playback);
    zk_status_bar_view_deinit(&views->status_bar);
    zk_attitude_view_deinit(&views->attitude);

    if(views->main_screen != NULL) {
        lv_obj_delete(views->main_screen);
        views->main_screen = NULL;
    }
    memset(views, 0, sizeof(*views));
}

/* 语言切换入口：只重译文案不重建对象；状态栏/姿态无文字词条故不参与 */
void zk_views_relocalize(zk_views_t * views, const zk_state_t * st)
{
    if(views == NULL || st == NULL) return;
    zk_self_test_view_relocalize(&views->self_test, st);
    zk_dialogs_view_relocalize(&views->dialogs, st);
    zk_menu_view_relocalize(&views->menu, st);
    zk_playback_view_relocalize(&views->playback, st);
}

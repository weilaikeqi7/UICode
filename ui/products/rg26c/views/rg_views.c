/*
 * rg_views.c —— 视图总装实现：创建顺序、首屏选择与底层背景策略。
 */
#include "ui/products/rg26c/views/rg_views.h"
#include "ui/products/rg26c/views/theme_tokens.h"
#include "ui/kit/popup_stack.h"
#include "ui/base/keypad_indev.h"

#include <string.h>

/* 建全部视图并选首屏：带 -p / --selfpass 启动参数时直接进自检屏
 * （点亮 SELFTEST 弹窗层位，退出前不发 exit_dialog_box），否则进主屏。
 * 菜单建在 osd.main_page 上，故必须先 init OSD 再 init 菜单。 */
void rg_views_init(rg_views_t * views, rg_state_t * st)
{
    if(views == NULL || st == NULL) return;
    memset(views, 0, sizeof(*views));

    ui_popup_stack_init(&views->popup_stack, ui_keypad_get_indev());

    rg_self_test_view_init(&views->self_test, st);
    rg_osd_view_init(&views->osd, st);
    rg_menu_view_init(&views->menu, views->osd.main_page, st);
    rg_playback_view_init(&views->playback, st);
    rg_frame_bar_view_init(&views->frame_bar, st);

    if(st->args.self_pass_index != 0) {
        st->dialog_layer_mask |= RG_DLG_LAYER_SELFTEST;
        lv_screen_load(views->self_test.screen);
    } else {
        lv_screen_load(views->osd.main_screen);
    }

#if defined(_WIN32) || defined(_WIN64)
    /* 模拟器没有视频底层，给 lv_layer_bottom 铺深色底模拟画面；
     * 真机 bottom 层全透明，让硬件视频直出 */
    lv_obj_set_style_bg_color(lv_layer_bottom(), lv_color_hex(RG_COLOR_SIM_BG), LV_PART_MAIN);
#else
    lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, LV_PART_MAIN);
#endif
}

/* 按依赖顺序释放：先拆 lv_layer_top() 上的边条与菜单弹窗/提示框，
 * 再删其余独立屏（回放/自检），最后删主屏 OSD（级联释放 main_page 下的菜单子树） */
void rg_views_deinit(rg_views_t * views)
{
    if(views == NULL) return;
    ui_popup_stack_pop_all(&views->popup_stack);
    ui_popup_stack_deinit(&views->popup_stack);
    rg_frame_bar_view_deinit(&views->frame_bar);
    rg_menu_view_deinit(&views->menu);
    rg_playback_view_deinit(&views->playback);
    rg_self_test_view_deinit(&views->self_test);
    rg_osd_view_deinit(&views->osd);
    memset(views, 0, sizeof(*views));
}

void rg_views_relocalize(rg_views_t * views, const rg_state_t * st)
{
    if(views == NULL || st == NULL) return;
    rg_osd_view_relocalize(&views->osd);
    rg_self_test_view_relocalize(&views->self_test, st);
    rg_menu_view_relocalize(&views->menu, st);
    rg_playback_view_relocalize(&views->playback, st);
}

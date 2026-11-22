/*
 * bs7535 菜单导航骨架：顶层 21 项菜单分 3 个窗口（每窗 7 行）循环翻页，
 * 以及各二级子菜单（测距/图像模式/待机/罗盘/坏点/设置）的显隐与焦点链
 * 装配。只负责“导航结构”，行内业务语义由各 feature 控制器的回调处理。
 * 关闭菜单时经 exit_menu 请求通知主控退出菜单态（恢复非菜单按键路由）。
 */
#ifndef BS7535_MENU_NAV_H
#define BS7535_MENU_NAV_H

#include "ui/products/bs7535/features/bs_features.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 绑定顶层 21 行循环翻页导航（LV_EVENT_PREPROCESS） */
void bs_menu_nav_bind_top(bs_app_ctx_t * ctx);

/* 显示并聚焦顶层某窗口（0/1/2）完整 7 行（修复历史 6 处 P2/P3 漏行 Bug） */
void bs_menu_focus_top_page(bs_app_ctx_t * ctx, uint8_t page_idx, lv_obj_t * focus_target);

void bs_menu_show_top_page1(bs_app_ctx_t * ctx);
void bs_menu_hide_top(bs_app_ctx_t * ctx);
void bs_menu_hide_all(bs_app_ctx_t * ctx);

/*
 * 二级子菜单显隐辅助：
 * 各 hide_* 除隐藏子菜单外，均会清除发起顶层行的 LV_STATE_USER_1 并隐含恢复所属顶层窗口页号：
 * - LRF / ImageMode -> 顶层页 0；
 * - Standby / Compass / BadPixel / Settings -> 顶层页 2。
 * 注：Settings 二级菜单无 Return 行，仅按 ESC 退出。
 */
void bs_menu_show_lrf_submenu(bs_app_ctx_t * ctx);
void bs_menu_hide_lrf_submenu(bs_app_ctx_t * ctx);
void bs_menu_show_image_mode_submenu(bs_app_ctx_t * ctx);
void bs_menu_hide_image_mode_submenu(bs_app_ctx_t * ctx);
void bs_menu_show_standby_submenu(bs_app_ctx_t * ctx);
void bs_menu_hide_standby_submenu(bs_app_ctx_t * ctx);
void bs_menu_show_compass_submenu(bs_app_ctx_t * ctx);
void bs_menu_hide_compass_submenu(bs_app_ctx_t * ctx);
void bs_menu_show_bad_pixel_submenu(bs_app_ctx_t * ctx);
void bs_menu_hide_bad_pixel_submenu(bs_app_ctx_t * ctx);
void bs_menu_show_settings_submenu(bs_app_ctx_t * ctx);
void bs_menu_hide_settings_submenu(bs_app_ctx_t * ctx);

/* 菜单/弹窗显隐变化后统一重算版面（视图层布局函数，见 views/menu_view） */
static inline void bs_menu_relayout(bs_app_ctx_t * ctx)
{
    bs_menu_layout_apply(&ctx->views.menu, &ctx->views.dialogs,
                         &ctx->views.attitude, &ctx->state);
}

#ifdef __cplusplus
}
#endif

#endif /* BS7535_MENU_NAV_H */

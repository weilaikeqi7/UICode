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

/* 二级子菜单显隐辅助 */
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

static inline void bs_menu_relayout(bs_app_ctx_t * ctx)
{
    bs_menu_layout_apply(&ctx->views.menu, &ctx->views.dialogs,
                         &ctx->views.attitude, &ctx->state);
}

#ifdef __cplusplus
}
#endif

#endif /* BS7535_MENU_NAV_H */

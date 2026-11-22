#ifndef ZK1756_MENU_NAV_H
#define ZK1756_MENU_NAV_H

#include "ui/products/zk1756/features/zk_features.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 绑定顶层 21 行循环翻页导航（LV_EVENT_PREPROCESS） */
void zk_menu_nav_bind_top(zk_app_ctx_t * ctx);

/* 显示并聚焦顶层某窗口（0/1/2）完整 7 行（修复历史 6 处 P2/P3 漏行 Bug） */
void zk_menu_focus_top_page(zk_app_ctx_t * ctx, uint8_t page_idx, lv_obj_t * focus_target);

void zk_menu_show_top_page1(zk_app_ctx_t * ctx);
void zk_menu_hide_top(zk_app_ctx_t * ctx);
void zk_menu_hide_all(zk_app_ctx_t * ctx);

/* 二级子菜单显隐辅助 */
void zk_menu_show_lrf_submenu(zk_app_ctx_t * ctx);
void zk_menu_hide_lrf_submenu(zk_app_ctx_t * ctx);
void zk_menu_show_image_mode_submenu(zk_app_ctx_t * ctx);
void zk_menu_hide_image_mode_submenu(zk_app_ctx_t * ctx);
void zk_menu_show_standby_submenu(zk_app_ctx_t * ctx);
void zk_menu_hide_standby_submenu(zk_app_ctx_t * ctx);
void zk_menu_show_compass_submenu(zk_app_ctx_t * ctx);
void zk_menu_hide_compass_submenu(zk_app_ctx_t * ctx);
void zk_menu_show_bad_pixel_submenu(zk_app_ctx_t * ctx);
void zk_menu_hide_bad_pixel_submenu(zk_app_ctx_t * ctx);
void zk_menu_show_settings_submenu(zk_app_ctx_t * ctx);
void zk_menu_hide_settings_submenu(zk_app_ctx_t * ctx);

static inline void zk_menu_relayout(zk_app_ctx_t * ctx)
{
    zk_menu_layout_apply(&ctx->views.menu, &ctx->views.dialogs,
                         &ctx->views.attitude, &ctx->state);
}

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_MENU_NAV_H */

/*
 * menu_nav.h —— BS7535 方案A 单抽屉导航、辅助浮层焦点与 4 键路由器接口。
 */
#ifndef BS7535_MENU_NAV_H
#define BS7535_MENU_NAV_H

#include "ui/products/bs7535/features/bs_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void bs_menu_nav_bind(bs_app_ctx_t * ctx);
void bs_menu_nav_open_page(bs_app_ctx_t * ctx, bs_menu_page_t page);
void bs_menu_nav_go_back(bs_app_ctx_t * ctx);
void bs_menu_nav_force_close_all(bs_app_ctx_t * ctx);
void bs_menu_nav_refresh(bs_app_ctx_t * ctx);

/* 进入辅助卡片专属按键焦点态（CalibCard / DistanceEditorCard / BadPixelCursor） */
void bs_menu_nav_focus_aux(bs_app_ctx_t * ctx, bs_aux_card_kind_t kind);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_MENU_NAV_H */

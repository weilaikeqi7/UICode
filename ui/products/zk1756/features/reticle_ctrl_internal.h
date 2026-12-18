#ifndef ZK_RETICLE_CTRL_INTERNAL_H
#define ZK_RETICLE_CTRL_INTERNAL_H
/* reticle_ctrl.c 与 reticle_ipc.c 共享的内部函数（不对外） */
#include "ui/products/zk1756/features/reticle_ctrl.h"

uint8_t proto_idx_to_ui(ROE_U8 idx1);
void reload_reticle_from_state(zk_app_ctx_t * ctx);
void sync_selected_to_active_tag(zk_app_ctx_t * ctx);
void show_l2_reticle(zk_app_ctx_t * ctx);
void refresh_calibration_ui(zk_app_ctx_t * ctx);
void show_l3_distance(zk_app_ctx_t * ctx);
void rebuild_l2_focus(zk_app_ctx_t * ctx);
void focus_distance_in_l2(zk_app_ctx_t * ctx, uint8_t entry_idx);
void hide_all_reticle_submenus(zk_app_ctx_t * ctx);

#endif

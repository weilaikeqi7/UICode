#ifndef RG_MENU_CTRL_INTERNAL_H
#define RG_MENU_CTRL_INTERNAL_H
/* menu_ctrl.c 与 menu_dialog_ctrl.c 之间共享的内部函数（不对外） */
#include "ui/products/rg26c/features/menu_ctrl.h"

void bind_badpixel_focus(rg_app_ctx_t * ctx, bool single_selected);
void bind_date_editor_focus(rg_app_ctx_t * ctx, bool single_editing);
void bind_submenu_focus(rg_app_ctx_t * ctx, bool single_selected);
void bind_top_focus_group(rg_app_ctx_t * ctx, uint8_t target_slot, bool from_image_mode_ret);
void bind_window_focus(rg_app_ctx_t * ctx, bool show_ok, bool show_cancel, uint8_t init_idx);
void hint_tip_event_cb(lv_event_t * e);
void restore_dialog_or_underlying_focus(rg_app_ctx_t * ctx);
void self_test_btn_event_cb(lv_event_t * e);
void shutdown_dlg_event_cb(lv_event_t * e);
void open_window_dialog(rg_app_ctx_t * ctx, rg_hint_mode_t mode, const char * text,
                               bool show_ok, bool show_cancel, int32_t offset_x);

#endif

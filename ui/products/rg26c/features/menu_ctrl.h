#ifndef RG26C_FEATURES_MENU_CTRL_H
#define RG26C_FEATURES_MENU_CTRL_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/rg26c/features/rg_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void rg_menu_ctrl_bind(rg_app_ctx_t * ctx);

void rg_menu_open_top(rg_app_ctx_t * ctx);
void rg_menu_close_all(rg_app_ctx_t * ctx, bool send_exit_req);
void rg_menu_return_to_top(rg_app_ctx_t * ctx, rg_menu_domain_t domain);

void rg_menu_on_calibration_score(rg_app_ctx_t * ctx, const UiNotificationCompassCalibrationScore * score);
void rg_menu_on_wifi_info(rg_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi);
void rg_menu_on_version_info(rg_app_ctx_t * ctx, const char * version);
void rg_menu_on_restore_factory_rsp(rg_app_ctx_t * ctx, uint8_t result);
void rg_menu_on_format_disk_rsp(rg_app_ctx_t * ctx, uint8_t result);
void rg_menu_on_pseudocolor_rsp(rg_app_ctx_t * ctx, uint8_t result);
void rg_menu_on_dialog_display(rg_app_ctx_t * ctx, const UiNotificationDialogBoxDisplay * dlg);
void rg_menu_exit_self_test(rg_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_FEATURES_MENU_CTRL_H */

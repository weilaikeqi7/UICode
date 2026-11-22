#ifndef RG26C_FEATURES_PLAYBACK_CTRL_H
#define RG26C_FEATURES_PLAYBACK_CTRL_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/rg26c/features/rg_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void rg_playback_ctrl_bind(rg_app_ctx_t * ctx);
void rg_playback_enter_from_menu(rg_app_ctx_t * ctx);
void rg_playback_restore_focus(rg_app_ctx_t * ctx);

void rg_playback_on_rsp_file_list(rg_app_ctx_t * ctx, const ui_ipc_media_list_t * list);
void rg_playback_on_rsp_delete(rg_app_ctx_t * ctx, const UiResponseDeleteMediaFile * res);
void rg_playback_on_rsp_play(rg_app_ctx_t * ctx, const UiResponsePlayMediaFile * res);
void rg_playback_on_rsp_stop(rg_app_ctx_t * ctx, const UiResponseStopMediaFilePlay * res);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_FEATURES_PLAYBACK_CTRL_H */

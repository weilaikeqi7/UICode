#ifndef BS7535_PLAYBACK_CTRL_H
#define BS7535_PLAYBACK_CTRL_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/bs7535/features/bs_features.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BS_PB_FOCUS_KEEP = 0,
    BS_PB_FOCUS_FIRST_ROW,
    BS_PB_FOCUS_SEARCH,
    BS_PB_FOCUS_PREV,
    BS_PB_FOCUS_NEXT,
} bs_pb_focus_target_t;

void bs_playback_ctrl_bind(bs_app_ctx_t * ctx);
void bs_playback_enter(bs_app_ctx_t * ctx);
void bs_playback_leave(bs_app_ctx_t * ctx);

ROE_S32 bs_playback_on_rsp_file_list(const ui_ipc_media_list_t * view);
ROE_S32 bs_playback_on_rsp_delete(const UiResponseDeleteMediaFile * res);
ROE_S32 bs_playback_on_rsp_play(const UiResponsePlayMediaFile * res);
ROE_S32 bs_playback_on_rsp_stop(const UiResponseStopMediaFilePlay * res);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_PLAYBACK_CTRL_H */

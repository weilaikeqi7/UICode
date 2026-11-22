#ifndef ZK1756_PLAYBACK_CTRL_H
#define ZK1756_PLAYBACK_CTRL_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/zk1756/features/zk_features.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ZK_PB_FOCUS_KEEP = 0,
    ZK_PB_FOCUS_FIRST_ROW,
    ZK_PB_FOCUS_SEARCH,
    ZK_PB_FOCUS_PREV,
    ZK_PB_FOCUS_NEXT,
} zk_pb_focus_target_t;

void zk_playback_ctrl_bind(zk_app_ctx_t * ctx);
void zk_playback_enter(zk_app_ctx_t * ctx);
void zk_playback_leave(zk_app_ctx_t * ctx);

ROE_S32 zk_playback_on_rsp_file_list(const ui_ipc_media_list_t * view);
ROE_S32 zk_playback_on_rsp_delete(const UiResponseDeleteMediaFile * res);
ROE_S32 zk_playback_on_rsp_play(const UiResponsePlayMediaFile * res);
ROE_S32 zk_playback_on_rsp_stop(const UiResponseStopMediaFilePlay * res);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_PLAYBACK_CTRL_H */

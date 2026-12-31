/*
 * playback_ctrl.h —— BS7535 方案 5A 回放业务控制器 (4x2 纯 5:4 网格 + A05 全屏播放器)。
 */
#ifndef BS7535_PLAYBACK_CTRL_H
#define BS7535_PLAYBACK_CTRL_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/bs7535/features/bs_features.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Q4: 包装协议「年份不限」哨兵 2024，一行宏即可随固件调整 */
#define BS_PB_YEAR_ALL UI_MEDIA_YEAR_ALL

void bs_playback_ctrl_bind(bs_app_ctx_t * ctx);
void bs_playback_enter(bs_app_ctx_t * ctx);
void bs_playback_exit(bs_app_ctx_t * ctx, bool return_to_l1);
void bs_playback_confirm_delete(bs_app_ctx_t * ctx);

ROE_S32 bs_playback_on_rsp_file_list(const ui_ipc_media_list_t * list);
ROE_S32 bs_playback_on_rsp_delete(const UiResponseDeleteMediaFile * res);
ROE_S32 bs_playback_on_rsp_play(const UiResponsePlayMediaFile * res);
ROE_S32 bs_playback_on_rsp_adjacent(const UiResponsePlayAdjacentMediaFile * res);
ROE_S32 bs_playback_on_rsp_stop(const UiResponseStopMediaFilePlay * res);
void bs_playback_on_notify_play_operate(uint8_t action);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_PLAYBACK_CTRL_H */

/*
 * RG26C 产品层——回放控制器对外接口。
 * 管理回放列表屏与视频播放屏之间的切换、线性焦点槽导航（过滤条/模式/条目/分页），
 * 以及媒体列表/删除/播放/停止四类 IPC 响应的落地；分页计算复用 kit/media_browser。
 */
#ifndef RG26C_FEATURES_PLAYBACK_CTRL_H
#define RG26C_FEATURES_PLAYBACK_CTRL_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/rg26c/features/rg_features.h"

#ifdef __cplusplus
extern "C" {
#endif

void rg_playback_ctrl_bind(rg_app_ctx_t * ctx);
/* 从顶层菜单"回放"槽进入：重置过滤/模式并拉取第一页 */
void rg_playback_enter_from_menu(rg_app_ctx_t * ctx);
/* 按当前 pb_focus_index / pb_item_state 重建焦点组（列表态与视频态通用） */
void rg_playback_restore_focus(rg_app_ctx_t * ctx);

/* IPC 响应对应：file_list ← 获取媒体列表；delete ← 删除后重拉当前页；
 * play ← 切入视频播放屏；adjacent ← 推进当前播放序号（退出焦点用）；
 * stop ← 切回列表屏并落到最后播放的条目 */
void rg_playback_on_rsp_file_list(rg_app_ctx_t * ctx, const ui_ipc_media_list_t * list);
void rg_playback_on_rsp_delete(rg_app_ctx_t * ctx, const UiResponseDeleteMediaFile * res);
void rg_playback_on_rsp_play(rg_app_ctx_t * ctx, const UiResponsePlayMediaFile * res);
void rg_playback_on_rsp_adjacent(rg_app_ctx_t * ctx, const UiResponsePlayAdjacentMediaFile * res);
void rg_playback_on_rsp_stop(rg_app_ctx_t * ctx, const UiResponseStopMediaFilePlay * res);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_FEATURES_PLAYBACK_CTRL_H */

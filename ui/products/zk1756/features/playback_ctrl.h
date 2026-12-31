/*
 * playback_ctrl.h — zk1756 回放（媒体浏览/播放/删除）控制器对外接口
 *
 * bind：装配回放页与顶层 Playback 行的按键回调；
 * enter/leave：切入/切出回放屏幕（含分划叠加层的隐藏与恢复）；
 * on_rsp_*：由 zk_ipc_bridge 转投的 5 条媒体响应
 * （文件列表 9.3 / 删除 9.5 / 播放 9.6 / 相邻播放 9.7 / 停止播放 9.8）。
 */
#ifndef ZK1756_PLAYBACK_CTRL_H
#define ZK1756_PLAYBACK_CTRL_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/zk1756/features/zk_features.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 列表响应到达后焦点落点：发请求时预置（playback_pending_focus），
 * 响应处理时消费一次后复位 KEEP，避免迟到响应抢焦点 */
typedef enum {
    ZK_PB_FOCUS_KEEP = 0,   /* 维持当前焦点（默认/已消费） */
    ZK_PB_FOCUS_FIRST_ROW,  /* 首行（空列表则落 All 按钮） */
    ZK_PB_FOCUS_SEARCH,     /* Search 按钮（筛选查询后） */
    ZK_PB_FOCUS_PREV,       /* 上一页按钮（翻页后停留在原按钮） */
    ZK_PB_FOCUS_NEXT,       /* 下一页按钮 */
} zk_pb_focus_target_t;

void zk_playback_ctrl_bind(zk_app_ctx_t * ctx);
void zk_playback_enter(zk_app_ctx_t * ctx);
void zk_playback_leave(zk_app_ctx_t * ctx);
/* 播放条 -> 回放列表（不退出回放页）：恢复列表屏并把焦点还给选中文件行 */
void zk_playback_return_to_list(zk_app_ctx_t * ctx);

ROE_S32 zk_playback_on_rsp_file_list(const ui_ipc_media_list_t * view);
ROE_S32 zk_playback_on_rsp_delete(const UiResponseDeleteMediaFile * res);
ROE_S32 zk_playback_on_rsp_play(const UiResponsePlayMediaFile * res);
ROE_S32 zk_playback_on_rsp_adjacent(const UiResponsePlayAdjacentMediaFile * res);
ROE_S32 zk_playback_on_rsp_stop(const UiResponseStopMediaFilePlay * res);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_PLAYBACK_CTRL_H */

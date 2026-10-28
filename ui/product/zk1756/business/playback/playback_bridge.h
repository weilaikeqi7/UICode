//
// 播放列表页 —— 协议桥接层
//
// 这是 IPC 响应层调用播放模块的唯一入口。
// 收窄前：IPC handler 直接读写 playlist_state、遍历焦点数组、调 lv_screen_load。
// 收窄后：handler 只解析报文，所有状态与 UI 动作在这里完成。
//

#ifndef UI_PLAYBACK_BRIDGE_H
#define UI_PLAYBACK_BRIDGE_H

#include <stdbool.h>

#include "ui/core/roe_types.h"
#include "ui/ipc/protocol/response_types.h"
#include "ui/ipc/media_response_port.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 进入播放列表页（菜单 Playback 行 ENTER 时调用）。
 * 会重置过滤条件为「当前时间」并发起首次列表请求。 */
void playback_bridge_enter(void);

/* 退出播放列表页（Back 按钮） */
void playback_bridge_leave(void);

/* 媒体文件列表响应。
 * file_info 指向报文内的变长条目，函数内部立即把值拷走，不持有指针。 */
ROE_S32 playback_bridge_on_file_list(UiResponseGetMediaFileList * result, UiMediaFileInfo ** file_info);

/* 删除文件响应：成功后按剩余内容刷新当前页。 */
ROE_S32 playback_bridge_on_delete(UiResponseDeleteMediaFile * result);

/* 播放文件响应：成功则切到播放条页面。 */
ROE_S32 playback_bridge_on_play(UiResponsePlayMediaFile * result);

/* 停止播放响应：切回列表页并恢复焦点。 */
ROE_S32 playback_bridge_on_stop(UiResponseStopMediaFilePlay * result);

/* 播放页是否处于激活状态 */
bool playback_bridge_is_active(void);

/* 共享 IPC 媒体响应端口的实现表（产品在 ui_init 里注册）。 */
const ui_ipc_media_response_ops_t * playback_bridge_media_ops(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_PLAYBACK_BRIDGE_H */

#ifndef ZKSL_75_6LC_UI_IPC_MEDIA_RESPONSE_PORT_H
#define ZKSL_75_6LC_UI_IPC_MEDIA_RESPONSE_PORT_H

#include "ui/core/roe_types.h"
#include "response_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 媒体文件响应的产品端口。
 *
 * 原先 ui/ipc/responses/response_media_handler.c 直接 #include "playback_bridge.h"
 * 并调用播放模块，等于共享层反向依赖某个产品的业务模块：
 *   - 换产品（例如 RG26C 没有 playback 模块）就编不过；
 *   - 共享层无法单独编译/测试。
 *
 * 现在共享层只做「报文校验 + 变长条目步进」，把结果交给注册进来的产品实现。
 * 有播放列表页的产品（ZK1756/BS7535）在 ui_init 里注册 playback_bridge 的四个入口；
 * 没有的产品不注册，handler 返回失败（属于该产品本就不支持的功能）。
 */
typedef struct {
    ROE_S32 (*on_file_list)(UiResponseGetMediaFileList * result, UiMediaFileInfo ** file_info);
    ROE_S32 (*on_delete)(UiResponseDeleteMediaFile * result);
    ROE_S32 (*on_play)(UiResponsePlayMediaFile * result);
    ROE_S32 (*on_stop)(UiResponseStopMediaFilePlay * result);
} ui_ipc_media_response_ops_t;

void ui_ipc_media_response_register(const ui_ipc_media_response_ops_t * ops);

/* 未注册时返回 NULL。 */
const ui_ipc_media_response_ops_t * ui_ipc_media_response_ops(void);

#ifdef __cplusplus
}
#endif

#endif // ZKSL_75_6LC_UI_IPC_MEDIA_RESPONSE_PORT_H

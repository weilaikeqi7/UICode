/*
 * 【编解码层｜对外接口】双向职责：
 *   出站：ui_ipc_encode_frame 是全 SDK 唯一组帧器（业务请求 -> 编码 -> 发送），
 *         client 与模拟器注入都复用它，保证线上帧格式单点定义；
 *   入站：5 个解码器把变长 wire 报文转成 decoded_types.h 的定长 DTO
 *         （收包 -> 校验 -> [解码] -> 派发），定长报文无需解码直接强转。
 * 线程上下文：均在 UI 线程调用（client 发送路径 / dispatcher 派发路径）。
 * 所有权：out 参数由调用方提供（通常是栈对象），解码结果只在回调期间有效。
 * 返回值约定：ROE_SUCCESS 成功；ROE_FAILURE 参数非法或容量不足，out 内容不可用。
 */
#ifndef UI_IPC_CODEC_DECODER_H
#define UI_IPC_CODEC_DECODER_H

#include "ui/base/roe_types.h"
#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/message.h"
#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_responses.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 统一出站帧组帧器：dataLength(4) | header(18) | payload | length-prefixed strings
 * payload 为定长载荷（可 NULL/0），strings 为变长字符串数组（可 NULL/0）：
 *   - string_count > 0 时 strings 及其每个元素均不可为 NULL；
 *   - 单串长度须 < 255B（含结尾 '\0' 后 <= 255B，超限返回 ROE_FAILURE）；
 *   - 不限 msg_type 范围（模拟器注入 0x02 通知也复用此函数，出站 0x03 限制在 client 层）；
 * out_bytes 返回 mtext 总字节数（4 + dataLength），供 transport 直接发送。 */
ROE_S32 ui_ipc_encode_frame(ROE_SL msg_type,
                            const void * payload,
                            ROE_SIZE payload_size,
                            const char * const * strings,
                            ROE_U8 string_count,
                            UiIpcMessageBuffer * out_msg,
                            ROE_SIZE * out_bytes);

/*
 * 5 类入站变长报文解码：
 * 【安全警告】以下 5 个函数均不收长度参数，内部按帧内长度前缀直接推进指针，
 * 严禁对未经 ui_ipc_validate_message 校验通过的原始帧调用，否则可能越界读取。
 */
ROE_S32 ui_ipc_decode_resource_paths(const UiNotificationResourcePathInfo * wire,
                                     ui_ipc_resource_paths_t * out);
ROE_S32 ui_ipc_decode_reticle_update(const UiNotificationReticleInfoUpdate * wire,
                                     ui_ipc_reticle_update_t * out);
ROE_S32 ui_ipc_decode_version_info(const UiResponseGetAppVersion * wire,
                                   ui_ipc_version_info_t * out);
ROE_S32 ui_ipc_decode_wifi_info(const UiResponseGetWifiInfo * wire,
                                ui_ipc_wifi_info_t * out);
ROE_S32 ui_ipc_decode_media_list(const UiResponseGetMediaFileList * wire,
                                 ui_ipc_media_list_t * out);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_CODEC_DECODER_H */

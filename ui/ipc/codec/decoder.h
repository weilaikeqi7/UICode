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

/* 统一出站帧组帧器：dataLength(4) | header(18) | payload | length-prefixed strings */
ROE_S32 ui_ipc_encode_frame(ROE_SL msg_type,
                            const void * payload,
                            ROE_SIZE payload_size,
                            const char * const * strings,
                            ROE_U8 string_count,
                            UiIpcMessageBuffer * out_msg,
                            ROE_SIZE * out_bytes);

/* 5 类入站变长报文解码（输入均已经 ui_ipc_validate_message 校验通过） */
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

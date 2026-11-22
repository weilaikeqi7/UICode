#ifndef UI_IPC_CODEC_VALIDATOR_H
#define UI_IPC_CODEC_VALIDATOR_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/message.h"
#include "ui/ipc/protocol/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 校验由 SysV msgrcv 或模拟器注入的完整原始帧（含 4B dataLength + 18B header + 载荷）。 */
ROE_S32 ui_ipc_validate_message(ROE_SL msgType,
                                const UiIpcRawData * raw_data,
                                ROE_SIZE received_bytes);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_CODEC_VALIDATOR_H */

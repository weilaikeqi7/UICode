#ifndef UI_IPC_PROTOCOL_MESSAGE_H
#define UI_IPC_PROTOCOL_MESSAGE_H

#include "ui/base/roe_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 报文数据区上限 = 636B（满页媒体列表 24 + 12*(18+33) = 636）；
 * 一帧 msgData = 4B dataLength + 636B data = 640B。
 */
#define MAX_ROE_IPC_DATA_LENGTH 636U
#define MAX_ROE_IPC_MSG_LENGTH  (MAX_ROE_IPC_DATA_LENGTH + sizeof(ROE_S32))

typedef struct {
    ROE_SL msgType;
    ROE_U8 msgData[MAX_ROE_IPC_MSG_LENGTH];
} UiIpcMessageBuffer;

typedef struct {
    ROE_S32 dataLength;
    ROE_U8  data[MAX_ROE_IPC_DATA_LENGTH];
} UiIpcRawData;

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_PROTOCOL_MESSAGE_H */

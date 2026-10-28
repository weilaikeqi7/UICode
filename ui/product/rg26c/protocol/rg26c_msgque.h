#ifndef RG26C_MSGQUE_H
#define RG26C_MSGQUE_H

/*
 * 产品侧消息队列原始视图。
 *
 * 老工程 message/roeIpcMsgQue.h 的等价物：只保留「一帧报文」的内存布局，
 * 传输（msgsnd/msgrcv）、校验、事件队列全部交给共享层 ui/ipc。
 *
 * 缓冲区容量取共享层上限（MAX_ROE_IPC_DATA_LENGTH = 636），比老工程的 512 大，
 * 因为主控按「满页 12 条媒体列表」发送时会超过 512 字节。
 * 报文布局必须与共享层一致：{ S32 dataLength; U8 data[]; }
 */

#include "ui/core/roe_types.h"
#include "ui/ipc/protocol/message.h"

/* 老名字保留：老代码里用 MAX_ROE_IPC_MSG_LENGTH 表示「4 字节长度 + 数据区」。
 * 共享层 message.h 已定义同名宏（值相同），这里只在缺失时补上，避免重定义告警。 */
#ifndef MAX_ROE_IPC_MSG_LENGTH
#define MAX_ROE_IPC_MSG_LENGTH (MAX_ROE_IPC_DATA_LENGTH + 4)
#endif

/* 消息缓冲区（msgType + 数据区）。共享层用 UiIpcMessageBuffer，二者布局一致。 */
typedef struct
{
    ROE_SL msgType; /* 消息类型 > 0 */
    ROE_U8 msgData[MAX_ROE_IPC_MSG_LENGTH];
} RoeIpcMsgQueBuff_st;

/* 原始数据（dataLength + 数据区）。与共享层 UiIpcRawData 布局一致，可安全互转。 */
typedef struct
{
    ROE_S32 dataLength; /* 数据长度 */
    ROE_U8 data[MAX_ROE_IPC_DATA_LENGTH];
} RoeIpcMsgQueRawData_st;

#endif /* RG26C_MSGQUE_H */

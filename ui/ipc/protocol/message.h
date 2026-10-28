//
// Created by jinxing on 2026/2/10.
//

#ifndef ZKSL_75_6LC_UI_IPC_MESSAGE_H
#define ZKSL_75_6LC_UI_IPC_MESSAGE_H

#include "ui/core/roe_types.h"

/*
 * 报文数据区上限。636 是按「满页媒体列表」倒推的：
 *   UiResponseGetMediaFileList 定长 24 + 12 条 *（18 定长 + 33 字节文件名）= 636
 * 一帧 = 4 字节 dataLength + 636 = 640。
 *
 * 主控侧的同名常量必须同步改成 636，否则：主控按 12 条发送时本端 msgrcv
 * 会按 636/512 截断，校验器发现 dataLength 与实际长度不符后整包丢弃
 * （表现为列表一条都不显示）。message_validator.c 里有编译期校验。
 */
#define MAX_ROE_IPC_DATA_LENGTH 636U
#define MAX_ROE_IPC_MSG_LENGTH  (MAX_ROE_IPC_DATA_LENGTH + sizeof(ROE_S32))

/* 消息缓冲区定义 */
typedef struct
{
    ROE_SL msgType;  /* 消息类型 > 0 */
    ROE_U8 msgData[MAX_ROE_IPC_MSG_LENGTH];
} UiIpcMessageBuffer;

/* 原始数据定义 */
typedef struct
{
    ROE_S32 dataLength;  /* 数据长度 */
    ROE_U8  data[MAX_ROE_IPC_DATA_LENGTH];
} UiIpcRawData;

void ui_ipc_process_pending_events(void);
#endif //ZKSL_75_6LC_UI_IPC_MESSAGE_H

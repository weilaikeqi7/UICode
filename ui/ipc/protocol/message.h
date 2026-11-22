/*
 * 【协议层｜帧容器】定义一帧 IPC 报文在内存中的承载形态，贯穿整条链路：
 *   出站：codec 组帧填入 UiIpcMessageBuffer -> transport 直接作为 SysV msgbuf 发送；
 *   入站：transport 收到 UiIpcMessageBuffer -> 拆出 UiIpcRawData 压入事件队列
 *         -> validator/dispatcher 以 UiIpcRawData 视角校验并解码。
 *
 * 线上帧格式（mtext 部分）：dataLength(4B, S32) | header(18B) | 载荷(≤618B)。
 * dataLength 只统计其后 data 区的有效字节数，不含自身 4B。
 */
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

/*
 * SysV 消息缓冲区：布局刻意符合 msgsnd/msgrcv 的 msgbuf 约定——
 * 首成员必须是 long 型 mtype（这里即协议消息号，恒 >0），其后是 mtext。
 * msgsnd/msgrcv 的 size 参数只算 mtext（msgData），不含 msgType 本身。
 * 模拟器虽不走 SysV，也复用同一结构，保证注入帧与真机帧二进制一致。
 */
typedef struct {
    ROE_SL msgType;
    ROE_U8 msgData[MAX_ROE_IPC_MSG_LENGTH];
} UiIpcMessageBuffer;

/*
 * mtext 区的结构化视图（与 msgData 逐字节重叠，可直接指针强转）：
 * 事件队列/校验/解码统一使用本类型，received_bytes 记录实际收到的
 * mtext 字节数（含 dataLength 的 4B），data 尾部未用部分无意义。
 */
typedef struct {
    ROE_S32 dataLength;
    ROE_U8  data[MAX_ROE_IPC_DATA_LENGTH];
} UiIpcRawData;

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_PROTOCOL_MESSAGE_H */

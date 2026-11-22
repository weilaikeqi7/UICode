/*
 * 【编解码层｜入站校验】收包链路第一道闸门：
 *   transport 收包 -> 事件队列 -> dispatcher 调用本校验 -> 解码 -> 业务回调。
 * 职责：在任何指针强转/解码之前，用"长度自洽 + 类型合法 + 版本匹配 +
 * 逐消息尺寸核对"拦截畸形/截断/伪造帧，保证下游可以安全直接强转 wire 结构体。
 * 仅 UI 线程调用（ui_ipc_dispatch_frame 内部），无并发问题。
 */
#ifndef UI_IPC_CODEC_VALIDATOR_H
#define UI_IPC_CODEC_VALIDATOR_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/message.h"
#include "ui/ipc/protocol/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 校验由 SysV msgrcv 或模拟器注入的完整原始帧（含 4B dataLength + 18B header + 载荷）。
 * received_bytes 为实收 mtext 字节数；返回 ROE_SUCCESS 表示可安全解码/强转，
 * ROE_FAILURE 表示应整帧丢弃（调用方只记日志，不回错误给固件）。 */
ROE_S32 ui_ipc_validate_message(ROE_SL msgType,
                                const UiIpcRawData * raw_data,
                                ROE_SIZE received_bytes);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_CODEC_VALIDATOR_H */

#ifndef RG26C_IPC_H
#define RG26C_IPC_H

/*
 * 产品侧 IPC 入口（老工程 message/msg.h 的等价物）。
 *
 * 现在分两层：
 *   上行：ipc/requests.c 里那批 SendMsg4UiXxx()，最终由 ipc/rg26c_bridge.c
 *         转调共享层 UiIpcSendRequest()（共享层负责组头、时间戳、msgsnd）。
 *   下行：共享层 receiver/event_queue 收包并校验后，通过 ui_ipc_raw_handler
 *         把报文交给 ipc/interop.c → ipc/recv.c:ParseNotifyAndResMsg() 分发。
 */

#include "ui/core/roe_types.h"

#include "rg26c_msgque.h"
#include "rg26c_requests.h"
#include "rg26c_recv.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 老代码里这些是队列 id 的全局变量。现在队列 id 由共享 runtime 维护
 * （global_parameters.send_msg_queue_id），这里保留符号仅为兼容老代码的引用；
 * 真正发送时以共享层为准，见 ipc/rg26c_bridge.c。
 */
extern int sendMsgQueId;
extern int recvMsgQueId;

/* 把产品语义分发注册到共享层事件处理链。ui_init() 里调用一次。 */
void rg26c_ipc_bind(void);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_IPC_H */

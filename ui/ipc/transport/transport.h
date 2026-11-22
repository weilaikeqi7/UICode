/*
 * 【传输层｜平台抽象接口】IPC 字节进出的唯一门户：
 *   出站：client -> ui_ipc_transport_send -> 已注册的 tx 实现
 *         （Linux 真机 = sysv msgsnd；模拟器 = 可观测 stub；单测可注入拦截器）；
 *   入站：sysv rx 线程 / 模拟器注入 -> event_queue -> dispatcher。
 * tx 注册在启动阶段完成（先于任何业务发送），故实现侧无需加锁。
 */
#ifndef UI_IPC_TRANSPORT_H
#define UI_IPC_TRANSPORT_H

#include "ui/base/app_args.h"
#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/message.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 底层发送函数签名：message_bytes 为 mtext 字节数（不含 msgType），
 * ctx 为注册方借用的上下文（sysv 传 runtime，生命周期须覆盖注册期），
 * 返回 ROE_SUCCESS/ROE_FAILURE。在调用 send 的线程（通常 UI 线程）同步执行。 */
typedef ROE_S32 (*ui_ipc_tx_fn_t)(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes, void * ctx);

/* 注册底层帧发送实现（Linux 绑定 SysV msgsnd，模拟器绑定可观测 stub，单测可注入拦截器）。
 * 仅可在初始化期无锁调用（运行期与发送并发无锁保护）。 */
void ui_ipc_transport_set_tx(ui_ipc_tx_fn_t fn, void * ctx);
/* 统一出站口：未注册 tx 或 msg 为 NULL 时记日志返回 FAILURE（不崩溃）。 */
ROE_S32 ui_ipc_transport_send(const UiIpcMessageBuffer * msg, ROE_SIZE message_bytes);

#if !defined(_WIN32)
/* Linux/ARM SysV 传输接口：
 * open：主线程启动时打开收发双队列、绑定 tx、发注册帧（详见 sysv_transport.c）；
 * receiver_thread：pthread 入口，rx 线程收包循环，随 runtime->quit/队列 stop 退出；
 * unregister：退出流程发注销帧让固件停推（不销毁内核队列）。 */
ROE_S32 ui_ipc_sysv_open(ui_runtime_ctx_t * runtime, int send_key, int recv_key);
void * ui_ipc_sysv_receiver_thread(void * arg);
void ui_ipc_sysv_unregister(ui_runtime_ctx_t * runtime);
#endif

/* 模拟器/宿主测试辅助传输接口（平台无关，可在 Win/Linux 宿主机直接调用） */
/* 出站观察者：sim tx 把每一帧原样交给观察者（测试断言/日志），在发送线程同步回调。 */
typedef void (*ui_ipc_sim_tx_observer_t)(const UiIpcMessageBuffer * msg,
                                         ROE_SIZE message_bytes,
                                         void * ctx);

/* 绑定 sim tx（无固件环境下的出站终点）。 */
void ui_ipc_sim_transport_init(void);
/* 设置/清除出站观察者（传 NULL 清除）；仅可在初始化期无锁调用。 */
void ui_ipc_sim_set_tx_observer(ui_ipc_sim_tx_observer_t observer, void * ctx);
/* 注入已组好的原始帧（模拟 rx 线程收包），线程安全（走事件队列锁）。
 * 【死锁警告】底层阻塞入队：若在单线程 tx_observer 中向已满队列（32 槽）注帧会自锁死。 */
ROE_S32 ui_ipc_sim_push_raw(ROE_SL msg_type, const UiIpcRawData * raw_data, ROE_SIZE received_bytes);
/* 便捷注入：先用真实组帧器编码（保证帧头/时间戳合法）再阻塞入队
 * （单线程 tx_observer 中向满 32 槽队列注帧同样会自锁死）；
 * payload 仅含业务载荷（不含 18B header，由组帧器自动前置）；
 * strings/string_count 仅适用于载荷后紧跟纯 length-prefixed 串的报文
 * （资源路径/版本/WiFi）；媒体列表等交替结构请拼字节走 ui_ipc_sim_push_raw。 */
ROE_S32 ui_ipc_sim_push_frame(ROE_SL msg_type,
                              const void * payload,
                              ROE_SIZE payload_size,
                              const char * const * strings,
                              ROE_U8 string_count);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_TRANSPORT_H */

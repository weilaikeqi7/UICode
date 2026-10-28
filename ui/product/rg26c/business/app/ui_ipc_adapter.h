//
// RG26C —— IPC 产品适配器（声明）
//
// 共享 IPC 层把报文解析成语义事件后回调本产品；ui_init() 里注册一次。
//

#ifndef UI_IPC_ADAPTER_H
#define UI_IPC_ADAPTER_H

#ifdef __cplusplus
extern "C" {
#endif

/* 把产品事件处理器注册到共享 IPC 端口。必须在任何报文到达之前调用。 */
void ui_ipc_adapter_init(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_ADAPTER_H */

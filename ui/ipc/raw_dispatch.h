#ifndef ZKSL_75_6LC_UI_IPC_RAW_DISPATCH_H
#define ZKSL_75_6LC_UI_IPC_RAW_DISPATCH_H

#include "ui/core/roe_types.h"
#include "message.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 产品级「原始报文接管」入口（保留的扩展点，当前无产品使用）。
 *
 * 共享 ipc 的默认路径是：校验后的报文 → notification_dispatch / response_dispatch
 * → 强类型 handler → 更新 g_app → 通过 product_port 事件通知产品界面。
 * ZK1756 / BS7535 / RG26C 目前都走这条默认路径，产品差异由各自的
 * product_port / media / reticle 回调实现（见各产品 business/app/ui_ipc_adapter.c）。
 *
 * 若未来有迁入产品需要直接拿到原始报文自己分发（自带一套既有语义分发、暂未按
 * 强类型 handler 重构），为避免在共享层各开一条私有通道，从这里统一接入
 * （RG26C 迁移期间曾用此方案，迁移完成后已改走共享 handler + 产品端口）：
 *
 *   - 返回 ROE_SUCCESS：产品已处理，共享层不再分发本帧；
 *   - 返回其它值：共享层继续走默认 handler 表。
 *
 * 未注册时行为与没有这个接口完全一致，对既有产品无影响。
 *
 * 不 include protocol/protocol.h 是有意的：接管者往往自带同一份协议的
 * MSG_4_* 同名枚举，放在同一编译单元会重定义。
 */
typedef ROE_S32 (*ui_ipc_raw_handler_t)(ROE_SL msg_type, const UiIpcRawData * raw_data);

void ui_ipc_raw_handler_register(ui_ipc_raw_handler_t handler);

/* 由 event_processor 调用：无 handler 时返回 ROE_FAILURE。 */
ROE_S32 ui_ipc_raw_handler_handle(ROE_SL msg_type, const UiIpcRawData * raw_data);

#ifdef __cplusplus
}
#endif

#endif // ZKSL_75_6LC_UI_IPC_RAW_DISPATCH_H

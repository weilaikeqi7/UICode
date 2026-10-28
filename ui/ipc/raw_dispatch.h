#ifndef ZKSL_75_6LC_UI_IPC_RAW_DISPATCH_H
#define ZKSL_75_6LC_UI_IPC_RAW_DISPATCH_H

#include "ui/core/roe_types.h"
#include "message.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 产品级「原始报文接管」入口。
 *
 * 共享 ipc 的默认路径是：校验后的报文 → notification_dispatch / response_dispatch
 * → 强类型 handler → 更新 g_app → 通过 product_port 事件通知产品界面。
 *
 * 个别迁入的产品（目前是 RG26C，自带一套既有语义分发）暂未按强类型 handler
 * 重构，需要直接拿到原始报文自己分发。为避免它们在共享层里各开一条私有通道，
 * 这里提供一个统一接口：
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

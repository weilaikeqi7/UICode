/*
 * Layer 3b 模拟器专用：控制器控制面 op 分派（HELLO / GEO_DUMP / STATE_DUMP / PING / QUIT）。
 * 由 sim_host_bridge.c 的 dispatch_frame 调用；所有回包经 bridge_reply 走同一信封。
 */
#ifndef UI_APP_SIM_HOST_CONTROL_H
#define UI_APP_SIM_HOST_CONTROL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void ui_sim_host_control_handle(uint16_t op, uint32_t seq, const uint8_t * payload, uint32_t len);

/* 供 STATE_DUMP 组装时读取产品私有状态（不过该函数即返回 no state hook）。 */
void ui_sim_host_control_set_state_fn(const char * (*fn)(char * buf, size_t cap));

#ifdef __cplusplus
}
#endif

#endif /* UI_APP_SIM_HOST_CONTROL_H */

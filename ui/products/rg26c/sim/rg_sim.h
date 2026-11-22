/*
 * rg_sim.h —— Windows 模拟器产品钩子
 *
 * 向 ui/app 装配层提供 ui_sim_hooks_t：启动时挂 TX 回环应答与合成
 * IPC 帧注入（--ipc-selftest）、--mock 回放假数据、按键脚本跑完
 * 后的焦点不变量断言。钩子仅由模拟器入口 sim_main 调用，
 * 真机入口不会触发（源码随产品清单编译，但无调用点）。
 */
#ifndef RG26C_SIM_H
#define RG26C_SIM_H

#include "ui/app/product_descriptor.h"

#ifdef __cplusplus
extern "C" {
#endif

const ui_sim_hooks_t * rg_sim_get_hooks(void);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_SIM_H */

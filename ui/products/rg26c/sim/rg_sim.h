/*
 * rg_sim.h —— Windows 模拟器产品钩子
 *
 * 向 ui/app 装配层提供 ui_sim_hooks_t：仅暴露 state_json 供 Python
 * 主控替身查询产品业务状态（菜单层级、焦点、回放、弹窗）。
 * 钩子仅由模拟器入口 sim_main/sim_host_control 调用，真机入口不会触发。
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

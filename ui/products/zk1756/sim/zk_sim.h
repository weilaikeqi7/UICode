/*
 * zk_sim.h —— Windows 模拟器产品钩子（ZK1756）
 *
 * 向 ui/app 装配层提供 ui_sim_hooks_t：仅暴露 state_json 供 Python
 * 9341 主控替身查询产品业务状态（菜单页号、回放、弹窗、亮度等）。
 * 真机入口不会触发此钩子。
 */
#ifndef ZK1756_SIM_H
#define ZK1756_SIM_H

#include "ui/app/product_descriptor.h"

#ifdef __cplusplus
extern "C" {
#endif

const ui_sim_hooks_t * zk_sim_get_hooks(void);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_SIM_H */

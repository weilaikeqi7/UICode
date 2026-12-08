/*
 * bs_sim.h —— BS7535 模拟器状态导出钩子（仅模拟器桥接 OP_STATE_DUMP 使用）。
 */
#ifndef BS7535_SIM_H
#define BS7535_SIM_H

#include "ui/app/product_descriptor.h"

#ifdef __cplusplus
extern "C" {
#endif

const ui_sim_hooks_t * bs_sim_get_hooks(void);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_SIM_H */

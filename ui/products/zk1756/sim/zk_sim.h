/*
 * zk1756 模拟器桩接口：向宿主 sim_main 提供 ui_sim_hooks_t 钩子
 * （启动注入合成 IPC 帧 / mock 回放数据 / 按键脚本结束后的不变量日志）。
 * 真机宿主不调用这些钩子，本模块对产品业务零侵入。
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

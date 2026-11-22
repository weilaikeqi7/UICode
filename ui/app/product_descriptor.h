#ifndef UI_APP_PRODUCT_DESCRIPTOR_H
#define UI_APP_PRODUCT_DESCRIPTOR_H

#include "ui/base/app_args.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/roe_types.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 模拟器可选扩展钩子（真机构建可置 NULL）。 */
typedef struct {
    /* 启动后注入默认外设状态或 IPC 合成自检帧（--ipc-selftest / --ipc-menu）。 */
    void (*on_sim_start)(const ui_app_args_t * args);
    /* --mock：注入假回放数据并打开回放页。 */
    void (*on_sim_mock)(const ui_app_args_t * args, const char * mock_dir);
    /* --keys 脚本执行完毕后输出产品焦点/状态不变量诊断日志。 */
    void (*on_sim_keys_done)(const ui_app_args_t * args);
    /* 模拟器浮层按键位置：false=底部居中（zk/bs），true=左下角避让边条（rg26c）。 */
    bool sim_keys_bottom_left;
} ui_sim_hooks_t;

/* 所有产品唯一的统一接入契约：每个产品导出 ui_product_get_descriptor()。 */
typedef struct {
    const char *               id;
    const char *               display_name;
    uint16_t                   default_width;
    uint16_t                   default_height;
    int                        default_language_id;
    const ui_keypad_config_t * keymap;

    /* 生命周期（均在单线程 UI 主线程调用） */
    ROE_S32 (*init)(const ui_app_args_t * args);
    void (*on_ipc_ready)(void);
    void (*deinit)(void);

    const ui_sim_hooks_t *     sim_hooks;
} ui_product_descriptor_t;

/* 由当前编译选定的产品唯一实现。 */
const ui_product_descriptor_t * ui_product_get_descriptor(void);

#if !defined(_WIN32)
ROE_S32 ui_runtime_run_linux(const ui_product_descriptor_t * desc,
                             const ui_app_args_t * args,
                             ui_runtime_ctx_t * runtime);
#endif

#ifdef __cplusplus
}
#endif

#endif /* UI_APP_PRODUCT_DESCRIPTOR_H */

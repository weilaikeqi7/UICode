/*
 * Layer 3b 产品描述符契约：宿主入口（linux_main.c / sim_main.c）与产品层
 * （ui/products/<name>/）之间唯一的接口边界。宿主只 include 本头文件，
 * 通过链接期选定的 ui_product_get_descriptor() 实现多态，因此同一份宿主
 * 代码可驱动 zk1756 / bs7535 / rg26c 三款产品而零产品条件编译。
 * 产品侧在自己的 product_descriptor.c 中填充静态常量描述符并导出该函数。
 */
#ifndef UI_APP_PRODUCT_DESCRIPTOR_H
#define UI_APP_PRODUCT_DESCRIPTOR_H

#include "ui/base/app_args.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/roe_types.h"

#include <stdbool.h>
#include <stddef.h>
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
    /* 点击模拟器虚拟按键浮层时的前置钩子（仅模拟器按钮点击触发，不影响 --keys 脚本）：
     * 用于在无主控 IPC 的纯模拟器里本地唤出主菜单；返回 true 表示本次点击已被消费，
     * 不再向刚打开的菜单二次注入同一键值。 */
    bool (*on_sim_key_click)(uint8_t slot);
    /* 模拟器浮层按键位置：false=底部居中（zk/bs），true=左下角避让边条（rg26c）。 */
    bool    sim_keys_bottom_left;
    /* 模拟器浮层相对底边的垂直偏移（像素，负值向上抬；0 时默认 -8；zk/bs 上移以避开底部状态栏）。 */
    int16_t sim_keys_offset_y;
    /* 主控替身 STATE_DUMP：把产品私有业务状态写成 JSON（返回入参 buf 或静态串）。
     * 仅模拟器桥接使用；不可空性：NULL=该产品不支持状态导出。 */
    const char * (*state_json)(char * buf, size_t cap);
} ui_sim_hooks_t;

/* 所有产品唯一的统一接入契约：每个产品导出 ui_product_get_descriptor()。
 * 可空性约束：display_name 与 init 必非 NULL；on_ipc_ready / deinit / sim_hooks 可为 NULL。 */
typedef struct {
    const char *               id;
    const char *               display_name; /* 必非 NULL */
    /* 逻辑画布默认尺寸；实际 fb 尺寸由宿主运行期探测，二者可不同（rg26c 边条）。 */
    uint16_t                   default_width;
    uint16_t                   default_height;
    int                        default_language_id;
    /* 产品按键表（键槽/LVGL 键值/IPC keyCode 映射），宿主据此初始化 keypad 驱动。 */
    const ui_keypad_config_t * keymap;

    /* 生命周期回调按时间严格串行（无并发；Linux 下 init/deinit 在 main 线程、
     * on_ipc_ready 在 ui_thread 入口调用）。 */
    ROE_S32 (*init)(const ui_app_args_t * args); /* 必非 NULL */
    /* IPC 通道就绪后回调（可为 NULL）：真机在 ui_thread 入口、模拟器在 init 成功后立即调用。 */
    void (*on_ipc_ready)(void);
    void (*deinit)(void);                        /* 可为 NULL */

    const ui_sim_hooks_t *     sim_hooks;        /* 可为 NULL */
} ui_product_descriptor_t;

/* 由当前编译选定的产品唯一实现，返回静态生命周期描述符指针。 */
const ui_product_descriptor_t * ui_product_get_descriptor(void);

/*
 * Linux 真机运行时（runtime_linux.c 实现）：打开 SysV 通道并启动三线程，
 * 阻塞至退出后回收。成功返回 ROE_SUCCESS。仅真机构建声明，模拟器不参与链接。
 * 前置条件：调用线程已通过 pthread_sigmask 屏蔽 SIGINT/SIGTSTP/SIGTERM；
 * runtime 的队列 id 已初始化为 -1、quit 已初始化为 0。
 */
#if !defined(_WIN32)
ROE_S32 ui_runtime_run_linux(const ui_product_descriptor_t * desc,
                             const ui_app_args_t * args,
                             ui_runtime_ctx_t * runtime);
#endif

#ifdef __cplusplus
}
#endif

#endif /* UI_APP_PRODUCT_DESCRIPTOR_H */

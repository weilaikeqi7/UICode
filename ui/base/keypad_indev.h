/*
 * Layer 1 基础层：逻辑按键输入设备驱动（实现在 keypad_indev.c）。
 * 把三种按键来源统一收敛为 LVGL KEYPAD indev + 焦点组：
 *   1) 真机硬件键：业务进程经 9341 IPC 下发 keyCode，由 ui_keypad_inject_ipc_code() 注入；
 *   2) 模拟器浮层按钮 / --keys 回归脚本：按槽号 ui_keypad_simulate_slot() 注入；
 *   3) 产品键表（ui_keypad_config_t）由描述符提供，完成 槽号<->LVGL 键值<->IPC keyCode 映射。
 * 被宿主入口初始化、kit/focus_mgr 与各产品视图取用焦点组。
 * 线程约束：所有注入/读取都必须发生在 UI 主线程（LVGL 定时器/事件上下文）。
 */
#ifndef UI_BASE_KEYPAD_INDEV_H
#define UI_BASE_KEYPAD_INDEV_H

#include "lvgl/lvgl.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_KEYPAD_MAX_KEYS   8U
/* ipc_slots 表中的占位值：该 IPC keyCode 在本产品无对应物理键，注入时忽略。 */
#define UI_KEYPAD_SLOT_NONE  0xFFU

typedef struct {
    uint8_t      slot;       /* 键槽下标 0..key_count-1 */
    uint32_t     key;        /* LVGL 键值，如 LV_KEY_UP / LV_KEY_ENTER */
    const char * sim_label;  /* 模拟器浮层按钮标签（如 "UP"、"OK"、"ESC"） */
} ui_keypad_key_t;

typedef struct {
    const ui_keypad_key_t * keys;
    uint8_t                 key_count;
    const uint8_t *         ipc_slots;      /* 协议 keyCode -> slot，未定义填 UI_KEYPAD_SLOT_NONE */
    uint8_t                 ipc_code_count;
} ui_keypad_config_t;

/* 绑定产品键表（仅存指针，配置须为静态生命周期）；须在 ui_keypad_init() 前调用。
 * 非法入参（NULL / keys==NULL / key_count==0）静默保留旧配置；key_count 超 UI_KEYPAD_MAX_KEYS 时按上限截断。 */
void ui_keypad_set_config(const ui_keypad_config_t * config);
const ui_keypad_config_t * ui_keypad_get_config(void);

/* 创建/销毁 KEYPAD indev 与默认焦点组；须在 lv_init() 之后调用，init 可重入（内部先 deinit 再重建）。 */
void ui_keypad_init(void);
void ui_keypad_deinit(void);

lv_indev_t * ui_keypad_get_indev(void);
lv_group_t * ui_keypad_get_group(void);

/* 注入一次槽号按键（按下+释放在随后两个读周期完成；同一读周期内重复注入同槽位会合并）；仅 UI 主线程调用。 */
void ui_keypad_simulate_slot(uint8_t slot);
/* 注入 9341 IPC keyCode：查产品 ipc_slots 映射后转为槽号注入；未映射的码忽略。 */
void ui_keypad_inject_ipc_code(uint8_t code);

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_KEYPAD_INDEV_H */

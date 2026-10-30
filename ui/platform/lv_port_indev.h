
/**
 * @file lv_port_indev.h
 *
 * 三产品共用的按键输入移植层。
 *
 * 产品之间的差异只有「键位表」：键数、每个序号映射到哪个 LVGL 键、
 * 以及 IPC 按键通知（协议码 0=UP 1=DOWN 4=ENTER）落到哪个序号。
 * 这三样由产品在 ui_app 初始化时通过 ui_keypad_config() 注入一张表，
 * 本文件的读取/组管理/模拟按键逻辑全部复用，不再按产品各写一份 indev.c。
 */

#ifndef LV_PORT_INDEV_H
#define LV_PORT_INDEV_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(LV_LVGL_H_INCLUDE_SIMPLE)
#include "lvgl.h"
#else
#include "lvgl/lvgl.h"
#endif

#include <stddef.h>
#include <stdint.h>

/** 一个物理键位：slot 是序号数组下标，key 是交给 LVGL 的控制键。 */
typedef struct {
    uint8_t slot;
    uint32_t key;
} UiKeypadKey;

typedef struct {
    const UiKeypadKey * keys;  /* 键表，按 slot 升序；首个 slot 为 0 */
    uint8_t key_count;         /* 键数，同时决定序号数组的大小 */
    const uint8_t * ipc_slots; /* 协议码 -> slot，长度 ipc_code_count */
    uint8_t ipc_code_count;
} UiKeypadConfig;

/** 注入产品的键位表。必须在 lv_port_indev_init() 之前调用。 */
void ui_keypad_config(const UiKeypadConfig * config);

/** IPC 按键通知的统一入口：协议码非法或该码未定义时静默忽略。 */
void ui_keypad_inject_ipc(uint8_t code);

/* The application focus manager uses the keypad group owned by this port. */
extern lv_indev_t * indev_keypad;
extern lv_group_t * keypad_group;

void lv_port_indev_init(void);

void lv_port_indev_deinit(void);

/** 按序号注入一次按键（模拟器浮层按键、--keys 注入用）。 */
void lv_port_indev_simulate_key(uint8_t key_index);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* LV_PORT_INDEV_H */

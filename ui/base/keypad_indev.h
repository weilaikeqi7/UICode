#ifndef UI_BASE_KEYPAD_INDEV_H
#define UI_BASE_KEYPAD_INDEV_H

#include "lvgl/lvgl.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UI_KEYPAD_MAX_KEYS   8U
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

void ui_keypad_set_config(const ui_keypad_config_t * config);
const ui_keypad_config_t * ui_keypad_get_config(void);

void ui_keypad_init(void);
void ui_keypad_deinit(void);

lv_indev_t * ui_keypad_get_indev(void);
lv_group_t * ui_keypad_get_group(void);

void ui_keypad_simulate_slot(uint8_t slot);
void ui_keypad_inject_ipc_code(uint8_t code);

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_KEYPAD_INDEV_H */

/**
 * @file lv_port_indev.c
 *
 * 按键输入移植层，三产品共用。
 * 差异只在键位表，由 ui_keypad_config() 注入；见 lv_port_indev.h。
 */

#include "lv_port_indev.h"

#include <string.h>

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void keypad_read(lv_indev_t * indev, lv_indev_data_t * data);

/**********************
 *  STATIC VARIABLES
 **********************/

lv_indev_t * indev_keypad;
lv_group_t * keypad_group;

/* 序号数组：slot 置 1 表示该键被按下一次，keypad_get_key() 取走时清零。 */
#define UI_KEYPAD_MAX_KEYS 4
static uint8_t g_keypad_slots[UI_KEYPAD_MAX_KEYS];
static uint32_t g_last_key;
static uint8_t g_key_count;
static const UiKeypadKey * g_keys;
static const uint8_t * g_ipc_slots;
static uint8_t g_ipc_code_count;

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void ui_keypad_config(const UiKeypadConfig * config)
{
    if(config == NULL || config->keys == NULL || config->key_count == 0) return;
    g_keys = config->keys;
    g_key_count = config->key_count;
    if(g_key_count > UI_KEYPAD_MAX_KEYS) g_key_count = UI_KEYPAD_MAX_KEYS;
    g_ipc_slots = config->ipc_slots;
    g_ipc_code_count = config->ipc_code_count;
}

void lv_port_indev_init(void)
{
    if(indev_keypad != NULL || keypad_group != NULL) {
        lv_port_indev_deinit();
    }
    memset(g_keypad_slots, 0, sizeof(g_keypad_slots));
    g_last_key = 0;

    keypad_group = lv_group_create();
    if(keypad_group == NULL) {
        LV_LOG_ERROR("[INDEV][INIT] failed to create keypad group");
        return;
    }

    indev_keypad = lv_indev_create();
    if(indev_keypad == NULL) {
        LV_LOG_ERROR("[INDEV][INIT] failed to create keypad input device");
        lv_group_delete(keypad_group);
        keypad_group = NULL;
        return;
    }

    lv_indev_set_type(indev_keypad, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(indev_keypad, keypad_read);
    lv_indev_set_group(indev_keypad, keypad_group);
}

void lv_port_indev_deinit(void)
{
    if(indev_keypad != NULL) {
        lv_indev_set_group(indev_keypad, NULL);
        lv_indev_delete(indev_keypad);
        indev_keypad = NULL;
    }

    if(keypad_group != NULL) {
        lv_group_delete(keypad_group);
        keypad_group = NULL;
    }

    memset(g_keypad_slots, 0, sizeof(g_keypad_slots));
    g_last_key = 0;
}

void lv_port_indev_simulate_key(uint8_t key_index)
{
    if(key_index >= g_key_count) return;
    g_keypad_slots[key_index] = 1U;
    if(indev_keypad != NULL) {
        lv_timer_t * read_timer = lv_indev_get_read_timer(indev_keypad);
        if(read_timer != NULL) lv_timer_ready(read_timer);
    }
}

void ui_keypad_inject_ipc(uint8_t code)
{
    if(g_ipc_slots == NULL || code >= g_ipc_code_count) return;
    /* 未定义的协议码在表里填 0xFF，不能当序号用。 */
    uint8_t slot = g_ipc_slots[code];
    if(slot >= g_key_count) return;
    lv_port_indev_simulate_key(slot);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/* 「没有按键」的哨兵。取一个不可能出现在键表里的值，
 * 避免占用 LVGL 的合法键值（LV_KEY_HOME=2 等都是有效键）。 */
#define UI_KEYPAD_NO_KEY 0xFFFFFFFFU

/* 取出一个待处理键：按 slot 升序扫描，取走即清零。 */
static uint32_t keypad_get_key(void)
{
    for(uint8_t i = 0; i < g_key_count; i++) {
        if(g_keypad_slots[i] == 0) continue;
        g_keypad_slots[i] = 0;
        /* 按 slot 在表里查，不要求键表有序，也不怕中途换表。 */
        for(uint8_t k = 0; k < g_key_count; k++) {
            if(g_keys[k].slot == i) return g_keys[k].key;
        }
        return UI_KEYPAD_NO_KEY;
    }
    return UI_KEYPAD_NO_KEY;
}

static void keypad_read(lv_indev_t * indev_drv, lv_indev_data_t * data)
{
    (void)indev_drv;

    uint32_t act_key = keypad_get_key();
    if(act_key != UI_KEYPAD_NO_KEY) {
        data->state = LV_INDEV_STATE_PRESSED;
        g_last_key = act_key;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }

    data->key = g_last_key;
}

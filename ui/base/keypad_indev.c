#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"

#include <string.h>

#define UI_KEYPAD_NO_KEY 0xFFFFFFFFU

static lv_indev_t * s_indev;
static lv_group_t * s_group;
static uint8_t s_slots[UI_KEYPAD_MAX_KEYS];
static uint32_t s_last_key;
static const ui_keypad_config_t * s_config;

static uint32_t pop_pending_key(void)
{
    if(s_config == NULL || s_config->keys == NULL) return UI_KEYPAD_NO_KEY;
    uint8_t count = s_config->key_count;
    if(count > UI_KEYPAD_MAX_KEYS) count = UI_KEYPAD_MAX_KEYS;

    for(uint8_t i = 0; i < count; i++) {
        if(s_slots[i] == 0U) continue;
        s_slots[i] = 0U;
        for(uint8_t k = 0; k < count; k++) {
            if(s_config->keys[k].slot == i) return s_config->keys[k].key;
        }
        return UI_KEYPAD_NO_KEY;
    }
    return UI_KEYPAD_NO_KEY;
}

static void keypad_read_cb(lv_indev_t * indev, lv_indev_data_t * data)
{
    uint32_t key = pop_pending_key();
    if(key != UI_KEYPAD_NO_KEY) {
        data->state = LV_INDEV_STATE_PRESSED;
        s_last_key = key;
        if(indev != NULL) {
            lv_timer_t * timer = lv_indev_get_read_timer(indev);
            if(timer != NULL) lv_timer_ready(timer);
        }
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
    data->key = s_last_key;
}

void ui_keypad_set_config(const ui_keypad_config_t * config)
{
    if(config == NULL || config->keys == NULL || config->key_count == 0U) return;
    s_config = config;
}

const ui_keypad_config_t * ui_keypad_get_config(void)
{
    return s_config;
}

void ui_keypad_init(void)
{
    if(s_indev != NULL || s_group != NULL) {
        ui_keypad_deinit();
    }
    memset(s_slots, 0, sizeof(s_slots));
    s_last_key = 0U;

    s_group = lv_group_create();
    if(s_group == NULL) {
        UI_LOG_ERROR("[INDEV][INIT] failed to create keypad group");
        return;
    }

    s_indev = lv_indev_create();
    if(s_indev == NULL) {
        UI_LOG_ERROR("[INDEV][INIT] failed to create keypad indev");
        lv_group_delete(s_group);
        s_group = NULL;
        return;
    }

    lv_indev_set_type(s_indev, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(s_indev, keypad_read_cb);
    lv_indev_set_group(s_indev, s_group);
}

void ui_keypad_deinit(void)
{
    if(s_indev != NULL) {
        lv_indev_set_group(s_indev, NULL);
        lv_indev_delete(s_indev);
        s_indev = NULL;
    }
    if(s_group != NULL) {
        lv_group_delete(s_group);
        s_group = NULL;
    }
    memset(s_slots, 0, sizeof(s_slots));
    s_last_key = 0U;
}

lv_indev_t * ui_keypad_get_indev(void)
{
    return s_indev;
}

lv_group_t * ui_keypad_get_group(void)
{
    return s_group;
}

void ui_keypad_simulate_slot(uint8_t slot)
{
    if(s_config == NULL) return;
    uint8_t count = s_config->key_count;
    if(count > UI_KEYPAD_MAX_KEYS) count = UI_KEYPAD_MAX_KEYS;
    if(slot >= count) return;

    s_slots[slot] = 1U;
    if(s_indev != NULL) {
        lv_timer_t * timer = lv_indev_get_read_timer(s_indev);
        if(timer != NULL) lv_timer_ready(timer);
    }
}

void ui_keypad_inject_ipc_code(uint8_t code)
{
    if(s_config == NULL || s_config->ipc_slots == NULL) return;
    if(code >= s_config->ipc_code_count) return;
    uint8_t slot = s_config->ipc_slots[code];
    if(slot == UI_KEYPAD_SLOT_NONE) return;
    ui_keypad_simulate_slot(slot);
}

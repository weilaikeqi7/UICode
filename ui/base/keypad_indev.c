/*
 * Layer 1 基础层：逻辑按键驱动实现。
 * 模型：s_slots[] 是每槽一位的"待按下"标志，注入接口只置标志；LVGL 读回调
 * 每次取走一个标志上报 PRESSED，下一次读上报 RELEASED，从而把瞬时注入
 * 展开成 LVGL 要求的 按下->释放 两个读周期（一次读只能上报一个键）。
 * s_slots 无锁：依赖"注入与读取都在 UI 主线程"这一约束（IPC 事件在 UI
 * 线程派发后才调用注入接口，rx 线程不直接触碰本模块）。
 */
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"

#include <string.h>

/* 无待处理按键时的哨兵值（超出 LVGL 键值域）。 */
#define UI_KEYPAD_NO_KEY 0xFFFFFFFFU

static lv_indev_t * s_indev;
static lv_group_t * s_group;
static uint8_t s_slots[UI_KEYPAD_MAX_KEYS];
static uint32_t s_last_key;
static const ui_keypad_config_t * s_config;

/* 按槽号升序取走一个待按下标志并翻译为 LVGL 键值；消费即清零，
 * 保证同一标志只产生一次 PRESSED（下个读周期自然变为 RELEASED）。 */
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

/* LVGL indev 读回调（UI 线程定时器上下文）：有标志报 PRESSED，无标志报
 * RELEASED；data->key 保持 s_last_key，使释放周期仍携带刚才的键值。 */
static void keypad_read_cb(lv_indev_t * indev, lv_indev_data_t * data)
{
    uint32_t key = pop_pending_key();
    if(key != UI_KEYPAD_NO_KEY) {
        data->state = LV_INDEV_STATE_PRESSED;
        s_last_key = key;
        if(indev != NULL) {
            /* 立即触发下一次读，尽快产生 RELEASED，不等默认 33ms 读周期（lv_conf.h 中 LV_DEF_REFR_PERIOD=33）。 */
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

/* 创建焦点组与 KEYPAD indev 并绑定读回调；重复调用先拆旧再重建，
 * 失败时保证不留半初始化状态（group/indev 成对回收）。 */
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
        /* 先解绑并删除 indev，再删 group，按引用关系逆序回收。 */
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

/* 注入一次槽号按键：只置标志，实际按下/释放由读回调完成。
 * 仅 UI 主线程调用（IPC 事件派发后，如 on_main_menu_operate 关闭或 keyCode 映射）。 */
void ui_keypad_simulate_slot(uint8_t slot)
{
    if(s_config == NULL) return;
    uint8_t count = s_config->key_count;
    if(count > UI_KEYPAD_MAX_KEYS) count = UI_KEYPAD_MAX_KEYS;
    if(slot >= count) return;

    s_slots[slot] = 1U;
    if(s_indev != NULL) {
        /* 立刻唤醒读定时器，让本次注入在下一个 lv_timer_handler 周期即生效。 */
        lv_timer_t * timer = lv_indev_get_read_timer(s_indev);
        if(timer != NULL) lv_timer_ready(timer);
    }
}

/* 9341 IPC keyCode 注入口：keyCode 是协议键码表下标而非槽号，
 * 须经产品 ipc_slots 表翻译；UI_KEYPAD_SLOT_NONE 表示本产品无此键。 */
void ui_keypad_inject_ipc_code(uint8_t code)
{
    if(s_config == NULL || s_config->ipc_slots == NULL) return;
    if(code >= s_config->ipc_code_count) return;
    uint8_t slot = s_config->ipc_slots[code];
    if(slot == UI_KEYPAD_SLOT_NONE) return;
    ui_keypad_simulate_slot(slot);
}

/*
 * ZK1756 键位表：4 个物理键，序号 0=UP 1=ENTER 2=DOWN 3=ESC。
 *
 * 与 RG26C 共用 ui/platform/lv_port_indev.c，差异只在这张表。
 * IPC 按键协议三产品一致：0=UP 1=DOWN 4=ENTER。
 */
#include "ui_keymap.h"

static const UiKeypadKey zk1756_keys[] = {
    {0, LV_KEY_UP},
    {1, LV_KEY_ENTER},
    {2, LV_KEY_DOWN},
    {3, LV_KEY_ESC},
};

/* 协议码 0..4 -> 序号；未定义的码（2/3）填 0xFF 表示忽略。 */
#define ZK1756_NO_KEY 0xFF
static const uint8_t zk1756_ipc_slots[] = {0, 2, ZK1756_NO_KEY, ZK1756_NO_KEY, 1};

static const UiKeypadConfig zk1756_keymap = {
    .keys = zk1756_keys,
    .key_count = 4,
    .ipc_slots = zk1756_ipc_slots,
    .ipc_code_count = 5,
};

const UiKeypadConfig * ui_keymap_get(void)
{
    return &zk1756_keymap;
}
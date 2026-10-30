/*
 * RG26C 键位表：3 个物理键，序号 0=ENTER 1=UP 2=DOWN（无 ESC）。
 *
 * 与 ZK1756/BS7535 共用 ui/platform/lv_port_indev.c，差异只在这张表。
 * IPC 按键协议三产品一致：0=UP 1=DOWN 4=ENTER。
 */
#include "ui_keymap.h"

static const UiKeypadKey rg26c_keys[] = {
    {0, LV_KEY_ENTER},
    {1, LV_KEY_UP},
    {2, LV_KEY_DOWN},
};

/* 协议码 0..4 -> 序号；未定义的码（2/3）填 0xFF 表示忽略。 */
#define RG26C_NO_KEY 0xFF
static const uint8_t rg26c_ipc_slots[] = {1, 2, RG26C_NO_KEY, RG26C_NO_KEY, 0};

static const UiKeypadConfig rg26c_keymap = {
    .keys = rg26c_keys,
    .key_count = 3,
    .ipc_slots = rg26c_ipc_slots,
    .ipc_code_count = 5,
};

const UiKeypadConfig * ui_keymap_get(void)
{
    return &rg26c_keymap;
}

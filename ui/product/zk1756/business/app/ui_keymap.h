/*
 * 产品键位表。每个产品在 business/app/ui_keymap.c 里实现一份，
 * ui_init() 在 lv_port_indev_init() 之前把它注入共享输入层。
 */
#ifndef UI_KEYMAP_H
#define UI_KEYMAP_H

#include "lv_port_indev.h"

#ifdef __cplusplus
extern "C" {
#endif

const UiKeypadConfig * ui_keymap_get(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_KEYMAP_H */

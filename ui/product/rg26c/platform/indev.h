/**
 * @file indev.h
 *
 * RG26C 输入移植层（3 键：0=ENTER 1=UP 2=DOWN）。
 * 迁入自老工程 ui/app/lv_port_indev.h/.c，补上 deinit 与模拟按键接口，
 * 与共享层 ui/platform/lv_port_indev.h 保持同样的外部形状。
 */

#ifndef RG26C_PLATFORM_INDEV_H
#define RG26C_PLATFORM_INDEV_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl/lvgl.h"

void lv_port_indev_init(void);
void lv_port_indev_deinit(void);
void lv_port_indev_simulate_key(uint8_t key_index);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* RG26C_PLATFORM_INDEV_H */
//
// Created by 19108 on 25-7-30.
//

#ifndef UI_HINT_H
#define UI_HINT_H

#include "ui.h"

#define HINT_X -20
#define HINT_Y -150

typedef struct {
    uint32_t current_items;     // 当前菜单项数目
    uint32_t current_index;     // 当前菜单项索引
    uint8_t current_item_state; // 当前菜单项状态 (NAVIGATION/SELECT)
} hintState;

typedef struct {
    uint16_t year;
    uint16_t month;
    uint16_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} SetDateTime;

extern hintState hint_state;

void compass_calibration_hint(void);
void compass_save_hint(void);
void set_restore_hint(void);
void set_format_hint(void);
void set_date_hint(void);
void set_wifi_hint(void);
void set_version_hint(void);
int get_days_in_month(int year, int month);
void set_ir_image_hint(void);
#endif //UI_HINT_H

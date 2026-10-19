//
// Created by jinxing on 2026/1/30.
//

#ifndef ZKSL_75_6LC_TIMER_HANDLE_H
#define ZKSL_75_6LC_TIMER_HANDLE_H

#include "ui/generated/core/ui.h"
#include "ui/foundation/types.h"

typedef struct {
    int year;
    int month; /* 1-12 */
    int day; /* 1-31 */
    int hour; /* 0-23 */
    int min; /* 0-59 */
    int sec; /* 0-59 */
} DateTime;

void datetime_get_local(DateTime * out_datetime);

void timer_init(void);

void timer_deinit(void);

extern DateTime g_datetime;
extern lv_timer_t * g_datetime_timer;
#endif //ZKSL_75_6LC_TIMER_HANDLE_H

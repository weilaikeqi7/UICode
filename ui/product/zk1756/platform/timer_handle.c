//
// Created by jinxing on 2026/1/30.
//

#include "timer_handle.h"

DateTime g_datetime;
lv_timer_t * g_datetime_timer = NULL;

/* 从系统获取本地年月日并写入传入的 DateTime 指针（若为 NULL 则不操作） */
void datetime_get_local(DateTime * out_datetime)
{
    if(!out_datetime) return;
    time_t now_secs = time(NULL);
    struct tm tm_now;
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tm_now, &now_secs);
#else
    localtime_r(&now_secs, &tm_now);
#endif
    out_datetime->year = tm_now.tm_year + 1900;
    out_datetime->month = tm_now.tm_mon + 1;
    out_datetime->day = tm_now.tm_mday;
    out_datetime->hour = tm_now.tm_hour;
    out_datetime->min = tm_now.tm_min;
    out_datetime->sec = tm_now.tm_sec;
}

void datetime_timer_event(lv_timer_t * timer)
{
    (void)timer; // 未使用参数
    datetime_get_local(&g_datetime);
    if(ui_status_date_label == NULL || ui_status_time_label == NULL || ui_settings_row_date == NULL || ui_settings_row_time == NULL) {
        return;
    }

    lv_obj_t * date_label = ui_comp_get_child(ui_settings_row_date, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    lv_obj_t * time_label = ui_comp_get_child(ui_settings_row_time, UI_COMP_ROWLABEL_CONTPILL1_ITEMLABEL1);
    if(date_label == NULL || time_label == NULL) return;

    lv_label_set_text_fmt(ui_status_date_label, "%02d/%02d/%02d", g_datetime.year, g_datetime.month, g_datetime.day);
    lv_label_set_text_fmt(ui_status_time_label, "%02d:%02d", g_datetime.hour, g_datetime.min);
    lv_label_set_text_fmt(date_label, "%04d/%02d/%02d", g_datetime.year, g_datetime.month, g_datetime.day);
    lv_label_set_text_fmt(time_label, "%02d:%02d", g_datetime.hour, g_datetime.min);
}

void timer_init(void)
{
    timer_deinit();
    g_datetime_timer = lv_timer_create(datetime_timer_event, 1000, NULL);
    if(g_datetime_timer != NULL) {
        lv_timer_ready(g_datetime_timer);
    }
}

void timer_deinit(void)
{
    if(g_datetime_timer != NULL) {
        lv_timer_delete(g_datetime_timer);
        g_datetime_timer = NULL;
    }
}

//
// Created by jinxing on 2026/1/8.
//

#ifndef ZKSL_75_6LC_EVENT_HANDLE_H
#define ZKSL_75_6LC_EVENT_HANDLE_H

#include "ui/foundation/types.h"
#include "ui.h"
#include "ui/foundation/roeTypes.h"
#include "ui/foundation/app_state.h"


#pragma pack(push, 1)

typedef enum { TARGET_UNIT_METER = 0, TARGET_UNIT_YARD } target_unit_t;
#pragma pack(pop)

void add_event_of_menu(void);

int is_leap_year(int year);
int days_in_month(int year, int month);

void switch_distance_label_unit(lv_obj_t * label, target_unit_t target_unit);

void ui_apply_user_common_config(void);
void ui_apply_user_media_config(void);

void usercfg_set_show_datetime(ROE_U8 show);
void usercfg_set_shutdown_timeout_sec(ROE_U16 sec);
void usermedia_set_burst_count(ROE_U8 count);
void usermedia_set_max_record_duration_sec(ROE_U16 sec);
void usermedia_set_recoil_pre_record_duration_sec(ROE_U16 sec);

/* 应用状态访问宏。
 *
 * 这些名字是 g_app 里状态的「快捷别名」，不是普通变量：统一加 UI_STATE_ 前缀，
 * 避免被误当成独立全局变量读写。定义处即数据来源，改结构体字段时只需改这里。 */
#define UI_STATE_DISTANCE_UNIT   (g_app.ui.distance_unit_item)
#define UI_STATE_BRIGHTNESS      (g_app.ui.brightness)
#define UI_STATE_CONTRAST        (g_app.ui.contrast)
#define UI_STATE_SHARPNESS       (g_app.ui.sharpness)
#define UI_STATE_STANDBY_SWITCH  (g_app.ui.standby_switch)
#define UI_STATE_STANDBY_MINUTES (g_app.ui.standby_time_min)
#define UI_STATE_LANGUAGE        (g_app.ui.language_item)

#define UI_STATE_DECLINATION     (g_app.mag_state)
#define UI_STATE_DATE            (g_app.date_state)
#define UI_STATE_TIME            (g_app.time_state)

#define UI_STATE_RANGEFINDER_ON  (g_app.video.rangefinder_on)
#define UI_STATE_FREEZE_ON       (g_app.video.freeze_on)
#define UI_STATE_ZOOM            (g_app.video.zoom)
#define UI_STATE_OSD             (g_app.video.osd)
#define UI_STATE_DEVICE_SWITCH   (g_app.video.device_switch)
#define UI_STATE_PSEUDO_COLOR_MODE (g_app.video.mode)
#define UI_STATE_TILT            (g_app.video.tilt)
#define UI_STATE_COMPASS         (g_app.video.compass)

#define UI_STATE_USER_COMMON     (g_app.user_common)
#define UI_STATE_USER_MEDIA      (g_app.user_media)

#endif //ZKSL_75_6LC_EVENT_HANDLE_H

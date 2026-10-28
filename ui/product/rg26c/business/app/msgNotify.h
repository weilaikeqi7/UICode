//
// Created by Administrator on 2025/8/5.
//

#ifndef MSGNOTIFY_H
#define MSGNOTIFY_H

#include "ui.h"
#include "ui/ipc/protocol/notification_types.h"
typedef struct {
    float RollAngle;
    int curRotation;
    int dstRotation;
} RollNotifyState;

typedef struct {
    float PitchAngle;
    int curRotation;
    int dstRotation;
} pitchNotifyState;

typedef struct {
    uint8_t mode;
    uint8_t is_running;
    uint32_t total_sec;
    lv_obj_t* label;
} my_timer_t;

extern char play_list_path[256];
/* 缩略图目录：协议 MSG_4_NOTIFY_RESOURCE_PATH_INFO 的第 2 个字符串。 */
extern char play_thumb_path[256];
extern int gnss_first_flag;

void set_Magnetic(float angle);
void set_curmode(uint8_t mode);
void set_self_data(const UiNotificationPeripheralSelfTestInfo* selfTestData);
void set_Azimuth_angle(float angle);
void set_pitch_angle(float angle);
void set_roll_angle(float angle);
void set_gnss_data(const UiNotificationGnssData* gnss_data);
void set_range_data(const UiNotificationRangeData* rangeData);
void set_state_data(const UiNotificationPeripheralRealTimeInfo* vccVolData);
void set_range_countdown(ROE_U16 countDownTime);
void set_snap_data(ROE_U8 snapStatus);
void set_record_data(ROE_S32 countUpTime);
void set_zoom_data(const UiNotificationVideoZoomInfo* zoomRatio);
void set_DialogBox_data(const UiNotificationDialogBoxDisplay* dialogBoxStatus);
void set_calibration_info(const UiNotificationCompassCalibrationScore* calibrationData);
void set_menu_display(const UiNotificationMainMenuOperate* recordMenuData);
void set_button_data(uint8_t code, uint8_t value);
void set_range_status(ROE_U8 rangeStatus);
void set_path_data(ROE_CHAR* mediaFilePath);
void set_thumb_path_data(ROE_CHAR* thumbFilePath);
void set_pantiltHorizontalRun_data(const UiNotificationPanTiltHorizontalRunningStatus* HolderRun);
void set_pantiltVerticalRun_data(const UiNotificationPanTiltVerticalRunningStatus* HolderRun);
void set_perpheral_data(const UiNotificationDeviceAbility* Peripherals);
void set_bad_point_th(const UiNotificationInfraredBadPixelThreshold* BadPointThreshold);
void set_bad_point_num(const UiNotificationInfraredBadPixelCount* BadPointNum);
void set_gps_index(const UiNotificationDeviceInitConfig *gpsIndex);
void set_bty_info(const UiNotificationPeripheralBatteryInfo *bty_info);
void set_button_status(const UiNotificationKeyEventInfo* buttonData);
void set_gimbal_status(const UiNotificationPanTiltOperateInfo* gimbal_info);
void set_oled_status(const UiNotificationMainDisplayStatus* oled_info);
#endif //MSGNOTIFY_H

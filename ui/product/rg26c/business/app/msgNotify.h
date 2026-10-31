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
/*
 * 缩略图目录（完整目录，不带 LVGL 盘符）。
 *
 * 注意协议里给的 thumbnail 是**相对 album 的子路径**（见 ui/core/app_state.h），
 * 真机上必须拼成「相册绝对路径 + 子路径」才能用；只取 thumbnail 会落到相对
 * 当前工作目录的位置，文件根本不存在——模拟器因为 mock 目录本身就是相对路径
 * 所以看不出来。拼接统一走 set_thumbnail_dir()。
 */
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
/*
 * 按协议语义设置缩略图目录：album 是相册绝对路径，thumbnail 是它下面的
 * 相对子路径（协议不做保证，前导 '/' 可有可无）。
 * album 为空时按 thumbnail 原样保存（模拟器直接用完整相对目录）。
 */
void set_thumbnail_dir(const ROE_CHAR* album, const ROE_CHAR* thumbnail);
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

//
// Created by Administrator on 2025/8/5.
//

#ifndef MSGNOTIFY_H
#define MSGNOTIFY_H

#include "ui.h"
#include "ipcMsgQue4UiTypeNotify.h"
#include "ipc/rg26c_ipc.h"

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
extern int gnss_first_flag;

void set_Magnetic(float angle);
void set_curmode(uint8_t mode);
void set_self_data(SelfTestInfo_st* selfTestData);
void set_Azimuth_angle(float angle);
void set_pitch_angle(float angle);
void set_roll_angle(float angle);
void set_gnss_data(GnssCompletedData_st* gnss_data);
void set_range_data(RangeCompletedData_st* rangeData);
void set_state_data(VccVolData_st* vccVolData);
void set_range_countdown(ROE_U16 countDownTime);
void set_snap_data(ROE_U8 snapStatus);
void set_record_data(ROE_S32 countUpTime);
void set_zoom_data(NotifyZoom_st* zoomRatio);
void set_DialogBox_data(NotifyDialogBox_st* dialogBoxStatus);
void set_calibration_info(CalibrationInfo_st* calibrationData);
void set_menu_display(NotifyMenu_st* recordMenuData);
void set_button_data(uint8_t code, uint8_t value);
void set_range_status(ROE_U8 rangeStatus);
void set_path_data(ROE_CHAR* mediaFilePath);
void set_pantiltHorizontalRun_data(NotifyHolderRun_st* HolderRun);
void set_pantiltVerticalRun_data(NotifyHolderRun_st* HolderRun);
void set_perpheral_data(NotifyPeripherals_st* Peripherals);
void set_bad_point_th(NotifyBadPointTh_st* BadPointThreshold);
void set_bad_point_num(NotifyBadPointNum_st* BadPointNum);
void set_gps_index(NotifyGpsIndex_st *gpsIndex);
void set_bty_info(NotifyBtyInfo_st *bty_info);
void set_button_status(NotifyButton_st* buttonData);
void set_gimbal_status(NotifyGimbal_st* gimbal_info);
void set_oled_status(NotifyOLedIInfo_st* oled_info);
#endif //MSGNOTIFY_H

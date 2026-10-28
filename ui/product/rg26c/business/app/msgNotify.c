//
// Created by Administrator on 2025/8/5.
//

#include "msgNotify.h"

#include <math.h>
#include <stdio.h>

#include "ipcMsgQue4UiTypeNotify.h"
#include "ui_Hint.h"
#include "ui_MenuContent.h"
extern int IMAGE_COUNT;
RollNotifyState rollNotify;
pitchNotifyState pitchNotify;
uint8_t g_my_keypad_btn_points[3]; //0 enter 1 up 2 down
my_timer_t range_timer;
my_timer_t record_timer;
lv_obj_t* cur_focus_obj;
char play_list_path[256];
int gnss_first_flag = 0;
uint8_t dialogboxlayle = 0;
extern ReticleInfo_st reticle[UI_RETICLE_NUM];
extern Holder holder;
extern BadPoint badPoint;
extern GpsMenu gpsMenu;
NotifyPeripherals_st peripheralsStatus;

void
set_Magnetic(float angle) {
    //LV_LOG_USER("Magnetic angle = %.2f", angle);
    compassMenu.total = (int)(angle * 100.0f);
    //LV_LOG_USER("compassMenu.total = %d", compassMenu.total);
}

void
set_curmode(uint8_t mode) {
    imageModeMenu.fusionMode.index = mode;
    if (imageModeMenu.fusionMode.index == 0) {
        lv_image_set_src(ui_MI, IMAGES_PATH "mode1.png");
    } else if (imageModeMenu.fusionMode.index == 1) {
        lv_image_set_src(ui_MI, IMAGES_PATH "mode2.png");
    } else if (imageModeMenu.fusionMode.index == 2) {
        lv_image_set_src(ui_MI, IMAGES_PATH "mode3.png");
    }
}

static char* self_info[] = {"正在自检", "正常", "异常"};
lv_timer_t* self_timer;

static void
self_timer_cb(lv_timer_t* timer) {
    _ui_screen_change(&ui_Initial_interface_root, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0, &ui_Initial_interface_screen_init);
    if (self_timer != NULL) {
        lv_timer_delete(self_timer);
        self_timer = NULL;
    }
    if (dialogboxlayle == 1) {
        //LV_LOG_USER("SendMsg4UiDialogBoxExitReq");
        SendMsg4UiDialogBoxExitReq(sendMsgQueId);
        lv_group_remove_obj(ui_panel_button);
        dialogboxlayle = 0;
    } else {
        dialogboxlayle &= ~(1 << 0);
        //LV_LOG_USER("dialogboxlayle = %d", dialogboxlayle);
    }
}

void
ui_event_selfbutton(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));

        switch (key) {
            case LV_KEY_UP: break;
            case LV_KEY_DOWN: break;
            case LV_KEY_ENTER:
                if (self_timer != NULL) {
                    lv_timer_delete(self_timer);
                    self_timer = NULL;
                }
                _ui_screen_change(&ui_Initial_interface_root, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0,
                                  &ui_Initial_interface_screen_init);
                if (dialogboxlayle == 1) {
                    //LV_LOG_USER("SendMsg4UiDialogBoxExitReq");
                    SendMsg4UiDialogBoxExitReq(sendMsgQueId);
                    lv_group_remove_obj(ui_panel_button);
                    dialogboxlayle = 0;
                } else {
                    dialogboxlayle &= ~(1 << 0);
                    //LV_LOG_USER("dialogboxlayle = %d", dialogboxlayle);
                }
                break;
            default: break;
        }
    }
}

void
set_self_data(SelfTestInfo_st* selfTestData) {
    int sum = 0;
    //LV_LOG_USER("selfTestData->isShow = %d", selfTestData->isShow);
    for (uint8_t i = 0; i < 7; i++) {

        lv_label_set_text(ui_panelItemL2[i], _(self_info[selfTestData->testStatus[i]]));
        //LV_LOG_USER("selfTestData->testStatus[%d] = %d", i, selfTestData->testStatus[i]);
        if (selfTestData->testStatus[i] == 2) {
            lv_obj_set_style_text_color(ui_panelItemL2[i], lv_color_hex(0xFF3B30), LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    if (selfTestData->isShow) {
        for (uint8_t i = 0; i < 7; i++) {
            sum += selfTestData->testStatus[i];
        }
        if (sum == 7) {
            self_timer = lv_timer_create(self_timer_cb, 1000, NULL);
        } else {
            lv_obj_set_hidden(ui_panel_button, false);
            self_timer = lv_timer_create(self_timer_cb, 60000, NULL);
            lv_group_add_obj(keypad_group, ui_panel_button);
            lv_obj_add_event_cb(ui_panel_button, ui_event_selfbutton, LV_EVENT_ALL, NULL);
        }
        if (selfTestData->testStatus[0] == 1) {
        } else {
        }
        if (selfTestData->testStatus[1] == 1) {
        } else {
        }
        if (selfTestData->testStatus[2] == 1) {
            lv_image_set_src(ui_SI3, IMAGES_PATH "sd-1.png");
        } else {
            lv_image_set_src(ui_SI3, IMAGES_PATH "sd-2.png");
        }
        if (selfTestData->testStatus[3] == 1) {
        } else {
        }
        if (selfTestData->testStatus[4] == 1) {
        } else {
        }
        if (selfTestData->testStatus[5] == 1) {
        } else {
        }
        if (selfTestData->testStatus[6] == 1) {
        } else {
        }
    }
}

void
set_roll_angle(float angle) {
    int section_min, section_max = 0;
    lv_label_set_text_fmt(ui_PL1, "R %.2f°", angle);
    if (angle >= 10.0f) {
        rollNotify.dstRotation = -((int)angle - 10);
    } else {
        rollNotify.dstRotation = 10 - (int)angle;
    }
    lv_scale_set_rotation(ui_PS1, rollNotify.dstRotation);

    section_min = (int)(angle + 170.0f);
    if (section_min < 0) {
        section_min = (int)(angle + 170.0f + 360.0f);
    }
    section_max = (int)(angle + 170.0f);
    if (section_max < 0) {
        section_max = (int)(angle + 170.0f + 360.0f);
    }

    lv_scale_section_set_range(section, section_min, section_max);
}

void
set_pitch_angle(float angle) {
    int section_min, section_max = 0;
    lv_label_set_text_fmt(ui_ROL1, "P %.2f°", angle);
    pitchNotify.dstRotation = (int)angle * (int)(1690.0f / 2.0f / 90.0f);
    lv_obj_set_y(ui_RS1, pitchNotify.dstRotation);
    section_min = angle;
    section_max = angle;
    if (section_min < -80.0f) {
        section_min = -90;
    }
    if (section_max > 80.0f) {
        section_max = 90;
    }
    lv_scale_section_set_range(section_roll, section_min, section_max);
}

void
set_Azimuth_angle(float angle) {
    lv_label_set_text_fmt(ui_AL1, "Y %.2f°", angle);
    update_compass_display(angle);
}

void
coord_to_dms_str(float coord, char* output, int is_lat) {
    char dir = (is_lat) ? ((coord >= 0) ? 'N' : 'S') : ((coord >= 0) ? 'E' : 'W');

    float abs_val = fabs(coord);
    int deg = (int)abs_val;

    float min_float = (abs_val - deg) * 60.0f;
    int min = (int)min_float;

    float sec = (min_float - min) * 60.0f;
    sec = roundf(sec * 100.0f) / 100.0f;

    if (sec >= 60.0f) {
        sec = 0.0f;
        min++;
    }
    if (min >= 60.0f) {
        min = 0;
        deg++;
    }

    sprintf(output, "%d°%02d'%05.2f\" %c", deg, min, sec, dir);
}

void
set_gnss_data(GnssCompletedData_st* gnss_data) {
    //LV_LOG_USER("gnss_data->quality = %d", gnss_data->quality);
    char buf[256];

    if (gnss_data->quality) {
        if (gnss_first_flag == 0) {
            gnss_first_flag = 1;
            lv_obj_set_hidden(ui_LocalCoord, false);
        }

        lv_label_set_text_fmt(ui_SL2, "%d", (int)gnss_data->satNum);
        coord_to_dms_str(gnss_data->basicData.longtitude, buf, 0);
        lv_label_set_text(ui_LCP1L1, buf);

        coord_to_dms_str(gnss_data->basicData.latitude, buf, 1);
        lv_label_set_text(ui_LCP2L1, buf);

        lv_label_set_text_fmt(ui_LCP1L4, ":%.1fm", gnss_data->basicData.altitude);

        lv_label_set_text_fmt(ui_LCP1L2, "%d %.2f", gnss_data->basicData.gaussCode,
                              gnss_data->basicData.gaussData.gaussY);
        lv_label_set_text_fmt(ui_LCP2L2, "    %.2f", gnss_data->basicData.gaussData.gaussX);
    } else {
    }
}

void
set_range_data(RangeCompletedData_st* rangeData) {
    //LV_LOG_USER("objnum = %d", rangeData->objNum);
    char buf[256];
    if (rangeData->objNum == 1) {
        lv_obj_set_hidden(ui_Plate1, false);
        lv_obj_set_hidden(ui_Plate2, true);
        lv_label_set_text_fmt(ui_P1L1, "%.1fm", rangeData->basicData[0].distance);
        if (rangeData->isGnssValid) {
            lv_obj_set_hidden(ui_P1P1, false);
            lv_obj_set_hidden(ui_P1P2, false);
            lv_obj_set_hidden(ui_P1P3, false);

            coord_to_dms_str(rangeData->basicData[0].gnssBasic.longtitude, buf, 0);
            lv_label_set_text(ui_P1P2L1, buf);

            coord_to_dms_str(rangeData->basicData[0].gnssBasic.latitude, buf, 1);
            lv_label_set_text(ui_P1P3L1, buf);

            lv_label_set_text_fmt(ui_P1P1L2, ":%.1fm  ", rangeData->basicData[0].gnssBasic.altitude);
            lv_label_set_text_fmt(ui_P1P2L2, "%d %.2f", rangeData->basicData[0].gnssBasic.gaussCode,
                                  rangeData->basicData[0].gnssBasic.gaussData.gaussY);
            lv_label_set_text_fmt(ui_P1P3L2, "   %.2f", rangeData->basicData[0].gnssBasic.gaussData.gaussX);
        } else {
            lv_obj_set_hidden(ui_P1P1, true);
            lv_obj_set_hidden(ui_P1P2, true);
            lv_obj_set_hidden(ui_P1P3, true);
        }
    } else if (rangeData->objNum == 2) {
        lv_obj_set_hidden(ui_Plate1, false);
        lv_obj_set_hidden(ui_Plate2, false);
        lv_label_set_text_fmt(ui_P1L1, "%.1fm", rangeData->basicData[0].distance);
        lv_label_set_text_fmt(ui_P2L1, "%.1fm", rangeData->basicData[1].distance);

        if (rangeData->isGnssValid) {
            lv_obj_set_hidden(ui_P1P1, false);
            lv_obj_set_hidden(ui_P1P2, false);
            lv_obj_set_hidden(ui_P1P3, false);
            coord_to_dms_str(rangeData->basicData[0].gnssBasic.longtitude, buf, 0);
            lv_label_set_text(ui_P1P2L1, buf);
            coord_to_dms_str(rangeData->basicData[0].gnssBasic.latitude, buf, 1);
            lv_label_set_text(ui_P1P3L1, buf);
            lv_label_set_text_fmt(ui_P1P1L2, ":%.1fm  ", rangeData->basicData[0].gnssBasic.altitude);
            lv_label_set_text_fmt(ui_P1P2L2, "%d %.2f", rangeData->basicData[0].gnssBasic.gaussCode,
                                  rangeData->basicData[0].gnssBasic.gaussData.gaussY);
            lv_label_set_text_fmt(ui_P1P3L2, "   %.2f", rangeData->basicData[0].gnssBasic.gaussData.gaussX);

            lv_obj_set_hidden(ui_P2P1, false);
            lv_obj_set_hidden(ui_P2P2, false);
            lv_obj_set_hidden(ui_P2P3, false);
            coord_to_dms_str(rangeData->basicData[1].gnssBasic.longtitude, buf, 0);
            lv_label_set_text(ui_P2P2L1, buf);
            coord_to_dms_str(rangeData->basicData[1].gnssBasic.latitude, buf, 1);
            lv_label_set_text(ui_P2P3L1, buf);

            lv_label_set_text_fmt(ui_P2P1L2, ":%.1fm  ", rangeData->basicData[1].gnssBasic.altitude);
            lv_label_set_text_fmt(ui_P2P2L2, "%d %.2f", rangeData->basicData[1].gnssBasic.gaussCode,
                                  rangeData->basicData[1].gnssBasic.gaussData.gaussY);
            lv_label_set_text_fmt(ui_P2P3L2, "   %.2f", rangeData->basicData[1].gnssBasic.gaussData.gaussX);
        } else {
            lv_obj_set_hidden(ui_P1P1, true);
            lv_obj_set_hidden(ui_P1P2, true);
            lv_obj_set_hidden(ui_P1P3, true);
            lv_obj_set_hidden(ui_P2P1, true);
            lv_obj_set_hidden(ui_P2P2, true);
            lv_obj_set_hidden(ui_P2P3, true);
        }
    } else {
        lv_obj_set_hidden(ui_Plate1, false);
        lv_obj_set_hidden(ui_Plate2, true);
        lv_obj_set_hidden(ui_P1P1, true);
        lv_obj_set_hidden(ui_P1P2, true);
        lv_obj_set_hidden(ui_P1P3, true);
        lv_label_set_text(ui_P1L1, "FFFFm");
    }
}

void
set_state_data(VccVolData_st* vccVolData) {
    if (vccVolData->isAc == 1) {
        lv_image_set_src(ui_SI4, IMAGES_PATH "bty-0.png");
    } else if (vccVolData->isAc == 0) {
        if (vccVolData->vccLevel < 10) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-10.png");
        } else if (vccVolData->vccLevel > 10 && vccVolData->vccLevel < 20) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-9.png");
        } else if (vccVolData->vccLevel > 20 && vccVolData->vccLevel < 30) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-8.png");
        } else if (vccVolData->vccLevel > 30 && vccVolData->vccLevel < 40) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-7.png");
        } else if (vccVolData->vccLevel > 40 && vccVolData->vccLevel < 50) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-6.png");
        } else if (vccVolData->vccLevel > 50 && vccVolData->vccLevel < 60) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-5.png");
        } else if (vccVolData->vccLevel > 60 && vccVolData->vccLevel < 70) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-4.png");
        } else if (vccVolData->vccLevel > 70 && vccVolData->vccLevel < 80) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-3.png");
        } else if (vccVolData->vccLevel > 80 && vccVolData->vccLevel < 90) {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-2.png");
        } else {
            lv_image_set_src(ui_SI4, IMAGES_PATH "bty-1.png");
        }
    }
    lv_label_set_text_fmt(ui_SL3, "%d", vccVolData->sdCardLeftVol);
    if (vccVolData->sdCardLeftVol < 10) {
        lv_obj_set_style_text_color(ui_SL3, lv_color_hex(0xFF0000), 0);
    } else {
        lv_obj_set_style_text_color(ui_SL3, lv_color_hex(0xFFFFFF), 0);
    }
}

void
set_range_countdown(ROE_U16 countDownTime) {
    if (countDownTime == 0) {
        lv_obj_set_hidden(ui_Range, true);
    } else {
        int hours = countDownTime / 3600;
        int mins = (countDownTime % 3600) / 60;
        int secs = countDownTime % 60;
        lv_label_set_text_fmt(ui_RAL1, "%02d:%02d:%02d", hours, mins, secs);
        lv_obj_set_hidden(ui_Range, false);
    }
}

void
set_snap_data(ROE_U8 snapStatus) {
    if (snapStatus) {
        lv_obj_set_hidden(ui_SNAPI1, false);
    } else {
        lv_obj_set_hidden(ui_SNAPI1, true);
    }
}

void
set_record_data(ROE_S32 countUpTime) {
    static int flag = 0;

    if (lv_screen_active() != ui_Initial_interface_root) {
        lv_obj_set_x(ui_Record, 10);
        lv_obj_set_y(ui_Record, 10);
    } else {
        if (args.res_is_same != 1) {
            lv_obj_set_x(ui_Record, 170);
            lv_obj_set_y(ui_Record, 71);
        } else {
            lv_obj_set_x(ui_Record, 10);
            lv_obj_set_y(ui_Record, 71);
        }
    }
    lv_obj_update_layout(ui_Record);
    if (countUpTime < 0) {
        //LV_LOG_USER("countUpTime = %d", countUpTime);
        lv_obj_set_hidden(ui_Record, true);
        lv_obj_invalidate(ui_Record);
        flag = 0;
    } else {
        int hours = countUpTime / 3600;
        int mins = (countUpTime % 3600) / 60;
        int secs = countUpTime % 60;
        lv_label_set_text_fmt(ui_RL1, "%02d:%02d:%02d", hours, mins, secs);
        if (flag == 0) {
            lv_obj_set_hidden(ui_Record, false);
            flag = 1;
        }
    }
}

void
set_zoom_data(NotifyZoom_st* zoomRatio) {
    if (menu_state.current_menu_state == 12) {
        lv_label_set_text_fmt(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2), "x%.*f", zoomRatio->accuracy,
                              zoomRatio->curRatio);
    }

    lv_label_set_text_fmt(ui_SL1, "X%.*f", zoomRatio->accuracy, zoomRatio->curRatio);
}

void
set_calibration_info(CalibrationInfo_st* calibrationData) {
    //LV_LOG_USER("scores = %d, totalPoints = %d, calibratedPoints = %d", calibrationData->scores,
    // calibrationData->totalPoints, calibrationData->calibratedPoints);
    if (calibrationData->scores <= 100) {
        if (calibrationData->scores < 10) {
            char buf[512] = {0};
            sprintf(buf, "%s\n%s\n%s\n%s%d\n%s%d\n%s%d", _("请先将设备水平旋转360度"), _("再将设备抬头45°旋转360度"),
                    _("最后将设备低头45°旋转360度"), _("校准失败 校准得分："), calibrationData->scores,
                    _("总采样点数："), calibrationData->totalPoints, _("已采样点数："),
                    calibrationData->calibratedPoints);
            lv_label_set_text(ui_WL1, buf);
        } else {
            char buf[512] = {0};
            sprintf(buf, "%s\n%s\n%s\n%s%d\n%s%d\n%s%d\n%s", _("请先将设备水平旋转360度"),
                    _("再将设备抬头45°旋转360度"), _("最后将设备低头45°旋转360度"), _("校准成功 校准得分："),
                    calibrationData->scores, _("总采样点数："), calibrationData->totalPoints, _("已采样点数："),
                    calibrationData->calibratedPoints, _("确定保存结果？"));
            lv_label_set_text(ui_WL1, buf);
        }
        lv_obj_update_layout(ui_WL1);
        lv_obj_set_hidden(ui_WL2, false);
        lv_obj_set_hidden(ui_WL3, false);
        lv_obj_set_width(ui_WL2, lv_obj_get_width(ui_WL1));
        lv_obj_set_width(ui_WL3, lv_obj_get_width(ui_WL1));
        lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, 150, HINT_Y);
        lv_group_remove_all_objs(keypad_group);
        lv_group_add_obj(keypad_group, ui_WL2);
        lv_group_add_obj(keypad_group, ui_WL3);
        hint_state.current_item_state = 1;
    } else {
        char buf[512] = {0};
        sprintf(buf, "%s\n%s\n%s\n%s\n%s%d\n%s%d", _("请先将设备水平旋转360度"), _("再将设备抬头45°旋转360度"),
                _("最后将设备低头45°旋转360度"), _("校准中"), _("总采样点数："), calibrationData->totalPoints,
                _("已采样点数："), calibrationData->calibratedPoints);
        lv_label_set_text(ui_WL1, buf);
        lv_obj_update_layout(ui_WL1);
        lv_obj_set_width(ui_WL3, lv_obj_get_width(ui_WL1));
        lv_obj_align_to(ui_window, ui_MenuContent, LV_ALIGN_OUT_LEFT_MID, 150, HINT_Y);
    }
}

void
ui_event_shutdown(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
            case LV_KEY_DOWN:
                if (lv_group_get_focused(keypad_group) == ui_DBL2) {
                    lv_group_focus_obj(ui_DBL3);
                } else {
                    lv_group_focus_obj(ui_DBL2);
                }
                break;
            case LV_KEY_ENTER:
                if (lv_group_get_focused(keypad_group) == ui_DBL2) {
                    SendMsg4UiShutdownReq(sendMsgQueId);
                    lv_group_remove_obj(ui_DBL2);
                    lv_group_remove_obj(ui_DBL3);
                    lv_obj_remove_event_cb(ui_DBL2, ui_event_shutdown);
                    lv_obj_remove_event_cb(ui_DBL3, ui_event_shutdown);
                    lv_obj_set_hidden(ui_DialogBox, true);
                    lv_obj_set_hidden(ui_Hint, false);
                    lv_obj_set_y(ui_Hint, -100);
                    lv_image_set_src(ui_HI1, IMAGES_PATH "hint-02.png");
                    lv_label_set_text(ui_HL1, _("正在关机，请勿进行任何操作"));
                } else {
                    lv_group_remove_obj(ui_DBL2);
                    lv_group_remove_obj(ui_DBL3);
                    lv_obj_remove_event_cb(ui_DBL2, ui_event_shutdown);
                    lv_obj_remove_event_cb(ui_DBL3, ui_event_shutdown);
                    lv_obj_set_hidden(ui_DialogBox, true);
                    if (dialogboxlayle == 2) {
                        //LV_LOG_USER("SendMsg4UiDialogBoxExitReq");
                        SendMsg4UiDialogBoxExitReq(sendMsgQueId);
                        dialogboxlayle = 0;
                        if (cur_focus_obj != NULL) {
                            lv_group_focus_obj(cur_focus_obj);
                            cur_focus_obj = NULL;
                        }
                    } else {
                        dialogboxlayle &= ~(1 << 1);
                        if (!lv_obj_is_hidden(ui_Hint)) {
                            lv_group_focus_obj(ui_Hint);
                        }
                        //LV_LOG_USER("dialogboxlayle = %d", dialogboxlayle);
                    }
                }
                break;
            default: break;
        }
    }
}

void
ui_event_hint(lv_event_t* e) {
    lv_event_code_t event_code = lv_event_get_code(e);

    if (event_code == LV_EVENT_KEY) {
        uint32_t key = *((uint32_t*)lv_event_get_param(e));
        switch (key) {
            case LV_KEY_UP:
            case LV_KEY_DOWN: break;
            case LV_KEY_ENTER:
                lv_group_remove_obj(ui_Hint);
                lv_obj_remove_event_cb(ui_Hint, ui_event_hint);
                lv_obj_set_hidden(ui_Hint, true);
                if (dialogboxlayle == 4) {
                    //LV_LOG_USER("SendMsg4UiDialogBoxExitReq");
                    SendMsg4UiDialogBoxExitReq(sendMsgQueId);
                    dialogboxlayle = 0;
                    if (cur_focus_obj != NULL) {
                        lv_group_focus_obj(cur_focus_obj);
                        cur_focus_obj = NULL;
                    }
                } else {
                    dialogboxlayle &= ~(1 << 2);
                    if (!lv_obj_is_hidden(ui_DialogBox)) {
                        lv_group_focus_obj(ui_DBL3);
                    }
                    //LV_LOG_USER("dialogboxlayle = %d", dialogboxlayle);
                }
                break;
            default: break;
        }
    }
}

void
set_DialogBox_data(NotifyDialogBox_st* dialogBoxStatus) {
    switch (dialogBoxStatus->dialogBoxStatus) {
        case 0:
            if (dialogBoxStatus->dialogBoxItem == 1) {
                switch (dialogboxlayle) {
                    case 2:
                    case 3:
                        lv_group_remove_obj(ui_DBL2);
                        lv_group_remove_obj(ui_DBL3);
                        lv_obj_remove_event_cb(ui_DBL2, ui_event_shutdown);
                        lv_obj_remove_event_cb(ui_DBL3, ui_event_shutdown);
                        lv_obj_set_hidden(ui_DialogBox, true);
                        if (dialogboxlayle == 2) {
                            dialogboxlayle = 0;
                            //LV_LOG_USER("SendMsg4UiDialogBoxExitReq");
                            SendMsg4UiDialogBoxExitReq(sendMsgQueId);
                            if (cur_focus_obj != NULL) {
                                lv_group_focus_obj(cur_focus_obj);
                                cur_focus_obj = NULL;
                            }
                        } else {
                            dialogboxlayle = 1;
                        }
                        break;
                    case 4:
                    case 5:
                        lv_group_remove_obj(ui_Hint);
                        lv_obj_remove_event_cb(ui_Hint, ui_event_hint);
                        lv_obj_set_hidden(ui_Hint, true);
                        if (dialogboxlayle == 4) {
                            dialogboxlayle = 0;
                            //LV_LOG_USER("SendMsg4UiDialogBoxExitReq");
                            SendMsg4UiDialogBoxExitReq(sendMsgQueId);
                            if (cur_focus_obj != NULL) {
                                lv_group_focus_obj(cur_focus_obj);
                                cur_focus_obj = NULL;
                            }
                        } else {
                            dialogboxlayle = 1;
                        }
                        break;
                    case 6:
                    case 7:
                        lv_group_remove_obj(ui_DBL2);
                        lv_group_remove_obj(ui_DBL3);
                        lv_obj_remove_event_cb(ui_DBL2, ui_event_shutdown);
                        lv_obj_remove_event_cb(ui_DBL3, ui_event_shutdown);
                        lv_obj_set_hidden(ui_DialogBox, true);

                        lv_group_remove_obj(ui_Hint);
                        lv_obj_remove_event_cb(ui_Hint, ui_event_hint);
                        lv_obj_set_hidden(ui_Hint, true);
                        if (dialogboxlayle == 6) {
                            dialogboxlayle = 0;
                            //LV_LOG_USER("SendMsg4UiDialogBoxExitReq");
                            SendMsg4UiDialogBoxExitReq(sendMsgQueId);
                            if (cur_focus_obj != NULL) {
                                lv_group_focus_obj(cur_focus_obj);
                                cur_focus_obj = NULL;
                            }
                        } else {
                            dialogboxlayle = 1;
                        }
                        break;
                    default: break;
                }
            }
            break;
        case 2:
            lv_obj_set_hidden(ui_DialogBox, false);
            lv_label_set_text(ui_DBL1, _("确定关机？"));
            lv_obj_update_layout(ui_DialogBox);
            lv_obj_set_width(ui_DBL2, lv_obj_get_width(ui_DialogBox));
            lv_obj_set_width(ui_DBL3, lv_obj_get_width(ui_DialogBox));
            lv_obj_t* temp = lv_group_get_focused(keypad_group);
            if (temp != ui_Hint) {
                cur_focus_obj = temp;
            }
            lv_group_add_obj(keypad_group, ui_DBL2);
            lv_group_add_obj(keypad_group, ui_DBL3);
            lv_group_focus_obj(ui_DBL3);
            lv_obj_add_event_cb(ui_DBL2, ui_event_shutdown, LV_EVENT_ALL, NULL);
            lv_obj_add_event_cb(ui_DBL3, ui_event_shutdown, LV_EVENT_ALL, NULL);
            dialogboxlayle |= 1 << 1;
            break;
        case 4:
            lv_obj_set_hidden(ui_Hint, false);
            lv_image_set_src(ui_HI1, IMAGES_PATH "hint-02.png");
            lv_label_set_text(ui_HL1, _("请先打开测距机"));
            lv_obj_align(ui_Hint, LV_ALIGN_TOP_MID, 0, 100);
            lv_obj_t* temp1 = lv_group_get_focused(keypad_group);
            if (temp1 != ui_DBL2 || temp1 != ui_DBL3) {
                cur_focus_obj = temp1;
            }
            lv_group_add_obj(keypad_group, ui_Hint);
            lv_group_focus_obj(ui_Hint);
            lv_obj_add_event_cb(ui_Hint, ui_event_hint, LV_EVENT_ALL, NULL);
            dialogboxlayle |= 1 << 2;
            break;
        default: break;
    }
    // LV_LOG_USER("dialogBoxStatus->dialogBoxStatus = %d, dialogBoxStatus->dialogBoxItem = %d, dialogboxlayle = %d",
    //             dialogBoxStatus->dialogBoxStatus, dialogBoxStatus->dialogBoxItem, dialogboxlayle);
}

void
set_button_data(uint8_t code, uint8_t value) {
    LV_UNUSED(value);
    switch (code) {
        case 4: g_my_keypad_btn_points[0] = 1; break;
        case 0: g_my_keypad_btn_points[1] = 1; break;
        case 1: g_my_keypad_btn_points[2] = 1; break;
        default: break;
    }
}

void
set_menu_display(NotifyMenu_st* recordMenuData) {
    // LV_LOG_USER("recordMenuData->menuStatus = %d, recordMenuData->menuItem = %d", recordMenuData->menuStatus,
    //             recordMenuData->menuItem);
    if (recordMenuData->menuStatus == 0 && recordMenuData->menuItem == 1) {
        ui_hidden_menu();
        SendMsg4UiMenuExitReq(sendMsgQueId);
    } else if (recordMenuData->menuStatus == 1) {
        ui_display_menu();
    }
}

void
set_range_status(ROE_U8 rangeStatus) {
    rangeMenu.power.index = !rangeStatus;
    if (menu_state.current_menu_state == 11) {
        lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                          _(rangeMenu.power.des[rangeMenu.power.index]));
    }
    if (rangeMenu.power.index == 1) {
        lv_obj_set_hidden(ui_Plate1, true);
        lv_obj_set_hidden(ui_Plate2, true);
        lv_obj_set_hidden(ui_Range_Icon, true);
        lv_obj_invalidate(ui_Plate1);
        lv_obj_invalidate(ui_Plate2);
        lv_obj_invalidate(ui_Range_Icon);
    } else {
        lv_obj_set_hidden(ui_Range_Icon, false);
    }
}

void
set_path_data(ROE_CHAR* mediaFilePath) {
    //LV_LOG_USER("mediaFilePath = %s", mediaFilePath);
    lv_strcpy(play_list_path, mediaFilePath);
}

void
set_pantiltHorizontalRun_data(NotifyHolderRun_st* HolderRun) {
    if (HolderRun->runStatus == 1) {
        if (holder.left.index == 0) {
            holder.left.index = 1;
            if (menu_state.current_menu_state == 13) {
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.left.des[holder.left.index]));
            }
        }
        holder.right.index = 0;
        if (menu_state.current_menu_state == 13) {
            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2),
                              _(holder.right.des[holder.right.index]));
        }
    } else if (HolderRun->runStatus == 2) {
        if (holder.right.index == 0) {
            holder.right.index = 1;
            if (menu_state.current_menu_state == 13) {
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.right.des[holder.right.index]));
            }
        }
        holder.left.index = 0;
        if (menu_state.current_menu_state == 13) {
            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                              _(holder.left.des[holder.left.index]));
        }
    } else if (HolderRun->runStatus == 0) {
        holder.right.index = 1;
        holder.left.index = 1;
        if (menu_state.current_menu_state == 13) {
            lv_label_set_text(ui_comp_get_child(ui_MCP2P[3], UI_COMP_MCITEM_MCP2P1L2),
                              _(holder.right.des[holder.right.index]));
        }
        if (menu_state.current_menu_state == 13) {
            lv_label_set_text(ui_comp_get_child(ui_MCP2P[2], UI_COMP_MCITEM_MCP2P1L2),
                              _(holder.left.des[holder.left.index]));
        }
    }
}

void
set_pantiltVerticalRun_data(NotifyHolderRun_st* HolderRun) {

    if (HolderRun->runStatus == 1) {
        if (holder.down.index == 0) {
            holder.down.index = 1;
            if (menu_state.current_menu_state == 13) {
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.down.des[holder.down.index]));
            }
        }
        holder.up.index = 0;
        if (menu_state.current_menu_state == 13) {
            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                              _(holder.up.des[holder.up.index]));
        }
    } else if (HolderRun->runStatus == 2) {
        if (holder.up.index == 0) {
            holder.up.index = 1;
            if (menu_state.current_menu_state == 13) {
                lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                                  _(holder.up.des[holder.up.index]));
            }
        }
        holder.down.index = 0;
        if (menu_state.current_menu_state == 13) {
            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                              _(holder.down.des[holder.down.index]));
        }
    } else if (HolderRun->runStatus == 0) {
        holder.up.index = 1;
        holder.down.index = 1;
        if (menu_state.current_menu_state == 13) {
            lv_label_set_text(ui_comp_get_child(ui_MCP2P[0], UI_COMP_MCITEM_MCP2P1L2),
                              _(holder.up.des[holder.up.index]));
        }
        if (menu_state.current_menu_state == 13) {
            lv_label_set_text(ui_comp_get_child(ui_MCP2P[1], UI_COMP_MCITEM_MCP2P1L2),
                              _(holder.down.des[holder.down.index]));
        }
    }
}

void
set_perpheral_data(NotifyPeripherals_st* Peripherals) {
    lv_memcpy(&peripheralsStatus, Peripherals, sizeof(NotifyPeripherals_st));
    if (Peripherals->fusionStatus == 1) {
        imageModeMenu.fusionMode.count = 3;
    } else {
        imageModeMenu.fusionMode.count = 2;
    }
    if (Peripherals->holder == 1) {
        ui_MP1I1 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I1, IMAGES_PATH "Imagemode-1.png");
        lv_obj_set_width(ui_MP1I1, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I1, LV_SIZE_CONTENT); /// 1

        ui_MP1I2 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I2, IMAGES_PATH "Imagemodelight-1.png");
        lv_obj_set_width(ui_MP1I2, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I2, LV_SIZE_CONTENT); /// 1

        ui_MP1I3 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I3, IMAGES_PATH "Imagemodeir-1.png");
        lv_obj_set_width(ui_MP1I3, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I3, LV_SIZE_CONTENT); /// 1

        if (Peripherals->gns == 1) {
            IMAGE_COUNT = 12;
            ui_MP1I4 = lv_image_create(ui_MP1);
            lv_image_set_src(ui_MP1I4, IMAGES_PATH "modegps-1.png");
            lv_obj_set_width(ui_MP1I4, LV_SIZE_CONTENT);  /// 1
            lv_obj_set_height(ui_MP1I4, LV_SIZE_CONTENT); /// 1
        } else {
            IMAGE_COUNT = 11;
        }

        ui_MP1I5 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I5, IMAGES_PATH "modecompass-1.png");
        lv_obj_set_width(ui_MP1I5, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I5, LV_SIZE_CONTENT); /// 1

        ui_MP1I7 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I7, IMAGES_PATH "modeset-1.png");
        lv_obj_set_width(ui_MP1I7, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I7, LV_SIZE_CONTENT); /// 1

        ui_MP1I9 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I9, IMAGES_PATH "modePseudo-color-1.png");
        lv_obj_set_width(ui_MP1I9, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I9, LV_SIZE_CONTENT); /// 1

        ui_MP1I10 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I10, IMAGES_PATH "modeReplay-1.png");
        lv_obj_set_width(ui_MP1I10, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I10, LV_SIZE_CONTENT); /// 1

        ui_MP1I11 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I11, IMAGES_PATH "modeRangefinder-1.png");
        lv_obj_set_width(ui_MP1I11, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I11, LV_SIZE_CONTENT); /// 1

        ui_MP1I12 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I12, IMAGES_PATH "modeDisplay-1.png");
        lv_obj_set_width(ui_MP1I12, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I12, LV_SIZE_CONTENT); /// 1

        ui_MP1I13 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I13, IMAGES_PATH "modeholder-1.png");
        lv_obj_set_width(ui_MP1I13, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I13, LV_SIZE_CONTENT); /// 1

        ui_MP1I14 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I14, IMAGES_PATH "modeback-1.png");
        lv_obj_set_width(ui_MP1I14, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I14, LV_SIZE_CONTENT); /// 1

        if (Peripherals->gns == 1) {
            ui_MP1I[0] = ui_MP1I1;
            ui_MP1I[1] = ui_MP1I2;
            ui_MP1I[2] = ui_MP1I3;
            ui_MP1I[3] = ui_MP1I4;
            ui_MP1I[4] = ui_MP1I5;
            ui_MP1I[5] = ui_MP1I7;
            ui_MP1I[6] = ui_MP1I9;
            ui_MP1I[7] = ui_MP1I10;
            ui_MP1I[8] = ui_MP1I11;
            ui_MP1I[9] = ui_MP1I12;
            ui_MP1I[10] = ui_MP1I13;
            ui_MP1I[11] = ui_MP1I14;
        } else {
            ui_MP1I[0] = ui_MP1I1;
            ui_MP1I[1] = ui_MP1I2;
            ui_MP1I[2] = ui_MP1I3;
            ui_MP1I[3] = ui_MP1I5;
            ui_MP1I[4] = ui_MP1I7;
            ui_MP1I[5] = ui_MP1I9;
            ui_MP1I[6] = ui_MP1I10;
            ui_MP1I[7] = ui_MP1I11;
            ui_MP1I[8] = ui_MP1I12;
            ui_MP1I[9] = ui_MP1I13;
            ui_MP1I[10] = ui_MP1I14;
        }

        for (int i = 0; i < IMAGE_COUNT; i++) {
            lv_obj_set_style_image_recolor(ui_MP1I[i], lv_color_hex(0x37f6fa), LV_PART_MAIN);
        }

        lv_obj_add_event_cb(ui_MP1I1, ui_event_MP1I1, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I2, ui_event_MP1I2, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I3, ui_event_MP1I3, LV_EVENT_ALL, NULL);
        if (Peripherals->gns == 1) {
            lv_obj_add_event_cb(ui_MP1I4, ui_event_MP1I4, LV_EVENT_ALL, NULL);
        }
        lv_obj_add_event_cb(ui_MP1I5, ui_event_MP1I5, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I7, ui_event_MP1I7, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I9, ui_event_MP1I9, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I10, ui_event_MP1I10, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I11, ui_event_MP1I11, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I12, ui_event_MP1I12, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I13, ui_event_MP1I13, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I14, ui_event_MP1I14, LV_EVENT_ALL, NULL);
    } else {
        ui_MP1I1 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I1, IMAGES_PATH "Imagemode-1.png");
        lv_obj_set_width(ui_MP1I1, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I1, LV_SIZE_CONTENT); /// 1

        ui_MP1I2 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I2, IMAGES_PATH "Imagemodelight-1.png");
        lv_obj_set_width(ui_MP1I2, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I2, LV_SIZE_CONTENT); /// 1

        ui_MP1I3 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I3, IMAGES_PATH "Imagemodeir-1.png");
        lv_obj_set_width(ui_MP1I3, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I3, LV_SIZE_CONTENT); /// 1

        if (Peripherals->gns == 1) {
            IMAGE_COUNT = 11;
            ui_MP1I4 = lv_image_create(ui_MP1);
            lv_image_set_src(ui_MP1I4, IMAGES_PATH "modegps-1.png");
            lv_obj_set_width(ui_MP1I4, LV_SIZE_CONTENT);  /// 1
            lv_obj_set_height(ui_MP1I4, LV_SIZE_CONTENT); /// 1
        } else {
            IMAGE_COUNT = 10;
        }

        ui_MP1I5 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I5, IMAGES_PATH "modecompass-1.png");
        lv_obj_set_width(ui_MP1I5, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I5, LV_SIZE_CONTENT); /// 1

        ui_MP1I7 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I7, IMAGES_PATH "modeset-1.png");
        lv_obj_set_width(ui_MP1I7, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I7, LV_SIZE_CONTENT); /// 1

        ui_MP1I9 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I9, IMAGES_PATH "modePseudo-color-1.png");
        lv_obj_set_width(ui_MP1I9, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I9, LV_SIZE_CONTENT); /// 1

        ui_MP1I10 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I10, IMAGES_PATH "modeReplay-1.png");
        lv_obj_set_width(ui_MP1I10, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I10, LV_SIZE_CONTENT); /// 1

        ui_MP1I11 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I11, IMAGES_PATH "modeRangefinder-1.png");
        lv_obj_set_width(ui_MP1I11, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I11, LV_SIZE_CONTENT); /// 1

        ui_MP1I12 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I12, IMAGES_PATH "modeDisplay-1.png");
        lv_obj_set_width(ui_MP1I12, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I12, LV_SIZE_CONTENT); /// 1

        ui_MP1I14 = lv_image_create(ui_MP1);
        lv_image_set_src(ui_MP1I14, IMAGES_PATH "modeback-1.png");
        lv_obj_set_width(ui_MP1I14, LV_SIZE_CONTENT);  /// 1
        lv_obj_set_height(ui_MP1I14, LV_SIZE_CONTENT); /// 1

        if (Peripherals->gns == 1) {
            ui_MP1I[0] = ui_MP1I1;
            ui_MP1I[1] = ui_MP1I2;
            ui_MP1I[2] = ui_MP1I3;
            ui_MP1I[3] = ui_MP1I4;
            ui_MP1I[4] = ui_MP1I5;
            ui_MP1I[5] = ui_MP1I7;
            ui_MP1I[6] = ui_MP1I9;
            ui_MP1I[7] = ui_MP1I10;
            ui_MP1I[8] = ui_MP1I11;
            ui_MP1I[9] = ui_MP1I12;
            ui_MP1I[10] = ui_MP1I14;
        } else {
            ui_MP1I[0] = ui_MP1I1;
            ui_MP1I[1] = ui_MP1I2;
            ui_MP1I[2] = ui_MP1I3;
            ui_MP1I[3] = ui_MP1I5;
            ui_MP1I[4] = ui_MP1I7;
            ui_MP1I[5] = ui_MP1I9;
            ui_MP1I[6] = ui_MP1I10;
            ui_MP1I[7] = ui_MP1I11;
            ui_MP1I[8] = ui_MP1I12;
            ui_MP1I[9] = ui_MP1I14;
        }

        for (int i = 0; i < IMAGE_COUNT; i++) {
            lv_obj_set_style_image_recolor(ui_MP1I[i], lv_color_hex(0x37f6fa), LV_PART_MAIN);
        }

        lv_obj_add_event_cb(ui_MP1I1, ui_event_MP1I1, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I2, ui_event_MP1I2, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I3, ui_event_MP1I3, LV_EVENT_ALL, NULL);
        if (Peripherals->gns == 1) {
            lv_obj_add_event_cb(ui_MP1I4, ui_event_MP1I4, LV_EVENT_ALL, NULL);
        }
        lv_obj_add_event_cb(ui_MP1I5, ui_event_MP1I5, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I7, ui_event_MP1I7, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I9, ui_event_MP1I9, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I10, ui_event_MP1I10, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I11, ui_event_MP1I11, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I12, ui_event_MP1I12, LV_EVENT_ALL, NULL);
        lv_obj_add_event_cb(ui_MP1I14, ui_event_MP1I14, LV_EVENT_ALL, NULL);
    }
}

void
set_bad_point_th(NotifyBadPointTh_st* BadPointThreshold) {
    badPoint.threshold = BadPointThreshold->badPoint;
    badPoint.threshold_max = BadPointThreshold->badPoint_max;
    badPoint.threshold_min = BadPointThreshold->badPoint_min;
    // LV_LOG_USER("threshold_default = %u, threshold_max = %u, threshold_min = %u", badPoint.threshold,
    //             badPoint.threshold_max, badPoint.threshold_min);
}

void
set_bad_point_num(NotifyBadPointNum_st* BadPointNum) {
    badPoint.bpnum = BadPointNum->badPoint_num;
    lv_label_set_text_fmt(ui_comp_get_child(ui_MCP3P[0], UI_COMP_MCITEM_MCP2P1L2), "%u", badPoint.bpnum);
    //LV_LOG_USER("badPoint.bpnum = %u", badPoint.bpnum);
}

void
set_gps_index(NotifyGpsIndex_st* gpsIndex) {
    gpsMenu.mode.index = gpsIndex->gps_index;
    imageModeMenu.detectSwitch.index = !gpsIndex->targetRecognitionSwitch;
}

void
set_bty_info(NotifyBtyInfo_st* bty_info) {
    if (bty_info->type == 0) {
        // if (bty_info->bty < 10) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-10.png");
        // } else if (bty_info->bty > 10 && bty_info->bty < 20) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-9.png");
        // } else if (bty_info->bty > 20 && bty_info->bty < 30) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-8.png");
        // } else if (bty_info->bty > 30 && bty_info->bty < 40) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-7.png");
        // } else if (bty_info->bty > 40 && bty_info->bty < 50) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-6.png");
        // } else if (bty_info->bty > 50 && bty_info->bty < 60) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-5.png");
        // } else if (bty_info->bty > 60 && bty_info->bty < 70) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-4.png");
        // } else if (bty_info->bty > 70 && bty_info->bty < 80) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-3.png");
        // } else if (bty_info->bty > 80 && bty_info->bty < 90) {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-2.png");
        // } else {
        //     lv_image_set_src(ui_SI4, IMAGES_PATH "bty-1.png");
        // }
    } else if (bty_info->type == 1) {
        lv_obj_set_hidden(ui_Bty1, false);
        if (bty_info->bty < 10) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-10.png");
        } else if (bty_info->bty > 10 && bty_info->bty < 20) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-9.png");
        } else if (bty_info->bty > 20 && bty_info->bty < 30) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-8.png");
        } else if (bty_info->bty > 30 && bty_info->bty < 40) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-7.png");
        } else if (bty_info->bty > 40 && bty_info->bty < 50) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-6.png");
        } else if (bty_info->bty > 50 && bty_info->bty < 60) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-5.png");
        } else if (bty_info->bty > 60 && bty_info->bty < 70) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-4.png");
        } else if (bty_info->bty > 70 && bty_info->bty < 80) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-3.png");
        } else if (bty_info->bty > 80 && bty_info->bty < 90) {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-2.png");
        } else {
            lv_image_set_src(ui_B1I2, IMAGES_PATH "bty-1.png");
        }
    } else if (bty_info->type == 2) {
        lv_obj_set_hidden(ui_Bty2, false);
        if (bty_info->bty < 10) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-10.png");
        } else if (bty_info->bty > 10 && bty_info->bty < 20) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-9.png");
        } else if (bty_info->bty > 20 && bty_info->bty < 30) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-8.png");
        } else if (bty_info->bty > 30 && bty_info->bty < 40) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-7.png");
        } else if (bty_info->bty > 40 && bty_info->bty < 50) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-6.png");
        } else if (bty_info->bty > 50 && bty_info->bty < 60) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-5.png");
        } else if (bty_info->bty > 60 && bty_info->bty < 70) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-4.png");
        } else if (bty_info->bty > 70 && bty_info->bty < 80) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-3.png");
        } else if (bty_info->bty > 80 && bty_info->bty < 90) {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-2.png");
        } else {
            lv_image_set_src(ui_B2I2, IMAGES_PATH "bty-1.png");
        }
    }
}

void
set_button_status(NotifyButton_st* buttonData) {
    if (args.res_is_same != 1) {
        switch (buttonData->event.code) {
            case 4:
                if (buttonData->event.value == 1) {
                    lv_image_set_src(ui_Image6, IMAGES_PATH "imagePress-06.png");

                } else if (buttonData->event.value == 0) {
                    lv_image_set_src(ui_Image6, IMAGES_PATH "imageRelease-06.png");
                }
                break;
            case 0:
                if (buttonData->event.value == 1) {
                    lv_image_set_src(ui_Image4, IMAGES_PATH "imagePress-04.png");

                } else if (buttonData->event.value == 0) {
                    lv_image_set_src(ui_Image4, IMAGES_PATH "imageRelease-04.png");
                }
                break;
            case 1:
                if (buttonData->event.value == 1) {
                    lv_image_set_src(ui_Image5, IMAGES_PATH "imagePress-05.png");

                } else if (buttonData->event.value == 0) {
                    lv_image_set_src(ui_Image5, IMAGES_PATH "imageRelease-05.png");
                }
                break;
            case 2:
                if (buttonData->event.value == 1) {
                    lv_image_set_src(ui_Image3, IMAGES_PATH "imagePress-03.png");

                } else if (buttonData->event.value == 0) {
                    lv_image_set_src(ui_Image3, IMAGES_PATH "imageRelease-03.png");
                }
                break;
            case 6:
                if (buttonData->event.value == 1) {
                    lv_image_set_src(ui_Image1, IMAGES_PATH "imagePress-01.png");

                } else if (buttonData->event.value == 0) {
                    lv_image_set_src(ui_Image1, IMAGES_PATH "imageRelease-01.png");
                }
                break;
            case 3:
                if (buttonData->event.value == 1) {
                    lv_image_set_src(ui_Image2, IMAGES_PATH "imagePress-02.png");

                } else if (buttonData->event.value == 0) {
                    lv_image_set_src(ui_Image2, IMAGES_PATH "imageRelease-02.png");
                }
                break;
            default: break;
        }
    }
}

void
set_gimbal_status(NotifyGimbal_st* gimbal_info) {
    if (args.res_is_same != 1) {
        switch (gimbal_info->dir) {
            case 0:
                if (gimbal_info->status) {
                    lv_image_set_src(ui_Image12, IMAGES_PATH "terUpPress.png");
                } else {
                    lv_image_set_src(ui_Image12, IMAGES_PATH "terUpRelease.png");
                }
                break;
            case 1:
                if (gimbal_info->status) {
                    lv_image_set_src(ui_Image11, IMAGES_PATH "terDownPress.png");
                } else {
                    lv_image_set_src(ui_Image11, IMAGES_PATH "terDownRelease.png");
                }
                break;
            case 2:
                if (gimbal_info->status) {
                    lv_image_set_src(ui_Image8, IMAGES_PATH "terLeftPress.png");
                } else {
                    lv_image_set_src(ui_Image8, IMAGES_PATH "terLeftRelease.png");
                }
                break;
            case 3:
                if (gimbal_info->status) {
                    lv_image_set_src(ui_Image7, IMAGES_PATH "terRightPress.png");
                } else {
                    lv_image_set_src(ui_Image7, IMAGES_PATH "terRightRelease.png");
                }
                break;
            default: break;
        }
    }
}

void
set_oled_status(NotifyOLedIInfo_st* oled_info) {
    if (args.res_is_same != 1) {
        if (oled_info->status == 1) {
            lv_image_set_src(ui_Image9, IMAGES_PATH "status2.png");
            lv_image_set_src(ui_Image10, IMAGES_PATH "status2.png");
        } else if (oled_info->status == 0) {
            lv_image_set_src(ui_Image9, IMAGES_PATH "status1.png");
            lv_image_set_src(ui_Image10, IMAGES_PATH "status1.png");
        }
    }
}
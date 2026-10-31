//
// RG26C —— IPC 产品适配器
//
// 与 ZK1756 / BS7535 同构：共享 IPC 层负责协议解析、校验与队列，然后把语义事件
// 发到这里；控件名、页面、弹窗都属于产品，因此映射逻辑在本文件实现。
//
// 迁移状态（逐轮收敛，见 ui/product/README.md）：
//   已迁：COMPASS
//   待迁：其余事件仍由 ipc/recv.c 的原始报文接管处理，
//         interop.c 里按报文类型逐条让位给共享分发。
//

#include "ui_ipc_adapter.h"

#include "ui.h"
#include "ui/core/app_state.h"
#include "ui/ipc/media_response_port.h"
#include "ui/ipc/product_port.h"

#include "msgNotify.h"
#include "msgRes.h"
#include "ui_playlist.h"

/* ------------------------------------------------------------------ */
/* 媒体文件响应端口                                                    */
/* ------------------------------------------------------------------ */

/* 共享层已完成报文校验与变长条目步进，这里只把结果交给播放列表页。 */
static ROE_S32
rg26c_media_on_file_list(UiResponseGetMediaFileList* result, UiMediaFileInfo** file_info) {
    if (result == NULL || file_info == NULL) {
        return ROE_FAILURE;
    }
    play_list_display(result, (const UiMediaFileInfo* const*)file_info);
    return ROE_SUCCESS;
}

static ROE_S32
rg26c_media_on_delete(UiResponseDeleteMediaFile* result) {
    (void)result;
    set_del_ok();
    return ROE_SUCCESS;
}

static ROE_S32
rg26c_media_on_play(UiResponsePlayMediaFile* result) {
    (void)result;
    set_play_ok();
    return ROE_SUCCESS;
}

static ROE_S32
rg26c_media_on_stop(UiResponseStopMediaFilePlay* result) {
    (void)result;
    set_exit_play_ok();
    return ROE_SUCCESS;
}

static const ui_ipc_media_response_ops_t rg26c_media_ops = {
    .on_file_list = rg26c_media_on_file_list,
    .on_delete = rg26c_media_on_delete,
    .on_play = rg26c_media_on_play,
    .on_stop = rg26c_media_on_stop,
};

static ui_ipc_product_action_t
rg26c_product_event(ui_ipc_product_event_t event, const void* payload) {
    switch (event) {
        case UI_IPC_PRODUCT_EVENT_COMPASS: {
            const UiNotificationCompassData* compass = (const UiNotificationCompassData*)payload;
            if (compass == NULL) {
                break;
            }
            /* 共享层字段 yaw 即老协议的 azimuth，字节布局一致，只是命名不同。 */
            set_roll_angle(compass->roll);
            set_pitch_angle(compass->pitch);
            set_Azimuth_angle(compass->yaw);
            break;
        }

        case UI_IPC_PRODUCT_EVENT_CAPTURE_STATUS: {
            const UiNotificationCaptureStatus* status = (const UiNotificationCaptureStatus*)payload;
            if (status != NULL) {
                set_snap_data(status->action);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_RECORD_STATUS: {
            const UiNotificationRecordStatus* status = (const UiNotificationRecordStatus*)payload;
            if (status != NULL) {
                set_record_data(status->countUpTime);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_RANGEFINDER_STATUS: {
            const UiNotificationRangeFinderStatus* status = (const UiNotificationRangeFinderStatus*)payload;
            if (status != NULL) {
                set_range_status(status->state);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_VIDEO_ZOOM: {
            const UiNotificationVideoZoomInfo* zoom = (const UiNotificationVideoZoomInfo*)payload;
            if (zoom != NULL) {
                set_zoom_data(zoom);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_BAD_PIXEL_THRESHOLD: {
            const UiNotificationInfraredBadPixelThreshold* threshold =
                (const UiNotificationInfraredBadPixelThreshold*)payload;
            if (threshold != NULL) {
                set_bad_point_th(threshold);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_BAD_PIXEL_COUNT: {
            const UiNotificationInfraredBadPixelCount* count = (const UiNotificationInfraredBadPixelCount*)payload;
            if (count != NULL) {
                set_bad_point_num(count);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_DIALOG_DISPLAY: {
            const UiNotificationDialogBoxDisplay* dialog = (const UiNotificationDialogBoxDisplay*)payload;
            if (dialog != NULL) {
                set_DialogBox_data(dialog);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_MAIN_MENU_OPERATE: {
            const UiNotificationMainMenuOperate* menu = (const UiNotificationMainMenuOperate*)payload;
            if (menu != NULL) {
                set_menu_display(menu);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_KEY_EVENT: {
            const UiNotificationKeyEventInfo* key = (const UiNotificationKeyEventInfo*)payload;
            if (key != NULL) {
                /* 与迁移前一致：按 inMenu 二选一，不是两条都走。
                 *   inMenu == 1：按键进入界面导航，注入给 LVGL 焦点系统；
                 *   否则：只更新屏幕上的按键按下/释放图标，不移动焦点。
                 * 迁移时误写成两条都调用，导致非菜单态的按键也会移动焦点。 */
                if (key->inMenu == 1) {
                    set_button_data(key->keyCode, key->keyEvent);
                } else {
                    set_button_status(key);
                }
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_RANGE_DATA: {
            const UiNotificationRangeData* range = (const UiNotificationRangeData*)payload;
            if (range != NULL) {
                set_range_data(range);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_INITIAL_DECLINATION: {
            /* 载荷是共享层算好的 app_magnetic_t，value_deg 就是原始角度值。 */
            const app_magnetic_t* magnetic = (const app_magnetic_t*)payload;
            if (magnetic != NULL) {
                set_Magnetic(magnetic->value_deg);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_OBSERVE_MODE: {
            const UiNotificationObserveMode* observe = (const UiNotificationObserveMode*)payload;
            if (observe != NULL) {
                set_curmode(observe->mainScreenMode);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_RANGE_COUNTDOWN: {
            const UiNotificationRangeCountdown* countdown = (const UiNotificationRangeCountdown*)payload;
            if (countdown != NULL) {
                set_range_countdown(countdown->countDown);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_RESOURCE_PATH: {
            /* 载荷是共享层已经解析好的资源目录（不带 A: 盘符）。
             * thumbnail 是相对 album 的子路径，缩略图目录必须两者拼起来，
             * 只取 thumbnail 在真机上会落到工作目录，缩略图永远找不到。 */
            const app_resource_paths_t* paths = (const app_resource_paths_t*)payload;
            if (paths != NULL) {
                /* 老接口形参是 ROE_CHAR*，指向的内容只读不写。 */
                set_path_data((ROE_CHAR*)paths->album);
                set_thumbnail_dir(paths->album, paths->thumbnail);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_CALIBRATION_SCORE: {
            const UiNotificationCompassCalibrationScore* score =
                (const UiNotificationCompassCalibrationScore*)payload;
            if (score != NULL) {
                set_calibration_info(score);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_PANTILT_OPERATE: {
            const UiNotificationPanTiltOperateInfo* gimbal = (const UiNotificationPanTiltOperateInfo*)payload;
            if (gimbal != NULL) {
                set_gimbal_status(gimbal);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_PANTILT_H_RUNNING: {
            const UiNotificationPanTiltHorizontalRunningStatus* run =
                (const UiNotificationPanTiltHorizontalRunningStatus*)payload;
            if (run != NULL) {
                set_pantiltHorizontalRun_data(run);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_PANTILT_V_RUNNING: {
            const UiNotificationPanTiltVerticalRunningStatus* run =
                (const UiNotificationPanTiltVerticalRunningStatus*)payload;
            if (run != NULL) {
                set_pantiltVerticalRun_data(run);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_MAIN_DISPLAY_STATUS: {
            const UiNotificationMainDisplayStatus* display = (const UiNotificationMainDisplayStatus*)payload;
            if (display != NULL) {
                set_oled_status(display);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_BATTERY_INFO: {
            const UiNotificationPeripheralBatteryInfo* battery = (const UiNotificationPeripheralBatteryInfo*)payload;
            if (battery != NULL) {
                set_bty_info(battery);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_DEVICE_INIT_CONFIG: {
            const UiNotificationDeviceInitConfig* config = (const UiNotificationDeviceInitConfig*)payload;
            if (config != NULL) {
                set_gps_index(config);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_WIFI_INFO: {
            const ui_ipc_wifi_info_t* wifi = (const ui_ipc_wifi_info_t*)payload;
            if (wifi != NULL) {
                /* 老接口收的是三段字符串数组：ssid / 密码 / 视频地址。 */
                ROE_S8* info[3] = {
                    (ROE_S8*)wifi->ssid,
                    (ROE_S8*)wifi->password,
                    (ROE_S8*)wifi->video_url,
                };
                set_wifi_info(info);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_APP_VERSION: {
            const char* version = (const char*)payload;
            if (version != NULL) {
                set_version_info((const ROE_S8*)version);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_RESET_RESULT: {
            const UiResponseRestoreFactory* response = (const UiResponseRestoreFactory*)payload;
            if (response != NULL) {
                set_reset_res((ROE_S8)response->result);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_FORMAT_RESULT: {
            const UiResponseFormatDisk* response = (const UiResponseFormatDisk*)payload;
            if (response != NULL) {
                set_format_res((ROE_S8)response->result);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_WIFI_SWITCH_RESULT: {
            const UiResponseAdjustWifiSwitch* response = (const UiResponseAdjustWifiSwitch*)payload;
            if (response != NULL) {
                set_wifi_switch((ROE_S8)response->result);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_RANGE_FINDER_OPERATE: {
            /* 老接口无参数，只按响应刷新测距开关提示。 */
            set_range_power();
            break;
        }

        case UI_IPC_PRODUCT_EVENT_DEVICE_ABILITY: {
            const UiNotificationDeviceAbility* ability = (const UiNotificationDeviceAbility*)payload;
            if (ability != NULL) {
                set_perpheral_data(ability);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_PSEUDOCOLOR_RESULT: {
            const UiResponseAdjustInfraredPseudoColor* response =
                (const UiResponseAdjustInfraredPseudoColor*)payload;
            if (response != NULL) {
                set_PseudcolorModeAdjust((ROE_S8)response->result);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_SELF_TEST: {
            const UiNotificationPeripheralSelfTestInfo* selftest =
                (const UiNotificationPeripheralSelfTestInfo*)payload;
            if (selftest != NULL) {
                set_self_data(selftest);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_PERIPHERAL_REALTIME: {
            const UiNotificationPeripheralRealTimeInfo* realtime =
                (const UiNotificationPeripheralRealTimeInfo*)payload;
            if (realtime != NULL) {
                set_state_data(realtime);
            }
            break;
        }

        case UI_IPC_PRODUCT_EVENT_GNSS: {
            const UiNotificationGnssData* gnss = (const UiNotificationGnssData*)payload;
            if (gnss != NULL) {
                set_gnss_data(gnss);
            }
            break;
        }

        default:
            break;
    }

    return UI_IPC_PRODUCT_ACTION_NONE;
}

void
ui_ipc_adapter_init(void) {
    ui_ipc_product_port_register(rg26c_product_event);
    /* 媒体列表 / 删除 / 播放 / 停止：共享层校验完交给播放列表页。 */
    ui_ipc_media_response_register(&rg26c_media_ops);
}

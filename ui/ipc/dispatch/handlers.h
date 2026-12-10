/*
 * 【派发层｜回调契约】IPC 链路的最后一跳：dispatcher 在 UI 线程按消息号
 * 查本表并调用产品注册的回调（收包 -> 校验 -> 解码 -> 派发 -> [本表] -> 业务）。
 * 回调参数约定：
 *   - ctx：注册时传入的 user_ctx 原样透传（通常是产品状态对象）；
 *   - msg/res：定长报文指向 pop 到 ui_ipc_process_pending_events 栈上的局部副本
 *     （非队列内部槽位），变长报文指向 dispatcher 栈上的解码 DTO——两者都只在
 *     回调期间有效，需保留必须拷贝；
 *   - 失败响应（result != 0）同样会回调，由业务层决定如何呈现错误；
 *   - 重入约定：回调内可调用 ui_ipc_send_xxx 发请求，禁止递归调用
 *     ui_ipc_process_pending_events。
 */
#ifndef UI_IPC_DISPATCH_HANDLERS_H
#define UI_IPC_DISPATCH_HANDLERS_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_responses.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 统一强类型按需订阅表：
 *   - 涵盖 9341 协议全部 40 条通知与全部 95 条响应。
 *   - 产品在启动时零初始化本结构体，仅填充本产品用到的回调槽位；
 *     未订阅的槽位（NULL）在收到消息时安全静默跳过，零业务侵入。
 */
typedef struct {
    struct {
        /* 系统 */
        void (*on_device_init_config)(void * ctx, const UiNotificationDeviceInitConfig * msg);
        void (*on_resource_path)(void * ctx, const ui_ipc_resource_paths_t * paths);
        void (*on_key_event)(void * ctx, const UiNotificationKeyEventInfo * msg);
        void (*on_main_menu_operate)(void * ctx, const UiNotificationMainMenuOperate * msg);
        void (*on_dialog_box_display)(void * ctx, const UiNotificationDialogBoxDisplay * msg);

        /* 分划板 */
        void (*on_reticle_overall)(void * ctx, const UiNotificationReticleOverallInfo * msg);
        void (*on_reticle_info_update)(void * ctx, const ui_ipc_reticle_update_t * update);

        /* 视频输出 */
        void (*on_osd_show_switch)(void * ctx, const UiNotificationOsdShowSwitch * msg);
        void (*on_main_display_status)(void * ctx, const UiNotificationMainDisplayStatus * msg);
        void (*on_video_zoom)(void * ctx, const UiNotificationVideoZoomInfo * msg);
        void (*on_video_freezing)(void * ctx, const UiNotificationVideoOutputFreezing * msg);
        void (*on_video_mirror_flip)(void * ctx, const UiNotificationVideoOutputMirrorFlip * msg);
        void (*on_video_rotating)(void * ctx, const UiNotificationVideoOutputRotating * msg);

        /* 视频输入 */
        void (*on_video_input_device_status)(void * ctx, const UiNotificationVideoInputDeviceStatus * msg);
        void (*on_observe_mode)(void * ctx, const UiNotificationObserveMode * msg);
        void (*on_infrared_pseudo_color)(void * ctx, const UiNotificationInfraredPseudoColorMode * msg);

        /* 媒体文件 */
        void (*on_capture_status)(void * ctx, const UiNotificationCaptureStatus * msg);
        void (*on_record_status)(void * ctx, const UiNotificationRecordStatus * msg);
        void (*on_media_play_operate)(void * ctx, const UiNotificationMediaFilePlayOperate * msg);

        /* 外设通用 */
        void (*on_device_ability)(void * ctx, const UiNotificationDeviceAbility * msg);
        void (*on_device_status)(void * ctx, const UiNotificationDeviceStatus * msg);
        void (*on_self_test)(void * ctx, const UiNotificationPeripheralSelfTestInfo * msg);
        void (*on_peripheral_realtime)(void * ctx, const UiNotificationPeripheralRealTimeInfo * msg);
        void (*on_battery_info)(void * ctx, const UiNotificationPeripheralBatteryInfo * msg);

        /* 可见光 / 红外模组 */
        void (*on_auxiliary_lighting)(void * ctx, const UiNotificationAuxiliaryLighting * msg);
        void (*on_bad_pixel_threshold)(void * ctx, const UiNotificationInfraredBadPixelThreshold * msg);
        void (*on_bad_pixel_count)(void * ctx, const UiNotificationInfraredBadPixelCount * msg);
        void (*on_hot_pixel_correction)(void * ctx, const UiNotificationInfraredHotPixelRepairCorrection * msg);

        /* 罗盘 / GNSS / 测距 / 云台 */
        void (*on_compass_data)(void * ctx, const UiNotificationCompassData * msg);
        void (*on_magnetic_declination)(void * ctx, const UiNotificationInitialMagneticDeclination * msg);
        void (*on_compass_calibration_score)(void * ctx, const UiNotificationCompassCalibrationScore * msg);
        void (*on_gnss_data)(void * ctx, const UiNotificationGnssData * msg);
        void (*on_range_finder_status)(void * ctx, const UiNotificationRangeFinderStatus * msg);
        void (*on_range_data)(void * ctx, const UiNotificationRangeData * msg);
        void (*on_range_countdown)(void * ctx, const UiNotificationRangeCountdown * msg);
        void (*on_pantilt_h_angle)(void * ctx, const UiNotificationPanTiltHorizontalAngle * msg);
        void (*on_pantilt_v_angle)(void * ctx, const UiNotificationPanTiltVerticalAngle * msg);
        void (*on_pantilt_h_running)(void * ctx, const UiNotificationPanTiltHorizontalRunningStatus * msg);
        void (*on_pantilt_v_running)(void * ctx, const UiNotificationPanTiltVerticalRunningStatus * msg);
        void (*on_pantilt_operate)(void * ctx, const UiNotificationPanTiltOperateInfo * msg);
    } notify;

    struct {
        /* 系统 */
        void (*on_register)(void * ctx, const UiResponseRegister * res);
        void (*on_shutdown)(void * ctx, const UiResponseShutdown * res);
        void (*on_get_app_version)(void * ctx, const ui_ipc_version_info_t * info);
        void (*on_set_system_time)(void * ctx, const UiResponseSetSystemTime * res);
        void (*on_format_disk)(void * ctx, const UiResponseFormatDisk * res);
        void (*on_restore_factory)(void * ctx, const UiResponseRestoreFactory * res);
        void (*on_save_language_config)(void * ctx, const UiResponseSaveLanguageConfig * res);
        void (*on_get_user_common_config)(void * ctx, const UiResponseGetUserCommonConfig * res);
        void (*on_set_user_common_config)(void * ctx, const UiResponseSetUserCommonConfig * res);
        void (*on_get_user_media_config)(void * ctx, const UiResponseGetUserMediaConfig * res);
        void (*on_set_user_media_config)(void * ctx, const UiResponseSetUserMediaConfig * res);
        void (*on_exit_menu)(void * ctx, const UiResponseExitMenu * res);
        void (*on_exit_dialog_box)(void * ctx, const UiResponseExitDialogBox * res);

        /* 分划板 */
        void (*on_set_reticle_common_config)(void * ctx, const UiResponseSetReticleCommonConfig * res);
        void (*on_weapon_set_reticle_style)(void * ctx, const UiResponseWeaponSetReticleStyle * res);
        void (*on_weapon_set_reticle_color)(void * ctx, const UiResponseWeaponSetReticleColor * res);
        void (*on_weapon_set_reticle_brightness)(void * ctx, const UiResponseWeaponSetReticleBrightness * res);
        void (*on_weapon_save_config)(void * ctx, const UiResponseWeaponSaveConfig * res);
        void (*on_weapon_mark_config_operate)(void * ctx, const UiResponseWeaponMarkConfigOperate * res);
        void (*on_weapon_set_default_shoot_distance)(void * ctx, const UiResponseWeaponSetDefaultShootDistance * res);
        void (*on_weapon_operate_shoot_distance)(void * ctx, const UiResponseWeaponOperateShootDistance * res);
        void (*on_weapon_set_shoot_position)(void * ctx, const UiResponseWeaponSetShootPosition * res);
        void (*on_weapon_set_shoot_zero)(void * ctx, const UiResponseWeaponSetShootZero * res);

        /* 视频输出与输入 */
        void (*on_get_video_output_para)(void * ctx, const UiResponseGetVideoOutputParameters * res);
        void (*on_main_display_brightness)(void * ctx, const UiResponseAdjustMainDisplayBrightness * res);
        void (*on_main_display_contrast)(void * ctx, const UiResponseAdjustMainDisplayContrast * res);
        void (*on_extend_display_switch)(void * ctx, const UiResponseAdjustExtendDisplaySwitch * res);
        void (*on_pip_switch)(void * ctx, const UiResponseAdjustPipSwitch * res);
        void (*on_video_zoom)(void * ctx, const UiResponseAdjustVideoZoom * res);
        void (*on_video_freeze)(void * ctx, const UiResponseFreezeVideoInput * res);
        void (*on_recognition_switch)(void * ctx, const UiResponseAdjustRecognitionSwitch * res);
        void (*on_get_video_input_para)(void * ctx, const UiResponseGetVideoInputParameters * res);
        void (*on_main_observe_mode)(void * ctx, const UiResponseSwitchMainObserveMode * res);
        void (*on_pip_observe_mode)(void * ctx, const UiResponseSwitchPipObserveMode * res);
        void (*on_get_camera_para)(void * ctx, const UiResponseGetVideoInputCameraParameters * res);
        void (*on_day_night)(void * ctx, const UiResponseAdjustDayNight * res);
        void (*on_camera_brightness)(void * ctx, const UiResponseAdjustCameraBrightness * res);
        void (*on_camera_contrast)(void * ctx, const UiResponseAdjustCameraContrast * res);
        void (*on_camera_saturation)(void * ctx, const UiResponseAdjustCameraSaturation * res);
        void (*on_camera_hue)(void * ctx, const UiResponseAdjustCameraHue * res);
        void (*on_fog_switch)(void * ctx, const UiResponseAdjustFogSwitch * res);
        void (*on_fog_intensity)(void * ctx, const UiResponseAdjustFogIntensity * res);
        void (*on_camera_exposure)(void * ctx, const UiResponseAdjustCameraExposure * res);
        void (*on_get_camera_exposure_info)(void * ctx, const UiResponseGetCameraExposureInfo * res);
        void (*on_camera_image_enhance)(void * ctx, const UiResponseAdjustCameraImageEnhance * res);
        void (*on_get_low_light_para)(void * ctx, const UiResponseGetVideoInputLowLightParameters * res);
        void (*on_get_infrared_para)(void * ctx, const UiResponseGetVideoInputInfraredParameters * res);
        void (*on_infrared_pseudo_color)(void * ctx, const UiResponseAdjustInfraredPseudoColor * res);
        void (*on_infrared_brightness)(void * ctx, const UiResponseAdjustInfraredBrightness * res);
        void (*on_infrared_contrast)(void * ctx, const UiResponseAdjustInfraredContrast * res);
        void (*on_infrared_enhance_image)(void * ctx, const UiResponseInfraredEnhanceImage * res);
        void (*on_infrared_scenario_mode)(void * ctx, const UiResponseInfraredScenarioMode * res);
        void (*on_infrared_hotspot_tracking)(void * ctx, const UiResponseInfraredHotspotTrackingSwitch * res);
        void (*on_get_remote_video_para)(void * ctx, const UiResponseGetVideoInputRemoteParameters * res);
        void (*on_get_audio_para)(void * ctx, const UiResponseGetAudioParameters * res);

        /* 媒体文件 */
        void (*on_capture_media)(void * ctx, const UiResponseCaptureMediaFile * res);
        void (*on_record_media)(void * ctx, const UiResponseRecordMediaFile * res);
        void (*on_get_media_list)(void * ctx, const ui_ipc_media_list_t * list);
        void (*on_exit_playback_list)(void * ctx, const UiResponseExitPlaybackList * res);
        void (*on_delete_media)(void * ctx, const UiResponseDeleteMediaFile * res);
        void (*on_play_media)(void * ctx, const UiResponsePlayMediaFile * res);
        void (*on_play_adjacent_media)(void * ctx, const UiResponsePlayAdjacentMediaFile * res);
        void (*on_stop_media_play)(void * ctx, const UiResponseStopMediaFilePlay * res);

        /* 外设与网络/红外/罗盘/GNSS/测距/云台 */
        void (*on_get_usb_para)(void * ctx, const UiResponseGetPeripheralUsbParameters * res);
        void (*on_get_network_para)(void * ctx, const UiResponseGetPeripheralNetworkParameters * res);
        void (*on_wifi_switch)(void * ctx, const UiResponseAdjustWifiSwitch * res);
        void (*on_get_wifi_info)(void * ctx, const ui_ipc_wifi_info_t * info);
        void (*on_bluetooth_switch)(void * ctx, const UiResponseAdjustBluetoothSwitch * res);
        void (*on_star_flash_switch)(void * ctx, const UiResponseAdjustStarFlashSwitch * res);
        void (*on_get_camera_module_para)(void * ctx, const UiResponseGetPeripheralCameraModuleParameters * res);
        void (*on_get_low_light_module_para)(void * ctx, const UiResponseGetPeripheralLowLightModuleParameters * res);
        void (*on_get_infrared_module_para)(void * ctx, const UiResponseGetPeripheralInfraredModuleParameters * res);
        void (*on_infrared_manual_remove_bad_pixel)(void * ctx, const UiResponseInfraredManualRemoveBadPixel * res);
        void (*on_infrared_set_bad_pixel_threshold)(void * ctx, const UiResponseInfraredSetBadPixelThreshold * res);
        void (*on_infrared_bad_pixel_operate)(void * ctx, const UiResponseInfraredBadPixelOperate * res);
        void (*on_infrared_hot_pixel_repair)(void * ctx, const UiResponseInfraredHotPixelRepair * res);
        void (*on_infrared_sd_nuc)(void * ctx, const UiResponseInfraredSdNuc * res);
        void (*on_get_remote_module_para)(void * ctx, const UiResponseGetPeripheralRemoteVideoModuleParameters * res);
        void (*on_get_compass_para)(void * ctx, const UiResponseGetPeripheralCompassParameters * res);
        void (*on_compass_switch)(void * ctx, const UiResponseAdjustCompassSwitch * res);
        void (*on_set_compass_declination)(void * ctx, const UiResponseSetCompassDeclination * res);
        void (*on_save_compass_config)(void * ctx, const UiResponseSaveCompassConfig * res);
        void (*on_start_compass_calibration)(void * ctx, const UiResponseStartCompassCalibration * res);
        void (*on_stop_compass_calibration)(void * ctx, const UiResponseStopCompassCalibration * res);
        void (*on_get_gnss_para)(void * ctx, const UiResponseGetPeripheralGnssParameters * res);
        void (*on_gnss_switch)(void * ctx, const UiResponseAdjustGnssSwitch * res);
        void (*on_gnss_system)(void * ctx, const UiResponseAdjustGnssSystem * res);
        void (*on_coordinate_system)(void * ctx, const UiResponseAdjustCoordinateSystem * res);
        void (*on_get_range_finder_para)(void * ctx, const UiResponseGetPeripheralRangeFinderParameters * res);
        void (*on_range_finder_operate)(void * ctx, const UiResponseRangeFinderOperate * res);
        void (*on_range_frequency)(void * ctx, const UiResponseAdjustRangeFrequency * res);
        void (*on_range_duration)(void * ctx, const UiResponseAdjustRangeDuration * res);
        void (*on_get_pantilt_para)(void * ctx, const UiResponseGetPeripheralPanTiltParameters * res);
        void (*on_pantilt_move_control)(void * ctx, const UiResponsePanTiltMoveControl * res);
        void (*on_pantilt_speed_control)(void * ctx, const UiResponsePanTiltSpeedControl * res);
    } response;
} ui_ipc_handlers_t;

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_DISPATCH_HANDLERS_H */

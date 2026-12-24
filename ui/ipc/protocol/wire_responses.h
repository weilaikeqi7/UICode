/*
 * 【协议层｜入站响应载荷】数据流向：transport 收包 -> validator 按本文件
 * sizeof 校验长度 -> dispatch 强转为本文件结构体 -> 业务回调（变长的先经 codec 解码）。
 *
 * 与对端固件的对应约束：
 *   - 响应与请求共用同一 0x03xxxxxx 消息号（见 protocol.h），UI 只收不发；
 *   - 每个结构体都以内嵌 18B UiIpcMessageHeader 开头，随后通常是
 *     1B result（0=成功，非 0 失败但仍会回调业务层）。三个例外需注意：
 *       UiResponseRecordMediaFile：recordSwitch 在 result 之前；
 *       UiResponsePanTiltMoveControl/SpeedControl：result 在末尾；
 *       UiResponseRangeFinderOperate：result 为有符号 ROE_S8（负值错误码）；
 *   - pack(1) + 主机字节序（小端），布局即线上字节流，尺寸由
 *     protocol_static_asserts.h 编译期锁死；
 *   - 变长字符串/条目的长度前缀均含结尾 '\0'（与组帧器约定一致），
 *     柔性数组成员 sizeof 不计入，校验时按"定长头 + 变长尾"精确核长。
 */
#ifndef UI_IPC_PROTOCOL_WIRE_RESPONSES_H
#define UI_IPC_PROTOCOL_WIRE_RESPONSES_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

#pragma pack(push, 1)

/* 4.1.1 注册/注销 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseRegister;

/* 4.1.2 关机 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseShutdown;

/* 4.1.3 版本信息获取（变长）：version 为长度前缀字符串，
 * 由 ui_ipc_decode_version_info 解码为 ui_ipc_version_info_t 后回调。
 * 注意：即使 result != 0，变长尾段仍须满足合法长度编码，否则校验层会整帧丢弃。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             versionLength;
    ROE_U8             version[];
} UiResponseGetAppVersion;

/* 4.1.4 系统时间设置 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseSetSystemTime;

/* 4.1.5 磁盘格式化 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseFormatDisk;

/* 4.2.1 恢复出厂设置 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseRestoreFactory;

/* 4.2.2 保存语言配置 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseSaveLanguageConfig;

/* 4.2.3 用户通用配置获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             showDateTime;
    ROE_U16            standbyTimeout;
    ROE_U16            shutdownTimeout;
    ROE_U8             distanceUnit;
    ROE_U8             batteryLevel;
} UiResponseGetUserCommonConfig;

/* 4.2.4 用户通用配置修改 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             showDateTime;
    ROE_U16            standbyTimeout;
    ROE_U16            shutdownTimeout;
    ROE_U8             distanceUnit;
    ROE_U8             batteryLevel;
} UiResponseSetUserCommonConfig;

/* 4.2.5 用户媒体配置获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             burstCount;
    ROE_U16            maxRecordDuration;
    ROE_U8             recoilPreRecordSwitch;
    ROE_U16            recoilPreRecordDuration;
    ROE_U8             micSwitch;
} UiResponseGetUserMediaConfig;

/* 4.2.6 用户媒体配置修改 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             burstCount;
    ROE_U16            maxRecordDuration;
    ROE_U8             recoilPreRecordSwitch;
    ROE_U16            recoilPreRecordDuration;
    ROE_U8             micSwitch;
} UiResponseSetUserMediaConfig;

/* 4.3.1 退出菜单模式 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseExitMenu;

/* 4.3.2 退出对话框 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseExitDialogBox;

/* 5.1.1 分划板通用配置修改 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             currentShowReticle;
    ROE_U8             currentRotateReticle;
    ROE_U8             currentBrightnessBall;
    ROE_U8             currentBallisticSolve;
} UiResponseSetReticleCommonConfig;

/*
 * 以下 5.1.2~5.1.10 武器/分划板响应索引约定：
 *   - defaultWeaponIndex、weaponIndex、reticleTypeIndex、reticleColorIndex、
 *     defaultDistanceIndex、distanceIndex 在协议侧均为 1-based（从 1 起算）；
 *   - videoChannel 为 0-based。
 */
/* 5.1.2 武器分划板类型设置 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             videoChannel;
    ROE_U8             weaponIndex;
    ROE_U8             reticleTypeIndex;
} UiResponseWeaponSetReticleStyle;

/* 5.1.3 武器分划板颜色设置 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             videoChannel;
    ROE_U8             weaponIndex;
    ROE_U8             reticleColorIndex;
} UiResponseWeaponSetReticleColor;

/* 5.1.4 武器分划板亮度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseWeaponSetReticleBrightness;

/* 5.1.5 武器配置保存 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseWeaponSaveConfig;

/* 5.1.6 武器型号配置操作：固件回带整套武器配置快照。
 * shootDistances 为定长 20 槽数组，有效个数以 shootDistanceCount 为准，
 * 尾部槽位内容无意义；defaultWeaponIndex 是固件保存的默认武器，
 * weaponIndex 是本次操作针对的武器。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             videoChannel;
    ROE_U8             defaultWeaponIndex;
    ROE_U8             weaponIndex;
    ROE_U8             reticleTypeIndex;
    ROE_U8             reticleColorIndex;
    ROE_U8             shootDistanceCount;
    ROE_U8             defaultDistanceIndex;
    ROE_U16            shootDistances[20];
} UiResponseWeaponMarkConfigOperate;

/* 5.1.7 武器默认射击距离设置：absX/absY 为绝对零位偏移、relX/relY 为
 * 相对零位偏移（5.1.8~5.1.10 各响应中的同名字段含义相同），
 * 校枪界面据此绘制分划落点。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             videoChannel;
    ROE_U8             weaponIndex;
    ROE_U8             defaultDistanceIndex;
    ROE_U16            defaultDistance;
    ROE_S16            defaultAbsX;
    ROE_S16            defaultAbsY;
    ROE_S16            defaultRelX;
    ROE_S16            defaultRelY;
} UiResponseWeaponSetDefaultShootDistance;

/* 5.1.8 武器射击距离操作 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             videoChannel;
    ROE_U8             weaponIndex;
    ROE_U8             distanceIndex;
    ROE_U16            distanceValue;
    ROE_S16            absX;
    ROE_S16            absY;
    ROE_S16            relX;
    ROE_S16            relY;
    ROE_U8             shootDistanceCount;
    ROE_U8             defaultDistanceIndex;
    ROE_U16            shootDistances[20];
} UiResponseWeaponOperateShootDistance;

/* 5.1.9 武器射击位置设置 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             videoChannel;
    ROE_U8             weaponIndex;
    ROE_U8             distanceIndex;
    ROE_U16            distanceValue;
    ROE_S16            absX;
    ROE_S16            absY;
    ROE_S16            relX;
    ROE_S16            relY;
} UiResponseWeaponSetShootPosition;

/* 5.1.10 武器射击零位设置 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             videoChannel;
    ROE_U8             weaponIndex;
    ROE_U8             distanceIndex;
    ROE_U16            distanceValue;
    ROE_S16            absX;
    ROE_S16            absY;
    ROE_S16            relX;
    ROE_S16            relY;
} UiResponseWeaponSetShootZero;

/* 6.1 视频输出显示设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetVideoOutputParameters;

/* 6.2 主显示亮度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustMainDisplayBrightness;

/* 6.3 主显示对比度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustMainDisplayContrast;

/* 6.4 扩展显示开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustExtendDisplaySwitch;

/* 6.5 画中画开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustPipSwitch;

/* 6.6 视频变倍 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustVideoZoom;

/* 6.7 视频画面冻结 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseFreezeVideoInput;

/* 6.8 目标识别开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustRecognitionSwitch;

/* 7.1.1 视频采集输入设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetVideoInputParameters;

/* 7.1.2 主画面观察模式切换 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseSwitchMainObserveMode;

/* 7.1.3 画中画观察模式切换 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseSwitchPipObserveMode;

/* 7.2.1 可见光设备参数获取：min/max 曝光时间（微秒）界定手动曝光
 * 滑条的取值范围，UI 据此约束 UiRequestAdjustCameraExposure。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U32            minExposureTimeUs;
    ROE_U32            maxExposureTimeUs;
} UiResponseGetVideoInputCameraParameters;

/* 7.2.2 日夜模式切换 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustDayNight;

/* 7.2.3 可见光亮度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustCameraBrightness;

/* 7.2.4 可见光对比度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustCameraContrast;

/* 7.2.5 可见光饱和度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustCameraSaturation;

/* 7.2.6 可见光色调调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustCameraHue;

/* 7.2.7 可见光透雾开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustFogSwitch;

/* 7.2.8 可见光透雾强度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustFogIntensity;

/* 7.2.9 可见光曝光调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustCameraExposure;

/* 7.2.10 可见光当前曝光信息获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             exposureType;          /* 0手动 1自动 */
    ROE_U8             exposureTimeType;      /* 0手动 1自动 */
    ROE_U8             ispDigitalGainType;    /* 0手动 1自动 */
    ROE_U8             sensorDigitalGainType; /* 0手动 1自动 */
    ROE_U8             sensorAnalogGainType;  /* 0手动 1自动 */
    ROE_U32            minExposureTimeUs;     /* 单位：微秒，0：无效 */
    ROE_U32            maxExposureTimeUs;     /* 单位：微秒，0：无效 */
    ROE_U32            exposureTimeUs;        /* 单位：微秒 */
    ROE_U8             ispDigitalGain;        /* 0-100 */
    ROE_U8             sensorDigitalGain;     /* 0-100 */
    ROE_U8             sensorAnalogGain;      /* 0-100 */
} UiResponseGetCameraExposureInfo;

/* 7.2.11 可见光图像增强调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustCameraImageEnhance;

/* 7.3.1 低照度设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetVideoInputLowLightParameters;

/* 7.4.1 红外设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             pseudoColorCount;
    ROE_U8             observeSceneCount; /* 旧固件可省略此字节，省略时按 0 处理。 */
} UiResponseGetVideoInputInfraredParameters;

/* 7.4.2 红外伪彩模式切换 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustInfraredPseudoColor;

/* 7.4.3 红外亮度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustInfraredBrightness;

/* 7.4.4 红外对比度调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustInfraredContrast;

/* 7.4.5 红外图像增强调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseInfraredEnhanceImage;

/* 7.4.6 红外场景模式切换 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseInfraredScenarioMode;

/* 7.4.7 红外热点追踪开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseInfraredHotspotTrackingSwitch;

/* 7.5.1 远程视频设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             pseudoColorCount;
} UiResponseGetVideoInputRemoteParameters;

/* 8.1.1 音频输入输出设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetAudioParameters;

/* 9.1 拍照 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseCaptureMediaFile;

/* 9.2 录制：注意字段顺序——recordSwitch（固件确认后的开关状态）在 result 之前，
 * 与其余响应的"result 紧跟 header"布局不同，勿按惯性排版。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             recordSwitch;
    ROE_U8             result;
} UiResponseRecordMediaFile;

/* 9.3 获取媒体文件列表（变长，全协议最大帧）：
 * totalCount 为满足条件的总条数（分页 UI 用），fileCount 为本页条数（≤12）；
 * fileData = fileCount 个 [UiMediaFileInfo(18B) + 变长文件名] 连续排列。
 * 满页 24 + 12*(18+33) = 636B，正是 MAX_ROE_IPC_DATA_LENGTH 的由来。
 * 注意：即使 result != 0，变长尾段仍须满足合法长度编码，否则校验层会整帧丢弃。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U32            totalCount;
    ROE_U8             fileCount;
    ROE_U8             fileData[];
} UiResponseGetMediaFileList;

/* 9.3 变长媒体条目头（18B，无 header，嵌在 fileData 中逐条排列）：
 * size 为文件字节数（S64 容纳大视频），nameLength 含结尾 '\0'（≤33）。 */
typedef struct {
    ROE_U8  type;       /* 0照片 1视频 2音频 */
    ROE_S64 size;
    ROE_S32 duration;   /* 单位：秒（照片为 0） */
    ROE_U32 createTime; /* Unix 时间戳（单位：秒） */
    ROE_U8  nameLength;
    ROE_U8  name[];
} UiMediaFileInfo;

/* 9.4 退出回放列表 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseExitPlaybackList;

/* 9.5 媒体文件删除 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseDeleteMediaFile;

/* 9.6 媒体文件播放 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponsePlayMediaFile;

/* 9.7 播放相邻媒体文件 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponsePlayAdjacentMediaFile;

/* 9.8 停止媒体文件播放 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseStopMediaFilePlay;

/* 10.1.1 USB 设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetPeripheralUsbParameters;

/* 10.2.1 网络设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetPeripheralNetworkParameters;

/* 10.2.2 WIFI 开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustWifiSwitch;

/* 10.2.3 WIFI 信息获取（变长）：wifiData 为 3 段长度前缀字符串，
 * 顺序固定 ssid/password/video_url（解码器按此硬编码顺序拆分）。
 * 注意：即使 result != 0，变长尾段仍须满足合法长度编码，否则校验层会整帧丢弃。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             wifiData[];
} UiResponseGetWifiInfo;

/* 10.2.4 蓝牙开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustBluetoothSwitch;

/* 10.2.5 星闪开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustStarFlashSwitch;

/* 10.3.1 可见光模组参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetPeripheralCameraModuleParameters;

/* 10.4.1 低照度模组参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetPeripheralLowLightModuleParameters;

/* 10.5.1 红外模组参数获取：supports* 为固件能力位（0/1），
 * UI 依此决定坏点校正/热像素修复等菜单项是否出现，避免下发固件不支持的操作。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             supportsManualNuc;
    ROE_U8             supportsAutoNuc;
    ROE_U8             supportsTwoPointNuc;
    ROE_U8             supportsManualBadPixelRemoval;
    ROE_U8             supportsAutoBadPixelRemoval;
    ROE_U8             supportsHotPixelRepair;
} UiResponseGetPeripheralInfraredModuleParameters;

/* 10.5.2 红外手动去坏点 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseInfraredManualRemoveBadPixel;

/* 10.5.3 设置红外坏点校正阈值 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseInfraredSetBadPixelThreshold;

/* 10.5.4 红外坏点校正操作 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             opType;
} UiResponseInfraredBadPixelOperate;

/* 10.5.5 红外热像素修复操作 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             opType;
} UiResponseInfraredHotPixelRepair;

/* 10.5.6 红外单点非均匀性校正 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseInfraredSdNuc;

/* 10.6.1 远程视频设备参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetPeripheralRemoteVideoModuleParameters;

/* 10.7.1 电子罗盘参数获取：supports* 能力位决定校准方式/评分/采样点数
 * 等校准 UI 选项是否可用。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
    ROE_U8             supportsManualCalibration;
    ROE_U8             supportsCalibrationEvaluation;
    ROE_U8             supportsSampleCountDuringCalibration;
} UiResponseGetPeripheralCompassParameters;

/* 10.7.2 电子罗盘开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustCompassSwitch;

/* 10.7.3 电子罗盘设置磁偏角 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseSetCompassDeclination;

/* 10.7.4 电子罗盘保存配置 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseSaveCompassConfig;

/* 10.7.5 电子罗盘开始校准 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseStartCompassCalibration;

/* 10.7.6 电子罗盘停止校准 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseStopCompassCalibration;

/* 10.8.1 卫星定位参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetPeripheralGnssParameters;

/* 10.8.2 卫星定位开关 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustGnssSwitch;

/* 10.8.3 卫星定位系统切换 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustGnssSystem;

/* 10.8.4 卫星定位坐标系切换 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustCoordinateSystem;

/* 10.9.1 测距机参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetPeripheralRangeFinderParameters;

/* 10.9.2 测距机操作（注意 result 为有符号 ROE_S8） */
typedef struct {
    UiIpcMessageHeader header;
    ROE_S8             result; /* 0成功 -1未开 -2正在测距 -3失败 */
} UiResponseRangeFinderOperate;

/* 10.9.3 测距频率调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustRangeFrequency;

/* 10.9.4 测距时长调节 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseAdjustRangeDuration;

/* 10.10.1 云台参数获取 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             result;
} UiResponseGetPeripheralPanTiltParameters;

/* 10.10.2 云台运动控制：先回显 direction/ctrlType，result 在末尾（非标准布局）。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             direction;
    ROE_U8             ctrlType;
    ROE_U8             result;
} UiResponsePanTiltMoveControl;

/* 10.10.3 云台运动速率调节：同 10.10.2，result 在末尾。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             direction;
    ROE_U8             ctrlType;
    ROE_U8             result;
} UiResponsePanTiltSpeedControl;

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_PROTOCOL_WIRE_RESPONSES_H */

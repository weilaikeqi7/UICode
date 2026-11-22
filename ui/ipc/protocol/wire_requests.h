#ifndef UI_IPC_PROTOCOL_WIRE_REQUESTS_H
#define UI_IPC_PROTOCOL_WIRE_REQUESTS_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 9341 协议出站请求定长/变长载荷（#pragma pack(1)）。
 * 无载荷请求在 request_list.h 中以 UI_REQ_EMPTY 声明，不再定义非标准空结构体。
 */
#pragma pack(push, 1)

/* 4.1.1 注册/注销 */
typedef struct {
    ROE_U8 reg; /* 0:注销 1:注册 */
} UiRequestRegister;

/* 4.1.4 系统时间设置 */
typedef struct {
    ROE_S16 year;
    ROE_S8  month;
    ROE_S8  day;
    ROE_S8  hour;
    ROE_S8  minute;
    ROE_S8  second;
} UiRequestSetSystemTime;

/* 4.2.2 保存语言配置 */
typedef struct {
    ROE_U8 langType;
} UiRequestSaveLanguageConfig;

/* 4.2.4 用户通用配置修改 */
typedef struct {
    ROE_U8  saveFlag;        /* 0不保存 1保存 */
    ROE_S8  showDateTime;    /* -1不修改 0隐藏 1显示 */
    ROE_S16 standbyTimeout;  /* -1不修改 0永不待机 单位秒 */
    ROE_S16 shutdownTimeout; /* -1不修改 0永不关机 单位秒 */
    ROE_S8  distanceUnit;    /* -1不修改 0米 1码 */
    ROE_S8  batteryLevel;
} UiRequestSetUserCommonConfig;

/* 4.2.6 用户媒体配置修改 */
typedef struct {
    ROE_U8  saveFlag;                /* 0不保存 1保存 */
    ROE_S8  burstCount;              /* -1不修改 0单拍 */
    ROE_S16 maxRecordDuration;       /* -1不修改 0无限制 单位秒 */
    ROE_S8  recoilPreRecordSwitch;   /* -1不修改 0关 1开 */
    ROE_S16 recoilPreRecordDuration; /* -1不修改 0不录制 单位秒 */
    ROE_S8  micSwitch;               /* -1不修改 0关 1开 */
} UiRequestSetUserMediaConfig;

/* 5.1.1 分划板通用配置修改 */
typedef struct {
    ROE_U8 saveFlag;
    ROE_S8 showReticle;
    ROE_S8 rotateReticle;
    ROE_S8 brightnessBall;
    ROE_S8 ballisticSolve;
} UiRequestSetReticleCommonConfig;

/* 5.1.2 武器分划板类型设置 */
typedef struct {
    ROE_U8 videoChannel;
    ROE_U8 weaponIndex;
    ROE_U8 reticleTypeIndex;
} UiRequestWeaponSetReticleStyle;

/* 5.1.3 武器分划板颜色设置 */
typedef struct {
    ROE_U8 videoChannel;
    ROE_U8 weaponIndex;
    ROE_U8 reticleColorIndex;
} UiRequestWeaponSetReticleColor;

/* 5.1.4 武器分划板亮度调节 */
typedef struct {
    ROE_U8 brightness;
} UiRequestWeaponSetReticleBrightness;

/* 5.1.6 武器型号配置操作 */
typedef struct {
    ROE_U8 videoChannel;
    ROE_U8 weaponIndex;
    ROE_U8 opType; /* 0查询 1设置当前武器 2重置 */
} UiRequestWeaponMarkConfigOperate;

/* 5.1.7 武器默认射击距离设置 */
typedef struct {
    ROE_U8 videoChannel;
    ROE_U8 weaponIndex;
    ROE_U8 defaultDistanceIndex;
} UiRequestWeaponSetDefaultShootDistance;

/* 5.1.8 武器射击距离操作 */
typedef struct {
    ROE_U8  videoChannel;
    ROE_U8  weaponIndex;
    ROE_U8  distanceIndex;
    ROE_U16 distanceValue;
    ROE_U8  opType; /* 0查询 1新增 2删除 3修改 */
    ROE_U8  syncMoveReticle;
} UiRequestWeaponOperateShootDistance;

/* 5.1.9 武器射击位置设置 */
typedef struct {
    ROE_U8 videoChannel;
    ROE_U8 weaponIndex;
    ROE_U8 distanceIndex;
    ROE_S8 moveDir; /* 0上 1下 2左 3右 */
} UiRequestWeaponSetShootPosition;

/* 5.1.10 武器射击零位设置 */
typedef struct {
    ROE_U8 videoChannel;
    ROE_U8 weaponIndex;
    ROE_U8 distanceIndex;
    ROE_U8 zeroType; /* 0相对 1绝对 */
} UiRequestWeaponSetShootZero;

/* 6.2 主显示亮度调节 */
typedef struct {
    ROE_U8 brightness;
} UiRequestAdjustMainDisplayBrightness;

/* 6.3 主显示对比度调节 */
typedef struct {
    ROE_U8 contrast;
} UiRequestAdjustMainDisplayContrast;

/* 6.4 扩展显示开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustExtendDisplaySwitch;

/* 6.5 画中画开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustPipSwitch;

/* 6.6 视频变倍 */
typedef struct {
    ROE_U8 direction; /* 0反向 1正向 */
} UiRequestAdjustVideoZoom;

/* 6.7 视频画面冻结 */
typedef struct {
    ROE_U8 freeze; /* 0解冻 1冻结 */
} UiRequestFreezeVideoInput;

/* 6.8 目标识别开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustRecognitionSwitch;

/* 7.1.2 主画面观察模式切换 */
typedef struct {
    ROE_U8 mainObserveMode; /* 0白光 1红外 2融合 */
} UiRequestSwitchMainObserveMode;

/* 7.1.3 画中画观察模式切换 */
typedef struct {
    ROE_U8 pipObserveMode;
} UiRequestSwitchPipObserveMode;

/* 7.2.2 日夜模式切换 */
typedef struct {
    ROE_U8 mode; /* 0日 1夜 */
} UiRequestAdjustDayNight;

/* 7.2.3 可见光亮度调节 */
typedef struct {
    ROE_U8 brightness;
} UiRequestAdjustCameraBrightness;

/* 7.2.4 可见光对比度调节 */
typedef struct {
    ROE_U8 contrast;
} UiRequestAdjustCameraContrast;

/* 7.2.5 可见光饱和度调节 */
typedef struct {
    ROE_U8 saturation;
} UiRequestAdjustCameraSaturation;

/* 7.2.6 可见光色调调节 */
typedef struct {
    ROE_U8 hue;
} UiRequestAdjustCameraHue;

/* 7.2.7 可见光透雾开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustFogSwitch;

/* 7.2.8 可见光透雾强度调节 */
typedef struct {
    ROE_U8 intensity;
} UiRequestAdjustFogIntensity;

/* 7.2.9 可见光曝光调节 */
typedef struct {
    ROE_U8  exposureType; /* 0手动 1自动 */
    ROE_U32 exposureTimeUs;
    ROE_U8  manualIspDigitalGain;
    ROE_U8  manualSensorDigitalGain;
    ROE_U8  manualSensorAnalogGain;
} UiRequestAdjustCameraExposure;

/* 7.4.2 红外伪彩模式切换 */
typedef struct {
    ROE_U8 mode; /* 0-7 */
} UiRequestAdjustInfraredPseudoColor;

/* 7.4.3 红外亮度调节 */
typedef struct {
    ROE_U8 brightness;
} UiRequestAdjustInfraredBrightness;

/* 7.4.4 红外对比度调节 */
typedef struct {
    ROE_U8 contrast;
} UiRequestAdjustInfraredContrast;

/* 7.4.5 红外图像增强调节 */
typedef struct {
    ROE_U8 strength;
} UiRequestInfraredEnhanceImage;

/* 7.4.6 红外场景模式切换 */
typedef struct {
    ROE_U8 mode; /* 0室内 1户外 */
} UiRequestInfraredScenarioMode;

/* 7.4.7 红外热点追踪开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestInfraredHotspotTrackingSwitch;

/* 9.2 录制 */
typedef struct {
    ROE_U8 recordSwitch; /* 0关 1开 */
} UiRequestRecordMediaFile;

/* 9.3 获取媒体文件列表 */
typedef struct {
    ROE_S16 year;
    ROE_S8  month;
    ROE_S8  day;
    ROE_S8  hour;
    ROE_S8  minute;
    ROE_S8  second;
    ROE_U32 startIndex;
    ROE_U8  requestCount;
    ROE_S8  requestedFileType; /* -1全部 0照片 1视频 2音频 */
} UiRequestGetMediaFileList;

/* 9.5 媒体文件删除（变长定长头） */
typedef struct {
    ROE_U8 fileNameLength;
    ROE_U8 fileName[];
} UiRequestDeleteMediaFile;

/* 9.6 媒体文件播放（变长定长头） */
typedef struct {
    ROE_U8 fileNameLength;
    ROE_U8 fileName[];
} UiRequestPlayMediaFile;

/* 9.7 播放相邻媒体文件（修复原空结构体与 1 字节发包的矛盾） */
typedef struct {
    ROE_U8 direction; /* 0上一个 1下一个 */
} UiRequestPlayAdjacentMediaFile;

/* 10.2.2 WIFI 开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustWifiSwitch;

/* 10.2.4 蓝牙开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustBluetoothSwitch;

/* 10.2.5 星闪开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustStarFlashSwitch;

/* 10.5.2 红外手动去坏点 */
typedef struct {
    ROE_U8 operationType; /* 1功能 2光标 3坏点 */
    ROE_U8 functionOperation;
    ROE_U8 cursorOperation;
    ROE_U8 badPixelOperation;
} UiRequestInfraredManualRemoveBadPixel;

/* 10.5.3 设置红外坏点校正阈值 */
typedef struct {
    ROE_U32 threshold;
} UiRequestInfraredSetBadPixelThreshold;

/* 10.5.4 红外坏点校正操作 */
typedef struct {
    ROE_U8 opType; /* 0清除 1撤销 2保存 */
} UiRequestInfraredBadPixelOperate;

/* 10.5.5 红外热像素修复操作 */
typedef struct {
    ROE_U8 opType; /* 0清除 1撤销 2保存 */
} UiRequestInfraredHotPixelRepair;

/* 10.5.6 红外单点非均匀性校正 */
typedef struct {
    ROE_U8 operationType; /* 0快门 1背景 2虚焦 3渐晕 */
} UiRequestInfraredSdNuc;

/* 10.7.2 电子罗盘开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustCompassSwitch;

/* 10.7.3 电子罗盘设置磁偏角 */
typedef struct {
    ROE_FLOAT declination; /* -180.0 ~ 180.0 */
} UiRequestSetCompassDeclination;

/* 10.7.5 电子罗盘开始校准 */
typedef struct {
    ROE_U8  method;
    ROE_S16 number;
} UiRequestStartCompassCalibration;

/* 10.7.6 电子罗盘停止校准 */
typedef struct {
    ROE_U8 saveFlag;
} UiRequestStopCompassCalibration;

/* 10.8.2 卫星定位开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestAdjustGnssSwitch;

/* 10.8.3 卫星定位系统切换 */
typedef struct {
    ROE_U8 system;
} UiRequestAdjustGnssSystem;

/* 10.8.4 卫星定位坐标系切换 */
typedef struct {
    ROE_U8 system;
} UiRequestAdjustCoordinateSystem;

/* 10.9.2 测距机操作 */
typedef struct {
    ROE_S8 sw;
    ROE_S8 rangeSwitch;
} UiRequestRangeFinderOperate;

/* 10.9.3 测距频率调节 */
typedef struct {
    ROE_U8 freq;
} UiRequestAdjustRangeFrequency;

/* 10.9.4 测距时长调节 */
typedef struct {
    ROE_S8 duration;
} UiRequestAdjustRangeDuration;

/* 10.10.2 云台运动控制 */
typedef struct {
    ROE_U8 direction; /* 0水平 1垂直 */
    ROE_U8 ctrlType;
} UiRequestPanTiltMoveControl;

/* 10.10.3 云台运动速率调节 */
typedef struct {
    ROE_U8 direction;
    ROE_U8 ctrlType; /* 0-100 */
} UiRequestPanTiltSpeedControl;

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_PROTOCOL_WIRE_REQUESTS_H */

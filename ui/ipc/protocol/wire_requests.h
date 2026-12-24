/*
 * 【协议层｜出站请求载荷】数据流向：业务请求 -> client 校验 -> codec 组帧 -> transport 发送。
 * 本文件结构体只描述"载荷"部分：不含 18B 帧头（由 ui_ipc_encode_frame 统一前置），
 * 与 wire_responses.h 中同章节号的响应共用同一 0x03xxxxxx 消息号。
 *
 * 与对端固件的对应约束：
 *   - pack(1) + 主机字节序（小端），字段顺序/宽度即线上字节流，增删字段必须双端同步；
 *   - 各结构体尺寸由 protocol_static_asserts.h 编译期锁死；
 *   - 带符号"设置类"字段普遍用 -1 表示"不修改该项"（见各字段注释），
 *     这是固件配置协议的通用哨兵值，UI 下发时不得随意清零；
 *   - 变长文件名请求（Delete/Play）用柔性数组 fileName[]：sizeof 只含 1B 定长头，
 *     实际发送时文件名走组帧器的 length-prefixed strings 通道（长度前缀含 '\0'）。
 */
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

/* 4.1.1 注册/注销：IPC 握手首帧。sysv_open 成功后立即发 reg=1，
 * 固件只对已注册的 UI 推送通知；退出流程发 reg=0 让固件停推。 */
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
    ROE_S8  batteryLevel;    /* -1不修改 */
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
    ROE_U8 saveFlag;       /* 0不保存 1保存 */
    ROE_S8 showReticle;    /* -1不修改 0关 1开 */
    ROE_S8 rotateReticle;  /* -1不修改 0关 1开 */
    ROE_S8 brightnessBall; /* -1不修改 0关 1开 */
    ROE_S8 ballisticSolve; /* -1不修改 0关 1开 */
} UiRequestSetReticleCommonConfig;

/*
 * 以下 5.1.2~5.1.10 武器/分划板 8 个结构体索引约定：
 *   - weaponIndex、reticleTypeIndex、reticleColorIndex、defaultDistanceIndex、
 *     distanceIndex 在协议侧均为 1-based（从 1 起算）；
 *   - videoChannel 为 0-based；
 *   - 例外：5.1.8 中 opType=1（新增距离）时 distanceIndex 填 0。
 */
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
    ROE_S8 moveDir; /* -1退出校准 0进入校准 1上(Y+) 2下(Y-) 3左(X-) 4右(X+) */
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

/* 7.2.9 可见光曝光调节（8B，含非对齐 U32 字段 exposureTimeUs（偏移 1），
 * 靠 pack(1) 保证直接 memcpy 不错位）。
 * exposureTimeUs 单位为微秒，UINT32_MAX(-1) 表示自动；三个增益字段
 * 0xFF(UCHAR_MAX) 表示自动/不手动指定，其余合法域 0-100，
 * 由 request_validators.c 出站前校验。 */
typedef struct {
    ROE_U8  exposureType; /* 0手动 1自动 */
    ROE_U32 exposureTimeUs; /* 微秒；UINT32_MAX=自动 */
    ROE_U8  manualIspDigitalGain;
    ROE_U8  manualSensorDigitalGain;
    ROE_U8  manualSensorAnalogGain;
} UiRequestAdjustCameraExposure;

/* 7.2.11 可见光图像增强调节 */
typedef struct {
    ROE_U8 enhanceType; /* 0手动 1自动 */
    ROE_U8 strength;    /* 0-100，手动时有效 */
} UiRequestAdjustCameraImageEnhance;

/* 7.4.2 红外伪彩模式切换 */
typedef struct {
    ROE_U8 mode; /* 0-14，HM-TM36 共 15 色；名称以厂商映射表为准 */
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
    ROE_U8 mode; /* 0室内 1户外；ZK1756 图像模式：0柔和 1锐利 2H 3R */
} UiRequestInfraredScenarioMode;

/* 7.4.7 红外热点追踪开关 */
typedef struct {
    ROE_U8 sw;
} UiRequestInfraredHotspotTrackingSwitch;

/* 9.2 录制 */
typedef struct {
    ROE_U8 recordSwitch; /* 0关 1开 */
} UiRequestRecordMediaFile;

/* 9.3 获取媒体文件列表：分页拉取回放列表。startIndex 为起始条目索引，
 * requestCount 为本页条数（≤12，出站校验强制），requestedFileType 过滤类型；
 * year/month/day/hour/minute/second 为查询筛选时间（与固件 9.3 节定义一致），
 * 各时间字段传 -1 表示不限对应筛选条件。 */
typedef struct {
    ROE_S16 year;              /* -1不限 */
    ROE_S8  month;             /* -1不限 */
    ROE_S8  day;               /* -1不限 */
    ROE_S8  hour;              /* -1不限 */
    ROE_S8  minute;            /* -1不限 */
    ROE_S8  second;            /* -1不限 */
    ROE_U32 startIndex;
    ROE_U8  requestCount;
    ROE_S8  requestedFileType; /* -1全部 0照片 1视频 2音频 */
} UiRequestGetMediaFileList;

/* 9.5 媒体文件删除（变长定长头）：fileNameLength 含结尾 '\0'；
 * 实际由 ui_ipc_send_delete_media_file(filename) 经 strings 通道组帧，
 * 业务层不需要手工拼装本结构体。 */
typedef struct {
    ROE_U8 fileNameLength;
    ROE_U8 fileName[];
} UiRequestDeleteMediaFile;

/* 9.6 媒体文件播放（变长定长头）：同 9.5，走 ui_ipc_send_play_media_file。 */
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
    ROE_U8 operationType;     /* 1功能 2光标 3坏点 */
    ROE_U8 functionOperation; /* 功能启停（0/1，operationType=1 时有效） */
    ROE_U8 cursorOperation;   /* 光标移动方向（0~4，operationType=2 时有效） */
    ROE_U8 badPixelOperation; /* 坏点增删/确认（0/1，operationType=3 时有效） */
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

/* 10.7.5 电子罗盘开始校准：method 为校准方式；number 为采样点数，
 * 仅当固件能力 supportsSampleCountDuringCalibration 置位时有意义。 */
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
    ROE_S8 sw;          /* 测距机电源开关：-1不修改 0关 1开 */
    ROE_S8 rangeSwitch; /* 测距启停开关：-1不修改 0关 1开 */
} UiRequestRangeFinderOperate;

/* 10.9.3 测距频率调节 */
typedef struct {
    ROE_U8 freq; /* 0单次 1连续1Hz */
} UiRequestAdjustRangeFrequency;

/* 10.9.4 测距时长调节 */
typedef struct {
    ROE_S8 duration; /* 0单次 -1一直持续 正数为持续秒数 */
} UiRequestAdjustRangeDuration;

/* 10.10.2 云台运动控制 */
typedef struct {
    ROE_U8 direction; /* 0水平 1垂直 */
    ROE_U8 ctrlType;  /* 0停止；水平：1右 2左；垂直：1上 2下 */
} UiRequestPanTiltMoveControl;

/* 10.10.3 云台运动速率调节 */
typedef struct {
    ROE_U8 direction; /* 0水平 1垂直 */
    ROE_U8 ctrlType;  /* 速度值（产品侧可按档位换算，如 RG26C 1~8 档发 12~103，出站校验不限上限） */
} UiRequestPanTiltSpeedControl;

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_PROTOCOL_WIRE_REQUESTS_H */

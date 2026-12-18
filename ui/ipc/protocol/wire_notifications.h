/*
 * 【协议层｜入站通知载荷】数据流向：固件主动推送(0x02xxxxxx，无对应请求)
 * -> sysv rx 线程收包 -> 事件队列 -> UI 线程 validator 校验 -> dispatch 回调业务。
 *
 * 与对端固件的对应约束：
 *   - 每个结构体以内嵌 18B UiIpcMessageHeader 开头（与响应一致，与请求不同）；
 *   - pack(1) + 主机字节序（小端），布局即线上字节流，尺寸由
 *     protocol_static_asserts.h 编译期锁死，增删字段必须双端同步；
 *   - 变长通知（资源路径/分划更新）尾部为柔性数组，长度前缀含结尾 '\0'，
 *     由 codec 解码为 DTO 后才交给业务回调；
 *   - 定长通知不经过解码，dispatch 直接把校验后的字节强转为本文件指针回调，
 *     因此字段类型/顺序改动会同时波及 handlers.h 的产品代码。
 */
#ifndef UI_IPC_PROTOCOL_WIRE_NOTIFICATIONS_H
#define UI_IPC_PROTOCOL_WIRE_NOTIFICATIONS_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

#pragma pack(push, 1)

/* 3.1.1 设备初始配置信息：注册成功后固件推送的首批状态之一，
 * UI 以此初始化语言/卫星制式等开机默认项；
 * validator 强制 language、satelliteSystem ≤3（协议枚举上界）。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             satelliteSystem;
    ROE_U8             language;
    ROE_U8             hotTrackSwitch;
    ROE_U8             targetRecognitionSwitch;
} UiNotificationDeviceInitConfig;

/* 3.1.2 资源路径信息（变长）：固件告知 SD 卡上的资源目录，
 * UI 回放/分划/翻译资源均按此定位；4 段字符串顺序固定（见字段注释），
 * 解码器按 album/thumbnail/reticle/translate 硬编码顺序拆分。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             pathData[]; /* 4 组长度前缀字符串：album/thumbnail/reticle/translate */
} UiNotificationResourcePathInfo;

/* 3.1.3 按键事件信息：物理按键由固件采集后经 IPC 转发（UI 无直连 GPIO），
 * inMenu 指示固件视角当前是否处于菜单模式，产品据此决定按键消费路径。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             inMenu;
    ROE_U8             keyCode;
    ROE_U8             keyEvent;
} UiNotificationKeyEventInfo;

/* 3.1.4 主菜单操作 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             action;
    ROE_U8             option;
} UiNotificationMainMenuOperate;

/* 3.1.5 对话框显示 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             dialogType;
    ROE_U8             option;
} UiNotificationDialogBoxDisplay;

/* 3.2.1.1 分划板总体信息：各 *Count 字段界定武器/分划/颜色/距离列表的
 * 合法索引上界，UI 列表控件必须以此为准而非硬编码；
 * currentWeaponIndex 与 defaultDistanceIndex 协议侧均为 1-based。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             weaponTypeCount;
    ROE_U8             reticleTypeCount;
    ROE_U8             colorCount;
    ROE_U8             displaySwitch;
    ROE_U8             rotateSwitch;
    ROE_U8             lumaAdaptiveAdjustSwitch;
    ROE_U8             ballisticSwitch;
    ROE_U8             currentWeaponIndex;   /* 1-based */
    ROE_U8             maxDistanceCount;
    ROE_U8             defaultDistanceIndex; /* 1-based */
    ROE_U16            defaultDistance;
} UiNotificationReticleOverallInfo;

/* 3.2.1.2 分划板信息更新（变长）：reticleCount 为有符号 S8（负值非法，
 * validator 拒绝；上界 UI_MAX_DIVIDING_PLATES_NUM=3），
 * reticleData = reticleCount 个 [UiReticleEntry(18B) + 变长名称] 连续排列。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_S8             reticleCount;
    ROE_U8             reticleData[];
} UiNotificationReticleInfoUpdate;

/* 3.2.1.2 分划板条目头（18B，无 header）：width/height 为分划原图尺寸；
 * display* 为屏幕显示位置，cutting* 为从原图裁切的区域（源图可大于显示区）；
 * nameLength 含结尾 '\0'。 */
typedef struct {
    ROE_S8  state;
    ROE_U16 width;
    ROE_U16 height;
    ROE_S16 displayX;
    ROE_S16 displayY;
    ROE_S16 cuttingX;
    ROE_S16 cuttingY;
    ROE_U16 cuttingWidth;
    ROE_U16 cuttingHeight;
    ROE_U8  nameLength;
    ROE_U8  name[];
} UiReticleEntry;

/* 3.3.1 OSD 显示隐藏通知（有符号 ROE_S8：0关 1开 负值不变或无效） */
typedef struct {
    UiIpcMessageHeader header;
    ROE_S8             all;      /* 0关 1开 负值不变或无效 */
    ROE_S8             datetime; /* 0关 1开 负值不变或无效 */
} UiNotificationOsdShowSwitch;

/* 3.3.2 主显示状态 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             state;
} UiNotificationMainDisplayStatus;

/* 3.3.3 视频变倍信息：zoomValue 为当前倍率，precision 为 UI 显示的小数位数。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_FLOAT          zoomValue;
    ROE_U8             precision;
} UiNotificationVideoZoomInfo;

/* 3.3.4 视频画面冻结 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             state;
} UiNotificationVideoOutputFreezing;

/* 3.3.5 视频画面镜像 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             lrMirror;
    ROE_U8             udMirror;
} UiNotificationVideoOutputMirrorFlip;

/* 3.3.6 视频画面旋转 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U16            angle; /* 单位：度 */
} UiNotificationVideoOutputRotating;

/* 3.4.1 视频输入设备状态 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             cameraType;
    ROE_U8             state;
} UiNotificationVideoInputDeviceStatus;

/* 3.4.2 观察模式 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             mainScreenMode; /* 0白光 1红外 2融合 */
    ROE_U8             pipMode;
} UiNotificationObserveMode;

/* 3.4.3 红外伪彩模式 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             mode;
} UiNotificationInfraredPseudoColorMode;

/* 3.6.1 拍照状态 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             action;
} UiNotificationCaptureStatus;

/* 3.6.2 录制状态：countUpTime 为固件侧录制计时值，UI 状态栏据此刷新计时；
 * 录制中固件周期推送，停止时也会推送最终状态。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_S32            countUpTime; /* 单位：秒；< 0（如 -1）表示未录制/停止录制 */
} UiNotificationRecordStatus;

/* 3.6.3 媒体文件播放操作 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             action;
} UiNotificationMediaFilePlayOperate;

/* 3.7.1.1 设备能力：各类硬件数量上报，count=0 表示无该硬件，
 * UI 依此裁剪功能入口（如无 GNSS 则不显示定位菜单），是三产品共用
 * 同一固件协议却呈现不同功能集的关键通知。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             cameraVideoInputCount;
    ROE_U8             lowLightVideoInputCount;
    ROE_U8             infraredVideoInputCount;
    ROE_U8             remoteVideoInputCount;
    ROE_U8             mcfVideoInputCount;
    ROE_U8             mainDisplayCount;
    ROE_U8             extendedDisplayCount;
    ROE_U8             remoteDisplayCount;
    ROE_U8             audioInputCount;
    ROE_U8             audioOutputCount;
    ROE_U8             usbCount;
    ROE_U8             wifiCount;
    ROE_U8             bleCount;
    ROE_U8             sleCount;
    ROE_U8             compassCount;
    ROE_U8             gnssCount;
    ROE_U8             rangeFinderCount;
    ROE_U8             panTiltCount;
} UiNotificationDeviceAbility;

/* 3.7.1.2 设备状态（有符号 ROE_S8：0关 1开 负值不变或无效） */
typedef struct {
    UiIpcMessageHeader header;
    ROE_S8             wifi;      /* 0关 1开 负值不变或无效 */
    ROE_S8             bluetooth; /* 0关 1开 负值不变或无效 */
    ROE_S8             sle;       /* 0关 1开 负值不变或无效 */
} UiNotificationDeviceStatus;

/* 3.7.1.3 设备自检信息：selfCheckState 为总体自检状态（1=完成）；
 * selfItem[7] 逐项自检结果（0进行中 1正常 2异常），7 项顺序依次为：
 * [0]可见光 [1]红外 [2]存储卡 [3]WiFi [4]测距 [5]罗盘 [6]卫星；
 * reserved 是协议显式保留字节（凑满 27B），并非编译器填充，不得删除。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             selfCheckState;                      /* 1完成 */
    ROE_U8             selfItem[UI_IPC_SELF_TEST_ITEM_NUM]; /* 0进行中 1正常 2异常 */
    ROE_U8             reserved;
} UiNotificationPeripheralSelfTestInfo;

/* 3.7.1.4 外设实时信息 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             sdPercent;
    ROE_U8             externalPower;
    ROE_U8             batteryPercent;
    ROE_FLOAT          sdAvailableGB;
} UiNotificationPeripheralRealTimeInfo;

/* 3.7.1.5 外设电量信息 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             deviceType;
    ROE_U8             deviceId;
    ROE_U8             batteryPercent;
} UiNotificationPeripheralBatteryInfo;

/* 3.7.3.1 视频输入辅助照明 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             type;
    ROE_U8             brightness;
} UiNotificationAuxiliaryLighting;

/* 3.7.4.1 红外坏点阈值信息：min/max/default 界定阈值设置滑条范围与初值。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U32            minValue;
    ROE_U32            maxValue;
    ROE_U32            defaultValue;
} UiNotificationInfraredBadPixelThreshold;

/* 3.7.4.2 红外坏点当前数量 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U32            badPixelCount;
} UiNotificationInfraredBadPixelCount;

/* 3.7.4.3 红外热像素修复修正量 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U32            value;
} UiNotificationInfraredHotPixelRepairCorrection;

/* 3.7.5.1 电子罗盘数据（航向/俯仰/横滚角，单位：度） */
typedef struct {
    UiIpcMessageHeader header;
    ROE_FLOAT          yaw;   /* 单位：度 */
    ROE_FLOAT          pitch; /* 单位：度 */
    ROE_FLOAT          roll;  /* 单位：度 */
} UiNotificationCompassData;

/* 3.7.5.2 磁偏角信息 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_FLOAT          magneticDeclination; /* 单位：度 */
} UiNotificationInitialMagneticDeclination;

/* 3.7.5.3 电子罗盘校准得分：score 为校准质量评分，
 * calibratedPoints/totalPoints 构成校准进度（UI 进度条数据源）。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             score;
    ROE_U32            totalPoints;
    ROE_U32            calibratedPoints;
} UiNotificationCompassCalibrationScore;

/* 3.7.6.1 卫星定位数据：valid=0 时其余字段无效（UI 应显示"无定位"）；
 * gaussX/gaussY 用 double——高斯-克吕格投影坐标数值大，float 精度不足；
 * 经纬高仍用 float（度/米级精度足够）。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             valid;
    ROE_U8             satelliteCount;
    ROE_U8             gaussZone;
    ROE_DOUBLE         gaussX;
    ROE_DOUBLE         gaussY;
    ROE_FLOAT          longitude;
    ROE_FLOAT          latitude;
    ROE_FLOAT          altitude;
} UiNotificationGnssData;

/* 3.7.7.1 测距机状态 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             state;
} UiNotificationRangeFinderStatus;

/* 3.7.7.2 测距数据：一次测距可回多目标（targetCount），协议只带
 * 首目标(first*)与末目标(last*)两组；hasLocation 指示坐标字段是否有效
 * （无 GNSS/罗盘时只有距离可用）；高斯坐标同样用 double 保精度。 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             targetCount;
    ROE_U8             hasLocation;
    ROE_FLOAT          firstDistance;  /* 单位：米 */
    ROE_FLOAT          firstLongitude; /* 单位：度 */
    ROE_FLOAT          firstLatitude;  /* 单位：度 */
    ROE_FLOAT          firstAltitude;  /* 单位：米 */
    ROE_U8             firstGaussZone;
    ROE_DOUBLE         firstGaussX;
    ROE_DOUBLE         firstGaussY;
    ROE_FLOAT          lastDistance;   /* 单位：米 */
    ROE_FLOAT          lastLongitude;  /* 单位：度 */
    ROE_FLOAT          lastLatitude;   /* 单位：度 */
    ROE_FLOAT          lastAltitude;   /* 单位：米 */
    ROE_U8             lastGaussZone;
    ROE_DOUBLE         lastGaussX;
    ROE_DOUBLE         lastGaussY;
} UiNotificationRangeData;

/* 3.7.7.3 测距倒计时 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U16            countDown; /* 单位：秒 */
} UiNotificationRangeCountdown;

/* 3.7.8.1 云台水平角度 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_FLOAT          angle; /* 单位：度 */
} UiNotificationPanTiltHorizontalAngle;

/* 3.7.8.2 云台垂直角度 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_FLOAT          angle; /* 单位：度 */
} UiNotificationPanTiltVerticalAngle;

/* 3.7.8.3 云台水平方向运动状态 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             state; /* 1右转中 2左转中 其它停止 */
} UiNotificationPanTiltHorizontalRunningStatus;

/* 3.7.8.4 云台垂直方向运动状态 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             state; /* 1上转中 2下转中 其它停止 */
} UiNotificationPanTiltVerticalRunningStatus;

/* 3.7.8.5 云台操作信息 */
typedef struct {
    UiIpcMessageHeader header;
    ROE_U8             direction; /* 0上 1下 2左 3右 */
    ROE_U8             state;     /* 0释放 1按下 */
} UiNotificationPanTiltOperateInfo;

#pragma pack(pop)

#ifdef __cplusplus
}
#endif


/* 协议取值枚举（9341）：MSG_4_NOTIFY_DIALOG_BOX_DISP / MSG_4_NOTIFY_MAIN_MENU_OPERATE */
enum {
    UI_DIALOG_TYPE_CLOSE         = 0U, /* option: UI_DIALOG_CLOSE_TOP / UI_DIALOG_CLOSE_ALL */
    UI_DIALOG_TYPE_SHUTTING_DOWN = 1U,
    UI_DIALOG_TYPE_POWER_OFF     = 2U,
    UI_DIALOG_TYPE_LRF_NOT_OPEN  = 4U,
};
enum { UI_DIALOG_CLOSE_TOP = 0U, UI_DIALOG_CLOSE_ALL = 1U };
enum { UI_MENU_ACTION_EXIT = 0U, UI_MENU_ACTION_OPEN = 1U };
enum { UI_MENU_EXIT_ONE_LEVEL = 0U, UI_MENU_EXIT_ALL = 1U };

#endif /* UI_IPC_PROTOCOL_WIRE_NOTIFICATIONS_H */

/*
 * 【编解码层｜解码 DTO】入站链路"解码 -> 派发"之间的数据契约：
 * 把变长 wire 报文转成定长、字符串保证 '\0' 结尾的普通结构体，
 * 业务回调只见 DTO 不见原始字节流，隔离线上布局变化对产品代码的冲击。
 * 生命周期：DTO 由 dispatcher 在栈上构造，仅在回调期间有效，
 * 产品如需保留必须自行拷贝。
 * 容量约定：wire 字符串长度前缀为 U8 且含 '\0'，内容最长 254B，
 * 故 256B 缓冲永不截断；文件名协议上限 33B，64B 留余量。
 */
#ifndef UI_IPC_CODEC_DECODED_TYPES_H
#define UI_IPC_CODEC_DECODED_TYPES_H

#include "ui/base/roe_types.h"
#include "ui/ipc/protocol/protocol.h"
#include "ui/ipc/protocol/wire_responses.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UI_IPC_PATH_MAX     256U
#define UI_IPC_STR_MAX      256U
#define UI_IPC_FILENAME_MAX 64U

/* 3.1.2 资源路径通知解码 DTO */
typedef struct {
    char album[UI_IPC_PATH_MAX];
    char thumbnail[UI_IPC_PATH_MAX]; /* 相对 album 子路径 */
    char reticle[UI_IPC_PATH_MAX];
    char translate[UI_IPC_PATH_MAX];
} ui_ipc_resource_paths_t;

/* 3.2.1.2 分划板条目解码 DTO：字段与 UiReticleEntry 一一对应，
 * item_index 为解码器补记的条目序号（wire 中没有该字段）；
 * 所有尺寸与坐标（width/height/display_x/display_y/cutting_*）单位均为像素。 */
typedef struct {
    ROE_U8  item_index;
    ROE_S8  state;          /* 0隐藏 非0显示 */
    ROE_U16 width;          /* 像素 */
    ROE_U16 height;         /* 像素 */
    ROE_S16 display_x;      /* 像素 */
    ROE_S16 display_y;      /* 像素 */
    ROE_S16 cutting_x;      /* 像素 */
    ROE_S16 cutting_y;      /* 像素 */
    ROE_U16 cutting_width;  /* 像素 */
    ROE_U16 cutting_height; /* 像素 */
    char    name[UI_IPC_STR_MAX];
} ui_ipc_reticle_entry_t;

typedef struct {
    ROE_U8                 count;
    ui_ipc_reticle_entry_t entries[UI_MAX_DIVIDING_PLATES_NUM];
} ui_ipc_reticle_update_t;

/* 4.1.3 版本响应解码 DTO */
typedef struct {
    ROE_U8 result;
    char   version[UI_IPC_STR_MAX];
} ui_ipc_version_info_t;

/* 10.2.3 WiFi 信息响应解码 DTO */
typedef struct {
    ROE_U8 result;
    char   ssid[UI_IPC_STR_MAX];
    char   password[UI_IPC_STR_MAX];
    char   video_url[UI_IPC_STR_MAX];
} ui_ipc_wifi_info_t;

/* 9.3 媒体列表响应解码 DTO */
typedef struct {
    ROE_U8  type;        /* 0照片 1视频 2音频 */
    ROE_S64 size;
    ROE_S32 duration;    /* 单位：秒（照片为 0） */
    ROE_U32 create_time; /* Unix 时间戳（单位：秒） */
    char    filename[UI_IPC_FILENAME_MAX];
} ui_ipc_media_item_t;

typedef struct {
    ROE_U8              result;
    ROE_U32             total_count; /* 满足条件的总条数（分页用） */
    ROE_U8              count;       /* 本页实际条数 ≤12 */
    ui_ipc_media_item_t items[UI_MAX_MEDIA_FILE_NUM_ONE_PAGE];
} ui_ipc_media_list_t;

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_CODEC_DECODED_TYPES_H */

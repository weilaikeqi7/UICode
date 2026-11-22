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

/* 3.2.1.2 分划板条目解码 DTO */
typedef struct {
    ROE_U8  item_index;
    ROE_S8  state;
    ROE_U16 width;
    ROE_U16 height;
    ROE_S16 display_x;
    ROE_S16 display_y;
    ROE_S16 cutting_x;
    ROE_S16 cutting_y;
    ROE_U16 cutting_width;
    ROE_U16 cutting_height;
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
    ROE_U8  type;       /* 0照片 1视频 2音频 */
    ROE_S64 size;
    ROE_S32 duration;
    ROE_U32 create_time;
    char    filename[UI_IPC_FILENAME_MAX];
} ui_ipc_media_item_t;

typedef struct {
    ROE_U8              result;
    ROE_U32             total_count;
    ROE_U8              count;
    ui_ipc_media_item_t items[UI_MAX_MEDIA_FILE_NUM_ONE_PAGE];
} ui_ipc_media_list_t;

#ifdef __cplusplus
}
#endif

#endif /* UI_IPC_CODEC_DECODED_TYPES_H */

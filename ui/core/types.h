//
// Created by jinxing on 2026/1/30.
//

#ifndef ZKSL_75_6LC_TYPES_H
#define ZKSL_75_6LC_TYPES_H
#include <stdatomic.h>
#include <stdint.h>

typedef struct {
    int send_msg_queue_id;
    int recv_msg_queue_id;
    atomic_int ipc_ready;
    atomic_int g_quit;
} GlobalParameters;

/* 播放列表的呈现方式：0 = 表格（现有），1 = 缩略图网格。 */
typedef enum {
    PLAYBACK_VIEW_TABLE = 0,
    PLAYBACK_VIEW_THUMBNAIL = 1,
} PlaybackViewMode;

typedef struct {
    int language_index;
    int self_pass_index;
    int send_key;
    int recv_key;
    int set_w_res;
    int set_h_res;
    const char * fonts_path;
    const char * images_path;   /* --imagepath：运行期图片目录，NULL = 编译期默认 */
    const char * lang_path;     /* --langpath：运行期语言包目录，NULL = 默认 ./assets/lang/ */
    PlaybackViewMode playback_view; /* --playview 0|1 */
} AppArgs;

extern GlobalParameters global_parameters;
extern AppArgs app_args;
#endif //ZKSL_75_6LC_TYPES_H

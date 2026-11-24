/*
 * Layer 1 基础层：宿主启动参数与运行时上下文的纯数据定义（无函数、无依赖）。
 * ui_app_args_t 由宿主入口（linux_main.c / sim_main.c）解析命令行后填充，
 * 经产品描述符 init(args) 传入产品层，是宿主 -> 产品传递配置的唯一载体；
 * ui_runtime_ctx_t 供 Linux 三线程运行时共享（见 runtime_linux.c）。
 * 被 ui/app、ui/ipc/transport 与各产品 descriptor 引用。
 */
#ifndef UI_BASE_APP_ARGS_H
#define UI_BASE_APP_ARGS_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UI_PLAYBACK_VIEW_TABLE     = 0,
    UI_PLAYBACK_VIEW_THUMBNAIL = 1,
} ui_playback_view_mode_t;

typedef struct {
    int                     language_index;   /* 初始语言 ID（由宿主入口按 desc->default_language_id 初始化，可用 -l/--lang 覆盖） */
    int                     self_pass_index;  /* 0=跳过自检直接进主屏，非 0=显示自检屏（注：ZK1756/BS7535 仅 ==1 生效，RG26C 任意非 0 生效） */
    int                     send_key;         /* SysV 发送队列 Key（默认 2027） */
    int                     recv_key;         /* SysV 接收队列 Key（默认 2026） */
    int                     canvas_w;         /* 画布逻辑宽 */
    int                     canvas_h;         /* 画布逻辑高 */
    int                     fb_w;             /* 底层 framebuffer 宽（0 = 同画布） */
    int                     fb_h;             /* 底层 framebuffer 高（0 = 同画布） */
    const char *            fonts_path;       /* 字体目录（借用指针，可带 "A:" 前缀或相对路径） */
    const char *            images_path;      /* 运行期图片目录覆盖（借用指针，须为不带 "A:" 盘符的原生路径），NULL=编译期默认 */
    const char *            lang_path;        /* 运行期语言包目录覆盖（借用指针），NULL=默认 */
    ui_playback_view_mode_t playback_view;    /* 回放视图模式：0=表格 1=缩略图 */
    bool                    sim_mock;         /* 模拟器：注入假回放数据 */
    bool                    sim_ipc_selftest; /* 模拟器：注入全量 IPC 自检帧 */
    bool                    sim_ipc_menu;     /* 模拟器：IPC 自检并打开主菜单 */
    bool                    sim_no_gnss;      /* 模拟器：无 GNSS 外设变体 */
    bool                    sim_no_compass;   /* 模拟器：无罗盘外设变体 */
    bool                    sim_auto_exit;    /* 模拟器：脚本/自检完成后自动退出 */
    int                     sim_host_port;     /* 模拟器：主控替身 TCP 桥接端口（0=关闭，--host-port 设置） */
    bool                    sim_host_selftest; /* 模拟器：无 socket 的桥接自检（--host-selftest） */
    const char *            sim_geo_dump_path; /* 模拟器：第 3 帧后把控件几何 JSON 落盘（--geo-dump PATH） */
    const char *            sim_keys_script;  /* 模拟器：--keys 序列（借用指针），如 "2,2,0" */
} ui_app_args_t;

/* Linux 运行时跨线程共享上下文：quit 由主/rx/signal/UI 线程并发原子读写，
 * ipc_ready 仅主线程在 ui_ipc_sysv_open / ui_ipc_sysv_unregister 写
 * （均须用 atomic_load/store 访问）；队列 id 仅在初始化(-1)与 open 时写
 * （SysV 队列生命周期归固件，无 close）。 */
typedef struct {
    int        send_msg_queue_id;
    int        recv_msg_queue_id;
    atomic_int ipc_ready;
    atomic_int quit;
} ui_runtime_ctx_t;

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_APP_ARGS_H */

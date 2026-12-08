/*
 * Layer 3b 宿主入口：Windows SDL2 模拟器唯一 main()（当前构建系统仅支持 Windows UCRT64 模拟器）。
 * 与真机 linux_main.c 平行：同样通过 ui_product_get_descriptor() 驱动产品
 * 生命周期，但用 SDL 窗口代替 FBDEV、用 sim_transport + sim_host_bridge TCP 桥接
 * 代替 SysV 消息队列（入站 IPC 与按键全部由 Python 9341 主控替身注入）。
 * 全程单线程：TCP 桥接泵、IPC 事件与 LVGL 都在主循环内处理，无 rx/signal 线程。
 */
#include "ui/app/product_descriptor.h"
#include "ui/app/sim_host_bridge.h"
#include "ui/base/app_args.h"
#include "ui/base/build_info.h"
#include "ui/base/image_path.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/ipc/transport/event_queue.h"
#include "ui/ipc/transport/transport.h"

#include "lvgl/lvgl.h"

/* 阻止 SDL 用宏把 main 重定义为 SDL_main（Windows 下 SDLmain 库会劫持入口）。 */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef UI_SIMULATOR_FONT_PATH
#define UI_SIMULATOR_FONT_PATH "./assets/fonts/"
#endif

#ifndef UI_SIMULATOR_IMAGE_PATH
#define UI_SIMULATOR_IMAGE_PATH NULL
#endif

static int parse_int_simple(const char * s, int * out)
{
    if(s == NULL || s[0] == '\0' || out == NULL) return -1;
    char * end = NULL;
    long v = strtol(s, &end, 10);
    if(end == s || *end != '\0') return -1;
    *out = (int)v;
    return 0;
}

static int parse_fb_size(const char * s, int * out_w, int * out_h)
{
    if(s == NULL || out_w == NULL || out_h == NULL) return -1;
    int w = 0, h = 0;
    if(sscanf(s, "%dx%d", &w, &h) != 2 && sscanf(s, "%dX%d", &w, &h) != 2) return -1;
    if(w <= 0 || h <= 0) return -1;
    *out_w = w;
    *out_h = h;
    return 0;
}

/* 填充模拟器启动参数：先取产品默认值再逐项覆盖。 */
static void parse_sim_args(int argc, char * argv[], const ui_product_descriptor_t * desc, ui_app_args_t * args)
{
    memset(args, 0, sizeof(*args));
    args->language_index = desc->default_language_id;
    args->self_pass_index = 0;
    /* 与 linux_main.c 保持一致的 9341 默认队列 Key（模拟器不真正打开 SysV）。 */
    args->send_key = 2027;
    args->recv_key = 2026;
    args->canvas_w = (int)desc->default_width;
    args->canvas_h = (int)desc->default_height;
    args->fb_w = 0;
    args->fb_h = 0;
    args->fonts_path = UI_SIMULATOR_FONT_PATH;
    args->images_path = UI_SIMULATOR_IMAGE_PATH;
    args->lang_path = NULL;
    args->playback_view = UI_PLAYBACK_VIEW_THUMBNAIL;

    for(int i = 1; i < argc; i++) {
        const char * a = argv[i];
        if((strcmp(a, "-l") == 0 || strcmp(a, "--lang") == 0) && i + 1 < argc) {
            (void)parse_int_simple(argv[++i], &args->language_index);
        } else if((strcmp(a, "-p") == 0 || strcmp(a, "--selfpass") == 0) && i + 1 < argc) {
            (void)parse_int_simple(argv[++i], &args->self_pass_index);
        } else if((strcmp(a, "-W") == 0 || strcmp(a, "--width") == 0) && i + 1 < argc) {
            (void)parse_int_simple(argv[++i], &args->canvas_w);
        } else if((strcmp(a, "-H") == 0 || strcmp(a, "--height") == 0) && i + 1 < argc) {
            (void)parse_int_simple(argv[++i], &args->canvas_h);
        } else if((strcmp(a, "-fb") == 0 || strcmp(a, "--fb") == 0) && i + 1 < argc) {
            (void)parse_fb_size(argv[++i], &args->fb_w, &args->fb_h);
        } else if((strcmp(a, "-f") == 0 || strcmp(a, "--fontpath") == 0) && i + 1 < argc) {
            args->fonts_path = argv[++i];
        } else if((strcmp(a, "-i") == 0 || strcmp(a, "--imagepath") == 0) && i + 1 < argc) {
            args->images_path = argv[++i];
        } else if((strcmp(a, "-L") == 0 || strcmp(a, "--langpath") == 0) && i + 1 < argc) {
            args->lang_path = argv[++i];
        } else if((strcmp(a, "-v") == 0 || strcmp(a, "--playview") == 0) && i + 1 < argc) {
            int pv = 1;
            if(parse_int_simple(argv[++i], &pv) == 0 && (pv == 0 || pv == 1)) {
                args->playback_view = (ui_playback_view_mode_t)pv;
            }
        } else if(strcmp(a, "--host-port") == 0 && i + 1 < argc) {
            /* 主控替身 TCP 桥接：0/缺省=关闭，>0 时由控制器接管双向 IPC 与测试生命周期。 */
            (void)parse_int_simple(argv[++i], &args->sim_host_port);
        }
    }

    /* 未指定 -fb 时窗口尺寸 = 逻辑画布；指定后可模拟 rg26c 的带边条大屏。 */
    if(args->fb_w <= 0 || args->fb_h <= 0) {
        args->fb_w = args->canvas_w;
        args->fb_h = args->canvas_h;
    }
}

/* 模拟器入口：初始化 -> 主循环（TCP 桥接 + IPC 事件 + LVGL）-> 逆序回收。
 * SDL 窗口被用户关闭后 lv_display_get_default() 返回 NULL，循环自然结束。 */
int main(int argc, char * argv[])
{
    /* 先打构建时间：描述符缺失或初始化失败时，现场也能确认刷的是哪个包。 */
    ui_build_info_log();

    const ui_product_descriptor_t * desc = ui_product_get_descriptor();
    if(desc == NULL) return 1;

    /* 严格先 lv_init()，保证后续任何 SDL/UI 初始化合法。 */
    lv_init();

    ui_app_args_t args;
    parse_sim_args(argc, argv, desc, &args);

    UI_LOG_USER("[SIM][ARGS] product:%s lang:%d selfpass:%d canvas:%dx%d fb:%dx%d view:%s host:%d",
                desc->display_name, args.language_index, args.self_pass_index,
                args.canvas_w, args.canvas_h, args.fb_w, args.fb_h,
                args.playback_view == UI_PLAYBACK_VIEW_THUMBNAIL ? "thumbnail" : "table",
                args.sim_host_port);

    lv_display_t * disp = lv_sdl_window_create(args.fb_w, args.fb_h);
    if(disp == NULL) {
        UI_LOG_ERROR("[SIM][DISPLAY] failed to create SDL window %dx%d", args.fb_w, args.fb_h);
        lv_deinit();
        return 1;
    }
    char title[64];
    snprintf(title, sizeof(title), "%s UI Simulator", desc->display_name);
    lv_sdl_window_set_title(disp, title);

    ui_image_path_init(args.images_path);
    (void)ui_ipc_event_queue_init();
    /* 用模拟传输出站钩子替换 SysV 发送：请求帧经 sim_host_bridge 转发给 Python 主控。 */
    ui_ipc_sim_transport_init();

    /* 主控替身桥接必须在 desc->init 之前启动：产品 init/on_ipc_ready 期间发出的
     * 首批请求（版本、外设能力等）要能被控制器看到。 */
    if(args.sim_host_port > 0) {
        (void)ui_sim_host_bridge_start(args.sim_host_port, &args, desc);
    }

    ui_keypad_set_config(desc->keymap);
    ui_keypad_init();

    if(desc->init(&args) != ROE_SUCCESS) {
        UI_LOG_ERROR("[SIM][INIT] product init failed (%s)", desc->display_name);
        ui_keypad_deinit();
        lv_deinit();
        return 1;
    }
    /* 模拟器无真实 IPC 握手，init 成功后立即视为通道就绪（真机由 ui_thread 调用）。 */
    if(desc->on_ipc_ready != NULL) desc->on_ipc_ready();

    while(lv_display_get_default() != NULL) {
        /* 先推进控制器桥接：本 tick 收到的 IPC 帧同行内被下面的 dispatch 消化。 */
        ui_sim_host_bridge_pump();
        if(ui_sim_host_bridge_quit_requested()) break;

        (void)ui_ipc_process_pending_events();

        uint32_t delay = lv_timer_handler();

        /* 钳位到 [1,16]ms：0 会忙轮询；16ms ≈ 60fps 上限。 */
        if(delay == 0U) delay = 1U;
        if(delay > 16U) delay = 16U;
        SDL_Delay(delay);
    }

    ui_sim_host_bridge_stop();
    if(desc->deinit != NULL) desc->deinit();
    ui_ipc_event_queue_stop();
    ui_keypad_deinit();
    lv_deinit();
    return 0;
}

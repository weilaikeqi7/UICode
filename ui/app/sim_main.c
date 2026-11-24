/*
 * Layer 3b 宿主入口：Windows SDL2 模拟器唯一 main()（当前构建系统仅支持 Windows UCRT64 模拟器）。
 * 与真机 linux_main.c 平行：同样通过 ui_product_get_descriptor() 驱动产品
 * 生命周期，但用 SDL 窗口代替 FBDEV、用 sim_transport（出站帧仅记录/观测，
 * 入站帧由 --mock/--ipc-selftest 等合成注入）代替 SysV 消息队列。
 * 全程单线程：IPC 事件与 LVGL 都在主循环内处理，无 rx/signal 线程。
 * 额外提供屏幕虚拟按键浮层与 --keys 脚本播放器，支撑 headless 回归测试
 * （tools/tests/sim_regression）。
 */
#include "ui/app/product_descriptor.h"
#include "ui/app/sim_geo_dump.h"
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

#ifndef UI_SIMULATOR_MOCK_DIR
#define UI_SIMULATOR_MOCK_DIR NULL
#endif

/* --keys 脚本最多容纳的按键次数（超出部分静默丢弃）。 */
#define SIM_MAX_KEYS 64U

/* --keys 脚本播放器：按主循环帧计数定时逐个注入键槽。
 * frame 为循环帧号；cursor 指向下一个待注入键；done_reported 保证
 * 完成回调/自动退出只触发一次。 */
typedef struct {
    uint8_t slots[SIM_MAX_KEYS];
    size_t  count;
    size_t  cursor;
    uint32_t frame;
    bool    done_reported;
} sim_key_player_t;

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

/* 解析 "2,2,0" 形式的键槽序列：空格/逗号均可作分隔；越界槽号（< 0 或 >= 8）
 * 静默跳过，遇非法 token 即截断，已解析部分仍生效。 */
static void parse_key_script(const char * script, sim_key_player_t * player)
{
    memset(player, 0, sizeof(*player));
    if(script == NULL || script[0] == '\0') return;

    const char * p = script;
    while(*p != '\0' && player->count < SIM_MAX_KEYS) {
        while(*p == ' ' || *p == ',') p++;
        if(*p == '\0') break;
        char * end = NULL;
        long val = strtol(p, &end, 10);
        if(end == p) break;
        if(val >= 0 && val < (long)UI_KEYPAD_MAX_KEYS) {
            player->slots[player->count++] = (uint8_t)val;
        }
        p = end;
    }
}

static void sim_button_click_cb(lv_event_t * e)
{
    uint32_t slot = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    const ui_product_descriptor_t * desc = ui_product_get_descriptor();
    if(desc != NULL && desc->sim_hooks != NULL && desc->sim_hooks->on_sim_key_click != NULL) {
        if(desc->sim_hooks->on_sim_key_click((uint8_t)slot)) {
            return;
        }
    }
    ui_keypad_simulate_slot((uint8_t)slot);
}

/* 在产品界面之上创建虚拟按键浮层（仅模拟器构建调用）。
 * 挂到 lv_layer_sys()：系统层永远置顶且不随产品切屏销毁。 */
static void create_sim_key_overlay(const ui_product_descriptor_t * desc)
{
    if(desc == NULL || desc->keymap == NULL || desc->keymap->keys == NULL) return;
    const ui_keypad_config_t * km = desc->keymap;
    bool bottom_left = (desc->sim_hooks != NULL && desc->sim_hooks->sim_keys_bottom_left);
    int32_t offset_y = (desc->sim_hooks != NULL && desc->sim_hooks->sim_keys_offset_y != 0)
                           ? (int32_t)desc->sim_hooks->sim_keys_offset_y
                           : -8;

    lv_obj_t * bar = lv_obj_create(lv_layer_sys());
    lv_obj_set_size(bar, LV_SIZE_CONTENT, 58);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(bar, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_column(bar, 6, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x24272B), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_90, LV_PART_MAIN);
    lv_obj_set_style_border_width(bar, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, 6, LV_PART_MAIN);
    lv_obj_set_scrollable(bar, false);

    if(bottom_left) {
        lv_obj_align(bar, LV_ALIGN_BOTTOM_LEFT, 4, offset_y);
    } else {
        lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, offset_y);
    }

    for(uint8_t i = 0; i < km->key_count; i++) {
        lv_obj_t * btn = lv_button_create(bar);
        lv_obj_set_size(btn, km->keys[i].key == LV_KEY_ENTER ? 92 : 72, 42);
        lv_obj_set_style_radius(btn, 4, LV_PART_MAIN);
        /* 鼠标点击浮层按钮不得抢走键盘焦点组，否则产品按键导航会失效。 */
        lv_obj_set_click_focusable(btn, false);
        /* 键槽号经 uintptr_t 塞进指针型 user_data，避免为每个按钮分配堆内存。 */
        lv_obj_add_event_cb(btn, sim_button_click_cb, LV_EVENT_CLICKED,
                            (void *)(uintptr_t)km->keys[i].slot);

        lv_obj_t * lbl = lv_label_create(btn);
        lv_label_set_text(lbl, km->keys[i].sim_label ? km->keys[i].sim_label : "KEY");
        lv_obj_center(lbl);
    }
}

/* 填充模拟器启动参数：先取产品默认值再逐项覆盖。与真机不同，这里对非法
 * 数值采取宽容策略——解析失败静默保留默认值，方便回归脚本拼接命令行。 */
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
        } else if(strcmp(a, "--mock") == 0) {
            args->sim_mock = true;
        } else if(strcmp(a, "--ipc-selftest") == 0) {
            args->sim_ipc_selftest = true;
        } else if(strcmp(a, "--ipc-menu") == 0) {
            args->sim_ipc_selftest = true;
            args->sim_ipc_menu = true;
        } else if(strcmp(a, "--no-gnss") == 0) {
            args->sim_no_gnss = true;
        } else if(strcmp(a, "--no-compass") == 0) {
            args->sim_no_compass = true;
        } else if(strcmp(a, "--auto-exit") == 0) {
            args->sim_auto_exit = true;
        } else if(strcmp(a, "--keys") == 0 && i + 1 < argc) {
            args->sim_keys_script = argv[++i];
        } else if(strcmp(a, "--geo-dump") == 0 && i + 1 < argc) {
            /* 几何快照落盘：给回归测试采集基线用，和 --auto-exit 搭配即成为一次性导出。 */
            args->sim_geo_dump_path = argv[++i];
        } else if(strcmp(a, "--host-selftest") == 0) {
            /* 无回环网络的构建机上验证桥接控制面：进程内注入信封，不开监听。 */
            args->sim_host_selftest = true;
        } else if(strcmp(a, "--host-port") == 0 && i + 1 < argc) {
            /* 主控替身 TCP 桥接：0/缺省=关闭，等价于纯本地模拟器行为。 */
            (void)parse_int_simple(argv[++i], &args->sim_host_port);
        }
    }

    /* 未指定 -fb 时窗口尺寸 = 逻辑画布；指定后可模拟 rg26c 的带边条大屏。 */
    if(args->fb_w <= 0 || args->fb_h <= 0) {
        args->fb_w = args->canvas_w;
        args->fb_h = args->canvas_h;
    }
}

/* 模拟器入口：初始化 -> 主循环（IPC 事件 + 键脚本 + LVGL）-> 逆序回收。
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
    lv_sdl_mouse_create();

    ui_image_path_init(args.images_path);
    (void)ui_ipc_event_queue_init();
    /* 用模拟传输出站钩子替换 SysV 发送：请求帧只被记录/观测，不真正发往业务进程。 */
    ui_ipc_sim_transport_init();

    /* 主控替身桥接必须在 desc->init 之前启动：产品 init/on_ipc_ready 期间发出的
     * 首批请求（版本、外设能力等）要能被控制器看到，否则只能落到本地回环。
     * 启用时 rg_sim 的 on_sim_start 会跳过 sim_tx_loopback_cb，改由本桥接应答。 */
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

    create_sim_key_overlay(desc);

    if(desc->sim_hooks != NULL) {
        if(desc->sim_hooks->on_sim_start != NULL) {
            desc->sim_hooks->on_sim_start(&args);
        }
        if(args.sim_mock && desc->sim_hooks->on_sim_mock != NULL) {
            desc->sim_hooks->on_sim_mock(&args, UI_SIMULATOR_MOCK_DIR);
        }
    }

    sim_key_player_t player;
    parse_key_script(args.sim_keys_script, &player);

    uint32_t idle_ticks_after_drain = 0U;
    uint32_t host_frame = 0U;
    bool host_selftest_done = false;
    bool geo_dumped = false;
    while(lv_display_get_default() != NULL) {
        /* 先推进控制器桥接：本 tick 收到的 IPC 帧同行内被下面的 dispatch 消化。 */
        ui_sim_host_bridge_pump();
        if(ui_sim_host_bridge_quit_requested()) break;

        ROE_SIZE consumed = ui_ipc_process_pending_events();

        /* 键脚本节奏（循环周期按 SDL_Delay 钳位 1..16ms，约 60fps）：
         * 首键延迟 15 帧等首屏/自检动画稳定，此后每 8 帧注入一键，
         * 保证 LVGL 能分辨出独立的 按下->释放 两个读周期。 */
        if(player.count > 0U) {
            player.frame++;
            if(player.cursor < player.count && player.frame >= 15U &&
               ((player.frame - 15U) % 8U) == 0U) {
                uint8_t slot = player.slots[player.cursor++];
                UI_LOG_USER("[SIM][KEY] inject slot:%u (%u/%u)",
                            (unsigned)slot, (unsigned)player.cursor, (unsigned)player.count);
                ui_keypad_simulate_slot(slot);
            } else if(player.cursor >= player.count && !player.done_reported &&
                      player.frame >= 15U + (uint32_t)player.count * 8U + 10U) {
                /* 末键后再留 18 帧余量（首键 15 帧，每 8 帧一键，末键在 15+(count-1)*8，
                 * 终止于 15+count*8+10），让最后一次按键引发的界面刷新完成。 */
                player.done_reported = true;
                if(desc->sim_hooks != NULL && desc->sim_hooks->on_sim_keys_done != NULL) {
                    desc->sim_hooks->on_sim_keys_done(&args);
                }
                if(args.sim_auto_exit) break;
            }
        } else if(args.sim_auto_exit && args.sim_host_port <= 0) {
            /* 桥接模式下生命周期归控制器（QUIT op），禁用空转自动退出。 */
            /* 无键脚本的自检模式：累计 20 个无事件空循环即认为注入帧已全部
             * 消化完毕，触发诊断回调后自动退出（headless 回归依赖此判据）。 */
            if(consumed == 0U) idle_ticks_after_drain++;
            if(idle_ticks_after_drain >= 20U) {
                if(desc->sim_hooks != NULL && desc->sim_hooks->on_sim_keys_done != NULL) {
                    desc->sim_hooks->on_sim_keys_done(&args);
                }
                break;
            }
        }

        uint32_t delay = lv_timer_handler();

        /* 前 3 帧后布局才稳定，几何坐标/自检都以此为准。
         *   --geo-dump PATH   落盘一次几何快照（回归基线采集），不退出；
         *   --host-selftest   进程内跑一遍桥接控制面，随后退出。 */
        if(++host_frame >= 3U) {
            if(!geo_dumped && args.sim_geo_dump_path != NULL) {
                geo_dumped = true;
                int bytes = ui_sim_geo_dump_to_file(args.sim_geo_dump_path);
                if(bytes < 0) {
                    UI_LOG_ERROR("[SIM][GEO] dump failed (%s)", args.sim_geo_dump_path);
                } else {
                    UI_LOG_USER("[SIM][GEO] dump %d bytes -> %s", bytes, args.sim_geo_dump_path);
                }
            }
            if(!host_selftest_done && args.sim_host_selftest) {
                host_selftest_done = true;
                (void)ui_sim_host_bridge_selftest(&args, desc);
                break;
            }
        }

        /* 钳位到 [1,16]ms：0 会忙轮询，过大则键脚本帧节奏失准；16ms ≈ 60fps 上限。 */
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

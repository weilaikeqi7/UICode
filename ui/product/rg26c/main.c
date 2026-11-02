/*
 * RG26C 真机入口（Linux / hi3519 fbdev）。
 *
 * 与 ZK1756 的 main.c 保持同一套结构：共享 ui_runtime 负责
 * 「收包线程 + UI 线程 + 信号线程」，本文件只做参数解析、显示初始化和 UI 装配。
 *
 * 迁入说明：老工程 main.c 是「main 线程跑 lv_timer_handler + 自建 IPC 线程」，
 * 参数是 7 个位置参数；这里统一成共享的长参数形式（--lang/--selfpass/...），
 * 老参数含义一一对应，见 usage()。
 */

#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <pthread.h>
#include <getopt.h>

#include "lvgl/lvgl.h"

#include "ui.h"
#include "ui/core/types.h"
#include "ui/runtime/ui_runtime.h"
#include "ui/platform/image_path.h"

GlobalParameters global_parameters = {
    .send_msg_queue_id = -1,
    .recv_msg_queue_id = -1,
    .ipc_ready = 0,
    .g_quit = 0,
};

AppArgs app_args;

static void app_args_init(AppArgs * args)
{
    args->language_index = 0;
    args->self_pass_index = 0;
    args->send_key = 2027;
    args->recv_key = 2026;
    /* 默认画布 1024x768。只有 960x720 这一种画布会启用「带外部硬件按键」接法：
     *   960x720 且底层 1280x720 -> 多出的 320px 全在左右两条竖边（各 160），
     *   底部 48px 按键条叠在画布上，内容区高 720-48=672；
     * 其它分辨率（含默认 1024x768）一律按默认全屏处理，不画按键边条。
     * 判定只看传入的画布尺寸，见 ui_app.c 的 args.res_is_same。 */
    args->set_w_res = 1024;
    args->set_h_res = 768;
    args->fonts_path = "./assets/fonts/";
    /* 播放列表默认缩略图（4x3 网格），与 ZK1756/BS7535 一致。 */
    args->images_path = NULL;
    args->playback_view = PLAYBACK_VIEW_THUMBNAIL;
}

static void usage(void)
{
    LV_LOG_USER("\nUsage: rg26cUi [OPTIONS]\n"
                "Options:\n"
                "   -l,--lang       NUM      language index (0=zh 1=en 2=ru 3=ar)\n"
                "   -p,--selfpass   NUM      self-check page index\n"
                "   -s,--sendkey    NUM      send queue key\n"
                "   -r,--recvkey    NUM      receive queue key\n"
                "   -W,--width      NUM      screen width\n"
                "   -H,--height     NUM      screen height\n"
                "   -f,--fontpath   PATH     font assets directory\n"
                "   -i,--imagepath  PATH     image assets directory\n"
                "   -v,--playview   0|1      playback list view: 0=table 1=thumbnail (default)\n"
                "   -h,--help                show this help\n\n"
                "Examples:\n"
                "./rg26cUi -l 0 -p 1 -s 2027 -r 2026 -f /mnt/data/app/assets/fonts/\n"
                "    default canvas 1024x768 (fb 1024x768, no button bars)\n"
                "./rg26cUi -W 960 -H 720\n"
                "    canvas 960x720 on fb 1280x720: 160px key bars on both sides,\n"
                "    bottom 48px key bar overlays the canvas (content height 672)\n");
}

static int parse_init(const char * optstr, int * out_val)
{
    if(optstr == NULL || out_val == NULL) {
        LV_LOG_ERROR("[APP][ARGS] invalid parser argument");
        return -1;
    }

    char * endptr = NULL;
    errno = 0;
    long val = strtol(optstr, &endptr, 10);
    if(endptr == optstr || *endptr != '\0' || errno == ERANGE ||
       val < INT_MIN || val > INT_MAX) {
        LV_LOG_ERROR("[APP][ARGS] expected integer, got %s", optstr);
        return -1;
    }
    *out_val = (int)val;
    return 0;
}

static int lv_linux_disp_init(void)
{
    const char * device = "/dev/fb0";
    lv_display_t * disp = lv_linux_fbdev_create();
    if(disp == NULL) {
        LV_LOG_ERROR("[APP][DISPLAY] failed to create framebuffer display");
        return -1;
    }

    /* 与 ZK1756 一致：LVGL 9.6 会无条件调 FBIOBLANK，该 framebuffer 未实现，
     * 必须在 set_file 之前跳过，否则初始化失败。 */
    lv_linux_fbdev_set_skip_unblank(disp, true);
    lv_linux_fbdev_set_file(disp, device);

    /* set_file() 对 32bpp 一律改成 XRGB8888（第 4 字节固定 0），而该 framebuffer
     * 的 transp.len 为 8，透明像素会被写成全黑，所以锁回 ARGB8888。
     * 红蓝不用强制：实测 red.offset=16 > blue.offset=0，驱动自己判定为 RGB，
     * swap_rb 保持 false。 */
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_ARGB8888);

    return 0;
}

int main(int argc, char * argv[])
{
    sigset_t sig_set;
    int opt;

    app_args_init(&app_args);
    static const struct option long_opts[] = {
        {"lang", required_argument, NULL, 'l'},
        {"selfpass", required_argument, NULL, 'p'},
        {"sendkey", required_argument, NULL, 's'},
        {"recvkey", required_argument, NULL, 'r'},
        {"width", required_argument, NULL, 'W'},
        {"height", required_argument, NULL, 'H'},
        {"fontpath", required_argument, NULL, 'f'},
        {"imagepath", required_argument, NULL, 'i'},
        {"playview", required_argument, NULL, 'v'},
        {"help", no_argument, NULL, 'h'},
    };
    while((opt = getopt_long(argc, argv, "l:p:s:r:W:H:f:i:v:h", long_opts, NULL)) != -1) {
        switch(opt) {
        case 'l':
            if(parse_init(optarg, &app_args.language_index)) { usage(); return 1; }
            break;
        case 'p':
            if(parse_init(optarg, &app_args.self_pass_index)) { usage(); return 1; }
            break;
        case 's':
            if(parse_init(optarg, &app_args.send_key)) { usage(); return 1; }
            break;
        case 'r':
            if(parse_init(optarg, &app_args.recv_key)) { usage(); return 1; }
            break;
        case 'W':
            if(parse_init(optarg, &app_args.set_w_res)) { usage(); return 1; }
            break;
        case 'H':
            if(parse_init(optarg, &app_args.set_h_res)) { usage(); return 1; }
            break;
        case 'f':
            app_args.fonts_path = optarg;
            break;
        case 'i':
            app_args.images_path = optarg;
            break;
        case 'v': {
            int view = 0;
            if(parse_init(optarg, &view) || (view != 0 && view != 1)) {
                LV_LOG_ERROR("[APP][ARGS] --playview expects 0 (table) or 1 (thumbnail)");
                usage();
                return 1;
            }
            app_args.playback_view = (view == 1) ? PLAYBACK_VIEW_THUMBNAIL : PLAYBACK_VIEW_TABLE;
            break;
        }
        case 'h':
            usage();
            return 0;
        case '?':
            usage();
            return 1;
        default:
            break;
        }
    }

    sigemptyset(&sig_set);
    sigaddset(&sig_set, SIGINT);
    sigaddset(&sig_set, SIGTSTP);
    sigaddset(&sig_set, SIGTERM);
    if(pthread_sigmask(SIG_BLOCK, &sig_set, NULL) != 0) {
        LV_LOG_ERROR("[APP][INIT] failed to block process signals");
        return 1;
    }

    lv_init();
    ui_image_path_init(app_args.images_path);
    if(lv_linux_disp_init() != 0) {
        lv_deinit();
        return 1;
    }
    ui_init();
    if(ui_runtime_run_linux(&global_parameters) != ROE_SUCCESS) {
        LV_LOG_ERROR("[APP][EXIT] application runtime stopped with an error");
    }

    ui_destroy();
    lv_deinit();

    return 0;
}

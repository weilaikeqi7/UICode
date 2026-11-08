#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <pthread.h>
#include "lvgl/lvgl.h"
#include "generated/core/ui.h"
#include "ui/core/app_state.h"
#include <getopt.h>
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
    args->language_index = 1; /* 默认英文（与界面源文本一致） */
    args->self_pass_index = 0;
    args->send_key = 2027;
    args->recv_key = 2026;
    args->set_w_res = 1280;
    args->set_h_res = 1024;
    args->fonts_path = "./assets/fonts/";
    args->images_path = NULL;
    args->lang_path = NULL;
    args->playback_view = PLAYBACK_VIEW_THUMBNAIL;
}

static void usage(void)
{
    LV_LOG_USER("\nUsage: lv_demo [OPTIONS]\n"
                "Options:\n"
                "   -l,--lang       NUM      language index\n"
                "   -p,--selfpass   NUM      self-check page index\n"
                "   -s,--sendkey    NUM      send key number\n"
                "   -r,--recvkey    NUM      receive number\n"
                "   -W,--width      NUM      set screen width resolution\n"
                "   -H,--height     NUM      set screen height resolution\n"
                "   -f,--fontpath   NUM      font assets directory path\n"
                "   -i,--imagepath  PATH     image assets directory path\n"
                "   -L,--langpath   PATH     language pack directory path\n"
                "   -v,--playview   NUM      playback list style: 0=table (default), 1=thumbnail\n"
                "   -h,--help       NUM      show this help\n\n"
                "Examples:\n"
                "./lv_demo --lang 0 --selfpass 1 -s 2027 -r 2026 -W 1280 -H 1024 -f /mnt/data/app/assets/fonts/\n"
                "./lv_demo ... --playview 1\n");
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
    /* endptr==optstr: 完全不是数字; *endptr!='\0':后面带多余字符 */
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

    /* LVGL 9.6 calls FBIOBLANK unconditionally (9.5 had it commented out); this
     * framebuffer does not implement it, so skip the ioctl to match the
     * pre-upgrade behaviour. Must be called BEFORE lv_linux_fbdev_set_file(). */
    lv_linux_fbdev_set_skip_unblank(disp, true);

    lv_linux_fbdev_set_file(disp, device);

    /* set_file() maps every 32bpp framebuffer to XRGB8888, whose 4th byte is
     * fixed at 0x00. This framebuffer reports transp.length = 8, so transparent
     * pixels would be written as black; pin ARGB8888 back.
     * No R/B override: the device reports red.offset = 16 > blue.offset = 0, so
     * the driver already leaves swap_rb false. */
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
        {"langpath", required_argument, NULL, 'L'},
        {"playview", required_argument, NULL, 'v'},
        {"help", no_argument, NULL, 'h'},
    };
    while((opt = getopt_long(argc, argv, "l:p:s:r:W:H:f:i:L:v:h", long_opts, NULL)) != -1) {
        switch(opt) {
        case 'l':
            if(parse_init(optarg, &app_args.language_index)) {
                usage();
                return 1;
            }
            break;
        case 'p':
            if(parse_init(optarg, &app_args.self_pass_index)) {
                usage();
                return 1;
            }
            break;
        case 's':
            if(parse_init(optarg, &app_args.send_key)) {
                usage();
                return 1;
            }
            break;
        case 'r':
            if(parse_init(optarg, &app_args.recv_key)) {
                usage();
                return 1;
            }
            break;
        case 'W':
            if(parse_init(optarg, &app_args.set_w_res)) {
                usage();
                return 1;
            }
            break;
        case 'H':
            if(parse_init(optarg, &app_args.set_h_res)) {
                usage();
                return 1;
            }
            break;
        case 'f':
            app_args.fonts_path = optarg;
            break;
        case 'i':
            app_args.images_path = optarg;
            break;
        case 'L':
            app_args.lang_path = optarg;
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
    app_state_init_defaults();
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

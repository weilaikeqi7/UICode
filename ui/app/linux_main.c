#include "ui/app/product_descriptor.h"
#include "ui/base/app_args.h"
#include "ui/base/image_path.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"

#include "lvgl/lvgl.h"

#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

static int parse_int_arg(const char * optstr, int * out_val)
{
    if(optstr == NULL || out_val == NULL) return -1;
    char * endptr = NULL;
    errno = 0;
    long val = strtol(optstr, &endptr, 10);
    if(endptr == optstr || *endptr != '\0' || errno == ERANGE ||
       val < INT_MIN || val > INT_MAX) {
        UI_LOG_ERROR("[APP][ARGS] expected integer, got '%s'", optstr);
        return -1;
    }
    *out_val = (int)val;
    return 0;
}

static void print_usage(const ui_product_descriptor_t * desc)
{
    UI_LOG_USER(
        "\nUsage: %s [OPTIONS]\n"
        "Options:\n"
        "   -l,--lang       NUM   language ID (default: %d)\n"
        "   -p,--selfpass   NUM   0=skip self-test, non-zero=show self-test page\n"
        "   -s,--sendkey    NUM   SysV send queue key (default: 2027)\n"
        "   -r,--recvkey    NUM   SysV recv queue key (default: 2026)\n"
        "   -W,--width      NUM   canvas width (default: %u)\n"
        "   -H,--height     NUM   canvas height (default: %u)\n"
        "   -f,--fontpath   PATH  font assets directory (default: ./assets/fonts/)\n"
        "   -i,--imagepath  PATH  image assets directory override\n"
        "   -L,--langpath   PATH  language pack directory override\n"
        "   -v,--playview   NUM   playback view: 0=table, 1=thumbnail (default: 1)\n"
        "   -h,--help             show this help\n",
        desc->display_name, desc->default_language_id,
        (unsigned)desc->default_width, (unsigned)desc->default_height);
}

static int init_linux_fbdev(void)
{
    lv_display_t * disp = lv_linux_fbdev_create();
    if(disp == NULL) {
        UI_LOG_ERROR("[APP][DISPLAY] failed to create /dev/fb0 display");
        return -1;
    }
    /* LVGL 9.6 必须先 skip_unblank 再 set_file，并锁定 ARGB8888 避免全屏黑底。 */
    lv_linux_fbdev_set_skip_unblank(disp, true);
    lv_linux_fbdev_set_file(disp, "/dev/fb0");
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_ARGB8888);
    return 0;
}

int main(int argc, char * argv[])
{
    const ui_product_descriptor_t * desc = ui_product_get_descriptor();
    if(desc == NULL) return 1;

    ui_app_args_t args;
    memset(&args, 0, sizeof(args));
    args.language_index = desc->default_language_id;
    args.self_pass_index = 0;
    args.send_key = 2027;
    args.recv_key = 2026;
    args.canvas_w = (int)desc->default_width;
    args.canvas_h = (int)desc->default_height;
    args.fonts_path = "./assets/fonts/";
    args.images_path = NULL;
    args.lang_path = NULL;
    args.playback_view = UI_PLAYBACK_VIEW_THUMBNAIL;

    /* 修正全部产品旧 main.c 缺少结尾 {0, 0, 0, 0} 哨兵的 UB。 */
    static const struct option long_opts[] = {
        {"lang",      required_argument, NULL, 'l'},
        {"selfpass",  required_argument, NULL, 'p'},
        {"sendkey",   required_argument, NULL, 's'},
        {"recvkey",   required_argument, NULL, 'r'},
        {"width",     required_argument, NULL, 'W'},
        {"height",    required_argument, NULL, 'H'},
        {"fontpath",  required_argument, NULL, 'f'},
        {"imagepath", required_argument, NULL, 'i'},
        {"langpath",  required_argument, NULL, 'L'},
        {"playview",  required_argument, NULL, 'v'},
        {"help",      no_argument,       NULL, 'h'},
        {NULL,        0,                 NULL,  0 },
    };

    int opt;
    while((opt = getopt_long(argc, argv, "l:p:s:r:W:H:f:i:L:v:h", long_opts, NULL)) != -1) {
        switch(opt) {
        case 'l':
            if(parse_int_arg(optarg, &args.language_index) != 0) { print_usage(desc); return 1; }
            break;
        case 'p':
            if(parse_int_arg(optarg, &args.self_pass_index) != 0) { print_usage(desc); return 1; }
            break;
        case 's':
            if(parse_int_arg(optarg, &args.send_key) != 0) { print_usage(desc); return 1; }
            break;
        case 'r':
            if(parse_int_arg(optarg, &args.recv_key) != 0) { print_usage(desc); return 1; }
            break;
        case 'W':
            if(parse_int_arg(optarg, &args.canvas_w) != 0) { print_usage(desc); return 1; }
            break;
        case 'H':
            if(parse_int_arg(optarg, &args.canvas_h) != 0) { print_usage(desc); return 1; }
            break;
        case 'f':
            args.fonts_path = optarg;
            break;
        case 'i':
            args.images_path = optarg;
            break;
        case 'L':
            args.lang_path = optarg;
            break;
        case 'v': {
            int pv = 1;
            if(parse_int_arg(optarg, &pv) != 0 || (pv != 0 && pv != 1)) {
                print_usage(desc);
                return 1;
            }
            args.playback_view = (ui_playback_view_mode_t)pv;
            break;
        }
        case 'h':
            print_usage(desc);
            return 0;
        default:
            print_usage(desc);
            return 1;
        }
    }

    sigset_t sig_set;
    sigemptyset(&sig_set);
    sigaddset(&sig_set, SIGINT);
    sigaddset(&sig_set, SIGTSTP);
    sigaddset(&sig_set, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &sig_set, NULL);

    lv_init();
    if(init_linux_fbdev() != 0) {
        lv_deinit();
        return 1;
    }

    lv_display_t * disp = lv_display_get_default();
    args.fb_w = (int)lv_display_get_horizontal_resolution(disp);
    args.fb_h = (int)lv_display_get_vertical_resolution(disp);

    ui_image_path_init(args.images_path);
    ui_keypad_set_config(desc->keymap);
    ui_keypad_init();

    if(desc->init(&args) != ROE_SUCCESS) {
        UI_LOG_ERROR("[APP][INIT] product init failed (%s)", desc->display_name);
        ui_keypad_deinit();
        lv_deinit();
        return 1;
    }

    ui_runtime_ctx_t runtime = {
        .send_msg_queue_id = -1,
        .recv_msg_queue_id = -1,
        .ipc_ready = 0,
        .quit = 0,
    };
    ROE_S32 rc = ui_runtime_run_linux(desc, &args, &runtime);

    if(desc->deinit != NULL) desc->deinit();
    ui_keypad_deinit();
    lv_deinit();
    return rc == ROE_SUCCESS ? 0 : 1;
}

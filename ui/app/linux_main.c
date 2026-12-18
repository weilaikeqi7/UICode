/*
 * Layer 3b 宿主入口：Linux/Hi3519 真机唯一 main()。
 * 职责：解析命令行 -> 初始化 LVGL/FBDEV 显示与逻辑按键 -> 通过产品描述符
 * ui_product_get_descriptor() 多态调用产品 init/deinit，本文件不包含任何
 * 具体产品头文件。初始化完成后把控制权交给 runtime_linux.c 的三线程运行时
 * （ui/rx/signal），自身阻塞至退出再按序回收。仅在真机构建中编译。
 */
#include "ui/app/product_descriptor.h"
#include "ui/base/app_args.h"
#include "ui/base/build_info.h"
#include "ui/base/image_path.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"

#include "lvgl/lvgl.h"

#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <limits.h>
#include <linux/fb.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

/* 严格十进制整数解析：拒绝空串、尾随垃圾字符、溢出 long 或超出 int 范围，
 * 失败返回 -1 且不写 out_val。真机参数错误直接退出，避免带着错误配置运行。 */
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

/* 创建 /dev/fb0 显示后端（LVGL lv_linux_fbdev.c，当前 lv_conf.h 配为单缓冲 192 行局部渲染 PARTIAL）。
 * 注：lv_linux_fbdev_set_file() 当前不返回打开失败状态。 */
static int init_linux_fbdev(void)
{
    /* lv_linux_fbdev_set_file() 不回报打开失败：先自行探测设备与像素格式，
     * 避免静默黑屏或 16bpp 板卡上 ARGB8888 花屏。 */
    int fd = open("/dev/fb0", O_RDWR);
    if(fd < 0) {
        UI_LOG_ERROR("[APP][DISPLAY] open /dev/fb0 failed errno:%d", errno);
        return -1;
    }
    struct fb_var_screeninfo vinfo;
    if(ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) != 0) {
        UI_LOG_ERROR("[APP][DISPLAY] FBIOGET_VSCREENINFO failed errno:%d", errno);
        close(fd);
        return -1;
    }
    close(fd);
    if(vinfo.bits_per_pixel != 32U) {
        UI_LOG_ERROR("[APP][DISPLAY] unsupported fb bpp:%u (expect 32 for ARGB8888)",
                     (unsigned)vinfo.bits_per_pixel);
        return -1;
    }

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

/* 真机入口：单线程完成全部初始化后进入 ui_runtime_run_linux() 阻塞运行，
 * 返回后按 产品 deinit -> 按键 -> LVGL 的逆序回收。退出码 0=正常，1=失败。 */
int main(int argc, char * argv[])
{
    /* 先打构建时间：描述符缺失或初始化失败时，现场也能确认刷的是哪个包。 */
    ui_build_info_log();

    const ui_product_descriptor_t * desc = ui_product_get_descriptor();
    if(desc == NULL) return 1;

    ui_app_args_t args;
    memset(&args, 0, sizeof(args));
    args.language_index = desc->default_language_id;
    args.self_pass_index = 0;
    /* 9341 协议约定的默认 SysV 队列 Key：UI 发往 2027、从 2026 收，与业务进程配对。 */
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

    /* 参数范围校验：SysV key 必须为正，画布尺寸限定在 1..4096。 */
    if(args.send_key <= 0 || args.recv_key <= 0 || args.send_key == args.recv_key) {
        UI_LOG_ERROR("[APP][ARGS] invalid queue keys send:%d recv:%d", args.send_key, args.recv_key);
        print_usage(desc);
        return 1;
    }
    if(args.canvas_w <= 0 || args.canvas_w > 4096 || args.canvas_h <= 0 || args.canvas_h > 4096) {
        UI_LOG_ERROR("[APP][ARGS] invalid canvas %dx%d", args.canvas_w, args.canvas_h);
        print_usage(desc);
        return 1;
    }

    /* 必须在创建任何线程之前屏蔽这三个信号：pthread 新线程继承本线程掩码，
     * 从而保证只有 runtime 的 signal_thread 通过 sigwait 同步接收它们。 */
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
    /* fb 尺寸取自驱动实际分辨率，可能大于逻辑画布（如 rg26c 960x720 画布
     * 居中显示在 1280x720 屏上，两侧留给硬件按键边条）。 */
    args.fb_w = (int)lv_display_get_horizontal_resolution(disp);
    args.fb_h = (int)lv_display_get_vertical_resolution(disp);

    ui_image_path_init(args.images_path);
    ui_keypad_set_config(desc->keymap);
    ui_keypad_init();

    /* 产品 init 内部完成字体/i18n/首屏构建及按键分组绑定；失败按逆序回收。 */
    if(desc->init(&args) != ROE_SUCCESS) {
        UI_LOG_ERROR("[APP][INIT] product init failed (%s)", desc->display_name);
        ui_keypad_deinit();
        lv_deinit();
        return 1;
    }

    /* 队列 id 置 -1 表示尚未打开，由 ui_ipc_sysv_open() 填充。 */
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

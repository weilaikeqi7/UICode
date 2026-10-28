/*
 * RG26C 模拟器入口（Windows + SDL2）。
 *
 * 与真机入口的差别只有显示/输入后端：
 *   - 显示：lv_sdl_window_create
 *   - 输入：屏幕底部三个按钮模拟硬件按键（0=ENTER 1=UP 2=DOWN，与老工程键序一致）
 *   - IPC：共享层的 Windows stub 会把所有发送变成空操作，收包线程不启动，
 *          因此 ui_init() 里注册的产品分发不会被触发，界面上手动翻菜单即可。
 */

#include "lvgl/lvgl.h"
#include "lvgl/drivers/sdl/lv_sdl_mouse.h"
#include "lvgl/drivers/sdl/lv_sdl_window.h"

#include "ui.h"
#include "ui/core/types.h"
#include "business/app/msgNotify.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GlobalParameters global_parameters = {
    .send_msg_queue_id = -1,
    .recv_msg_queue_id = -1,
    .ipc_ready = 1,
    .g_quit = 0,
};

AppArgs app_args = {
    .language_index = 0,
    .self_pass_index = 0,
    .send_key = 2027,
    .recv_key = 2026,
    .set_w_res = 1024, /* 默认画布 1024x768，与底层 fb 一致：不画边条 */
    .set_h_res = 768,
    .fonts_path = UI_SIMULATOR_FONT_PATH,
    .playback_view = PLAYBACK_VIEW_TABLE,
};

/* 模拟「底层实际分辨率」。
 *
 * 真机上 fb 由 /dev/fb0 决定，可能比传入的画布大（例如传入 960x720、底层 1280x768），
 * 多出来的 320x48 区域用来画硬件按键边条。模拟器默认让底层等于画布（res_is_same=1），
 * 用 --fb 1280x768 可以复现第二种接法，用来核对边条版面。 */
static uint32_t sim_fb_w = 0;
static uint32_t sim_fb_h = 0;

typedef struct {
    const char * label;
    uint8_t key_index;
} SimulatorKey;

/*
 * 模拟器参数。只实现真机里会影响界面表现的那几个：
 *   -l/--lang 0..3   语言（0=zh 1=en 2=ru 3=ar）
 *   -p/--selfpass 0|1 直接进自检页
 *   -W/--width / -H/--height   窗口尺寸
 */
static int simulator_parse_int(const char * text, int * out_val)
{
    if(text == NULL || out_val == NULL) return -1;
    char * endptr = NULL;
    long val = strtol(text, &endptr, 10);
    if(endptr == text || *endptr != '\0' || val < 0 || val > 4096) return -1;
    *out_val = (int)val;
    return 0;
}

static void simulator_parse_args(int argc, char ** argv)
{
    for(int i = 1; i < argc; i++) {
        const char * arg = argv[i];
        const char * value = (i + 1 < argc) ? argv[i + 1] : NULL;
        int parsed = 0;

        if(strcmp(arg, "-l") == 0 || strcmp(arg, "--lang") == 0) {
            if(simulator_parse_int(value, &parsed) == 0) {
                app_args.language_index = parsed;
                i++;
            } else {
                LV_LOG_ERROR("[SIM][ARGS] --lang expects 0..3");
            }
        } else if(strcmp(arg, "-p") == 0 || strcmp(arg, "--selfpass") == 0) {
            if(simulator_parse_int(value, &parsed) == 0) {
                app_args.self_pass_index = parsed;
                i++;
            } else {
                LV_LOG_ERROR("[SIM][ARGS] --selfpass expects 0 or 1");
            }
        } else if(strcmp(arg, "-W") == 0 || strcmp(arg, "--width") == 0) {
            if(simulator_parse_int(value, &parsed) == 0 && parsed > 0) {
                app_args.set_w_res = parsed;
                i++;
            }
        } else if(strcmp(arg, "-H") == 0 || strcmp(arg, "--height") == 0) {
            if(simulator_parse_int(value, &parsed) == 0 && parsed > 0) {
                app_args.set_h_res = parsed;
                i++;
            }
        } else if(strcmp(arg, "-fb") == 0 || strcmp(arg, "--fb") == 0) {
            int fw = 0;
            int fh = 0;
            if(value != NULL && sscanf(value, "%dx%d", &fw, &fh) == 2 && fw > 0 && fh > 0) {
                sim_fb_w = (uint32_t)fw;
                sim_fb_h = (uint32_t)fh;
                i++;
            } else {
                LV_LOG_ERROR("[SIM][ARGS] --fb expects WxH, e.g. 1280x768");
            }
        } else {
            LV_LOG_WARN("[SIM][ARGS] ignore unknown option:%s", arg);
        }
    }
    LV_LOG_USER("[SIM][ARGS] lang:%d selfpass:%d canvas:%dx%d fb:%s",
                (int)app_args.language_index,
                (int)app_args.self_pass_index,
                (int)app_args.set_w_res,
                (int)app_args.set_h_res,
                (sim_fb_w != 0U) ? "custom(--fb)" : "same-as-canvas");
}

static const SimulatorKey simulator_keys[] = {
    {"UP", 1U},
    {"ENTER", 0U},
    {"DOWN", 2U},
};

static void simulator_key_clicked(lv_event_t * event)
{
    const SimulatorKey * key = lv_event_get_user_data(event);
    if(key == NULL) return;

    /* 真机上菜单的开关由主控下发 MSG_4_NOTIFY_MAIN_MENU_OPERATE 驱动
     * （见 business/app/msgNotify.c:set_menu_display）。模拟器没有 IPC，
     * 这里用 ENTER 本地复现同一个动作，否则按键只能在当前页面里移动焦点。 */
    if(key->key_index == 0U && ui_Menu != NULL && lv_obj_is_hidden(ui_Menu)) {
        ui_display_menu();
    }

    lv_port_indev_simulate_key(key->key_index);
}

static void create_simulator_key_buttons(void)
{
    /* 带边条模式下，真机底部那条 48px 是硬件按键区，模拟器的 ENTER/UP/DOWN
     * 按钮放在左侧边条里，免得盖住 ui_Bottom_Button。 */
    const bool framed = (args.set_w_res != args.get_w_res || args.set_h_res != args.get_h_res);

    lv_obj_t * panel = lv_obj_create(lv_layer_top());
    lv_obj_set_size(panel, LV_SIZE_CONTENT, 58);
    lv_obj_align(panel, framed ? LV_ALIGN_BOTTOM_LEFT : LV_ALIGN_BOTTOM_MID, framed ? 4 : 0, -8);
    lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(panel, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_column(panel, 6, LV_PART_MAIN);
    lv_obj_set_style_radius(panel, 6, LV_PART_MAIN);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0x24272B), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(panel, LV_OPA_90, LV_PART_MAIN);
    lv_obj_set_scrollable(panel, false);

    for(uint32_t i = 0; i < sizeof(simulator_keys) / sizeof(simulator_keys[0]); ++i) {
        lv_obj_t * button = lv_button_create(panel);
        lv_obj_set_size(button, i == 1U ? 92 : 72, 42);
        lv_obj_set_style_radius(button, 4, LV_PART_MAIN);
        lv_obj_add_event_cb(button, simulator_key_clicked, LV_EVENT_PRESSED, (void *)&simulator_keys[i]);

        lv_obj_t * label = lv_label_create(button);
        lv_label_set_text(label, simulator_keys[i].label);
        lv_obj_center(label);
    }
}

/*
 * 模拟器外设注入。
 *
 * 真机上菜单图标不是在 SquareLine 生成代码里创建的，而是在
 * business/app/msgNotify.c:set_perpheral_data() 里按主控上报的外设清单
 * 动态创建（ui_MP1I[]）。模拟器没有 IPC，若不注入，菜单打开后是空的。
 * 这里塞一份「外设齐全」的报文，等价于真机收到 MSG_4_NOTIFY_PERIPHERALS。
 */
static void rg26c_simulator_seed_peripherals(void)
{
    NotifyPeripherals_st periph = {0};
    periph.head.version = 1U;
    periph.cameraViNum = 1U;
    periph.lowLigthViNum = 1U;
    periph.infraredViNum = 1U;
    periph.fusionStatus = 1U;
    periph.mainDisplayNum = 1U;
    periph.audioInputNum = 1U;
    periph.audioOutputNum = 1U;
    periph.usbNum = 1U;
    periph.wifiNum = 1U;
    periph.compassNum = 1U;
    periph.gns = 1U;
    periph.rangeFinderNum = 1U;
    periph.holder = 1U;

    set_perpheral_data(&periph);
}

int main(int argc, char ** argv)
{
    simulator_parse_args(argc, argv);

    lv_init();

    /* 窗口尺寸 = 底层实际分辨率。ui_init() 里会比较 canvas 与底层：
     * 相等则整屏铺满，不画边条；不等则画硬件按键边条（真机第二种接法）。 */
    uint32_t win_w = (sim_fb_w != 0U) ? sim_fb_w : (uint32_t)app_args.set_w_res;
    uint32_t win_h = (sim_fb_h != 0U) ? sim_fb_h : (uint32_t)app_args.set_h_res;
    lv_display_t * display = lv_sdl_window_create((int)win_w, (int)win_h);
    if(display == NULL) return 1;

    lv_sdl_window_set_title(display, "RG26C UI Simulator");
    lv_sdl_mouse_create();

    ui_init();
    rg26c_simulator_seed_peripherals();
    create_simulator_key_buttons();

    for(;;) {
        uint32_t delay_ms = lv_timer_handler();
        if(delay_ms < 1U) delay_ms = 1U;
        if(delay_ms > 20U) delay_ms = 20U;
        lv_delay_ms(delay_ms);
    }
}

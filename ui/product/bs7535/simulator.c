#include "lvgl/lvgl.h"
#include "lvgl/drivers/sdl/lv_sdl_mouse.h"
#include "lvgl/drivers/sdl/lv_sdl_window.h"
#include "generated/core/ui.h"
#include "ui/core/app_state.h"
#include "business/playback/playback_mock.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ui/platform/image_path.h"

#define SIMULATOR_WIDTH  1280
#define SIMULATOR_HEIGHT 1024

GlobalParameters global_parameters = {
    .send_msg_queue_id = -1,
    .recv_msg_queue_id = -1,
    .ipc_ready = 1,
    .g_quit = 0,
};

AppArgs app_args = {
    .language_index = 1,
    .self_pass_index = 0,
    .send_key = 2027,
    .recv_key = 2026,
    .set_w_res = SIMULATOR_WIDTH,
    .set_h_res = SIMULATOR_HEIGHT,
    .fonts_path = UI_SIMULATOR_FONT_PATH,
    .images_path = UI_SIMULATOR_IMAGE_PATH,
    .lang_path = UI_SIMULATOR_LANG_PATH,
    .playback_view = PLAYBACK_VIEW_THUMBNAIL,
};

static int s_mock_playback;
static int s_view_explicit;

/*
 * 模拟器参数解析。
 *   --langpath/-L DIR   语言包目录（默认编译期 UI_SIMULATOR_LANG_PATH = 产品 lang/ 目录）
 *   --lang/-l N         启动时载入的语言包序号（默认 1 = English）
 *   --mock              生成假缩略图并直接打开播放页（仅模拟器）
 */
static void simulator_parse_args(int argc, char ** argv)
{
    for(int i = 1; i < argc; i++) {
        const char * arg = argv[i];

        if(strcmp(arg, "--imagepath") == 0 || strcmp(arg, "-i") == 0) {
            if(i + 1 < argc) {
                app_args.images_path = argv[++i];
                LV_LOG_USER("[SIM][ARGS] image path:%s", app_args.images_path);
            } else {
                LV_LOG_ERROR("[SIM][ARGS] %s requires a directory", arg);
            }
            continue;
        }
        if(strcmp(arg, "--langpath") == 0 || strcmp(arg, "-L") == 0) {
            if(i + 1 < argc) {
                app_args.lang_path = argv[++i];
                LV_LOG_USER("[SIM][ARGS] lang path:%s", app_args.lang_path);
            } else {
                LV_LOG_ERROR("[SIM][ARGS] %s requires a directory", arg);
            }
            continue;
        }
        if(strcmp(arg, "--lang") == 0 || strcmp(arg, "-l") == 0) {
            if(i + 1 < argc) {
                app_args.language_index = atoi(argv[++i]);
                LV_LOG_USER("[SIM][ARGS] language index:%d", app_args.language_index);
            } else {
                LV_LOG_ERROR("[SIM][ARGS] %s requires a language index", arg);
            }
            continue;
        }
        if(strcmp(arg, "--mock") == 0) {
            s_mock_playback = 1;
            LV_LOG_USER("[SIM][ARGS] mock playback enabled");
            continue;
        }

        if(strcmp(arg, "-v") != 0 && strcmp(arg, "--playview") != 0) {
            LV_LOG_WARN("[SIM][ARGS] ignore unknown option:%s", arg);
            continue;
        }

        if(i + 1 >= argc) {
            LV_LOG_ERROR("[SIM][ARGS] %s requires a value (0=table, 1=thumbnail)", arg);
            continue;
        }

        const char * value = argv[++i];
        if(strcmp(value, "0") == 0) {
            app_args.playback_view = PLAYBACK_VIEW_TABLE;
        } else if(strcmp(value, "1") == 0) {
            app_args.playback_view = PLAYBACK_VIEW_THUMBNAIL;
        } else {
            LV_LOG_ERROR("[SIM][ARGS] invalid playview:%s (expect 0 or 1)", value);
        }
        s_view_explicit = 1;
        LV_LOG_USER("[SIM][ARGS] playback view:%d", (int)app_args.playback_view);
    }

    /* --mock 默认用缩略图（否则看不到卡片）；显式 -v 优先，便于核对表格视图。 */
    if(s_mock_playback && !s_view_explicit) {
        app_args.playback_view = PLAYBACK_VIEW_THUMBNAIL;
    }
}

typedef struct {
    const char * label;
    uint8_t key_index;
} SimulatorKey;

static const SimulatorKey simulator_keys[] = {
    {"UP", 0U},
    {"ENTER", 1U},
    {"DOWN", 2U},
    {"ESC", 3U},
};

static void simulator_key_clicked(lv_event_t * event)
{
    const SimulatorKey * key = lv_event_get_user_data(event);
    if(key == NULL) return;

    /* Linux creates this focus list after the menu notification arrives. The
     * standalone simulator creates the equivalent initial menu locally. */
    if(keypad_group != NULL && lv_group_get_obj_count(keypad_group) == 0U) {
        menu_show_top_page1();
    }

    lv_port_indev_simulate_key(key->key_index);
}

static void create_simulator_key_buttons(void)
{
    lv_obj_t * panel = lv_obj_create(lv_layer_top());
    lv_obj_set_size(panel, LV_SIZE_CONTENT, 58);
    lv_obj_align(panel, LV_ALIGN_BOTTOM_MID, 0, -60);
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

int main(int argc, char ** argv)
{
    app_state_init_defaults();
    lv_init();
    /* lv_init() 之后才可用 LV_LOG_*，参数解析放在这里。 */
    simulator_parse_args(argc, argv);
    ui_image_path_init(app_args.images_path);

    lv_display_t * display = lv_sdl_window_create(app_args.set_w_res, app_args.set_h_res);
    if(display == NULL) return 1;

    lv_sdl_window_set_title(display, "BS7535 UI Simulator");
    lv_sdl_mouse_create();

    ui_init();
    create_simulator_key_buttons();

    /* --mock：绕过 IPC，直接填入假缩略图并打开播放页。 */
    if(s_mock_playback) {
        playback_mock_enter();
    }

    for(;;) {
        uint32_t delay_ms = lv_timer_handler();
        if(delay_ms < 1U) delay_ms = 1U;
        if(delay_ms > 20U) delay_ms = 20U;
        lv_delay_ms(delay_ms);
    }
}

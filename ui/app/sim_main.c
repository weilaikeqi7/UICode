#include "ui/app/product_descriptor.h"
#include "ui/base/app_args.h"
#include "ui/base/image_path.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/ipc/transport/event_queue.h"
#include "ui/ipc/transport/transport.h"

#include "lvgl/lvgl.h"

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

#define SIM_MAX_KEYS 64U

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
    ui_keypad_simulate_slot((uint8_t)slot);
}

static void create_sim_key_overlay(const ui_product_descriptor_t * desc)
{
    if(desc == NULL || desc->keymap == NULL || desc->keymap->keys == NULL) return;
    const ui_keypad_config_t * km = desc->keymap;
    bool bottom_left = (desc->sim_hooks != NULL && desc->sim_hooks->sim_keys_bottom_left);

    lv_obj_t * bar = lv_obj_create(lv_layer_sys());
    lv_obj_set_size(bar, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_all(bar, 6, 0);
    lv_obj_set_style_pad_column(bar, 8, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x1E1E1E), 0);
    lv_obj_set_style_bg_opa(bar, 200, 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_color(bar, lv_color_hex(0x606060), 0);
    lv_obj_set_style_radius(bar, 6, 0);
    lv_obj_set_scrollable(bar, false);

    if(bottom_left) {
        lv_obj_align(bar, LV_ALIGN_BOTTOM_LEFT, 8, -8);
    } else {
        lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -8);
    }

    for(uint8_t i = 0; i < km->key_count; i++) {
        lv_obj_t * btn = lv_button_create(bar);
        lv_obj_set_size(btn, 64, 30);
        lv_obj_set_click_focusable(btn, false);
        lv_obj_add_event_cb(btn, sim_button_click_cb, LV_EVENT_CLICKED,
                            (void *)(uintptr_t)km->keys[i].slot);

        lv_obj_t * lbl = lv_label_create(btn);
        lv_label_set_text(lbl, km->keys[i].sim_label ? km->keys[i].sim_label : "KEY");
        lv_obj_center(lbl);
    }
}

static void parse_sim_args(int argc, char * argv[], const ui_product_descriptor_t * desc, ui_app_args_t * args)
{
    memset(args, 0, sizeof(*args));
    args->language_index = desc->default_language_id;
    args->self_pass_index = 0;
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
        }
    }

    if(args->fb_w <= 0 || args->fb_h <= 0) {
        args->fb_w = args->canvas_w;
        args->fb_h = args->canvas_h;
    }
}

int main(int argc, char * argv[])
{
    const ui_product_descriptor_t * desc = ui_product_get_descriptor();
    if(desc == NULL) return 1;

    /* 严格先 lv_init()，保证后续任何日志/SDL/UI 初始化合法。 */
    lv_init();

    ui_app_args_t args;
    parse_sim_args(argc, argv, desc, &args);

    UI_LOG_USER("[SIM][ARGS] product:%s lang:%d selfpass:%d canvas:%dx%d fb:%dx%d view:%s",
                desc->display_name, args.language_index, args.self_pass_index,
                args.canvas_w, args.canvas_h, args.fb_w, args.fb_h,
                args.playback_view == UI_PLAYBACK_VIEW_THUMBNAIL ? "thumbnail" : "table");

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
    ui_ipc_sim_transport_init();

    ui_keypad_set_config(desc->keymap);
    ui_keypad_init();

    if(desc->init(&args) != ROE_SUCCESS) {
        UI_LOG_ERROR("[SIM][INIT] product init failed (%s)", desc->display_name);
        ui_keypad_deinit();
        lv_deinit();
        return 1;
    }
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
    while(lv_display_get_default() != NULL) {
        ROE_SIZE consumed = ui_ipc_process_pending_events();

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
                player.done_reported = true;
                if(desc->sim_hooks != NULL && desc->sim_hooks->on_sim_keys_done != NULL) {
                    desc->sim_hooks->on_sim_keys_done(&args);
                }
                if(args.sim_auto_exit) break;
            }
        } else if(args.sim_auto_exit) {
            if(consumed == 0U) idle_ticks_after_drain++;
            if(idle_ticks_after_drain >= 20U) {
                if(desc->sim_hooks != NULL && desc->sim_hooks->on_sim_keys_done != NULL) {
                    desc->sim_hooks->on_sim_keys_done(&args);
                }
                break;
            }
        }

        uint32_t delay = lv_timer_handler();
        if(delay == 0U) delay = 1U;
        if(delay > 16U) delay = 16U;
        SDL_Delay(delay);
    }

    if(desc->deinit != NULL) desc->deinit();
    ui_ipc_event_queue_stop();
    ui_keypad_deinit();
    lv_deinit();
    return 0;
}

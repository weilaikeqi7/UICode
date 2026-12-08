/*
 * product_descriptor.c —— BS7535 方案A 产品描述符与生命周期总入口。
 */
#include "ui/app/product_descriptor.h"
#include "ui/base/keypad_indev.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/features/bs_features.h"
#include "ui/products/bs7535/features/capture_ctrl.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/playback_ctrl.h"
#include "ui/products/bs7535/features/reticle_ctrl.h"
#include "ui/products/bs7535/ipc/bs_ipc_bridge.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/resources/i18n_catalog.h"
#include "ui/products/bs7535/sim/bs_sim.h"
#include "ui/products/bs7535/sim/video_underlay.h"
#include "ui/products/bs7535/views/layout_metrics.h"

#include <string.h>

#ifdef UI_SIMULATOR_LANG_PATH
#define BS_DEFAULT_LANG_PATH UI_SIMULATOR_LANG_PATH
#else
#define BS_DEFAULT_LANG_PATH "./assets/lang"
#endif

static bs_app_ctx_t s_ctx;

bs_app_ctx_t * bs_app_ctx(void)
{
    return &s_ctx;
}

/* Q1 直观垂直 4 键映射: slot 0=UP(+), 1=ENTER(M), 2=DOWN(-), 3=ESC */
static const ui_keypad_key_t k_bs_keys[] = {
    { .slot = 0U, .key = LV_KEY_UP },
    { .slot = 1U, .key = LV_KEY_ENTER },
    { .slot = 2U, .key = LV_KEY_DOWN },
    { .slot = 3U, .key = LV_KEY_ESC },
};

static const uint8_t k_bs_ipc_slots[] = {
    [0] = 0U, /* keyCode 0 (+) -> UP */
    [1] = 2U, /* keyCode 1 (-) -> DOWN */
    [2] = UI_KEYPAD_SLOT_NONE,
    [3] = UI_KEYPAD_SLOT_NONE,
    [4] = 1U, /* keyCode 4 (M) -> ENTER */
};

static const ui_keypad_config_t k_bs_keymap = {
    .keys           = k_bs_keys,
    .key_count      = (uint8_t)(sizeof(k_bs_keys) / sizeof(k_bs_keys[0])),
    .ipc_slots      = k_bs_ipc_slots,
    .ipc_code_count = (uint8_t)(sizeof(k_bs_ipc_slots) / sizeof(k_bs_ipc_slots[0])),
};

static void on_relocalize_observer(void * user_data)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_data;
    if(ctx == NULL) return;
    bs_views_relocalize(&ctx->views, &ctx->state);
    bs_menu_nav_refresh(ctx);
}

static void on_clock_tick(const ui_datetime_t * now, void * user_data)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_data;
    if(ctx == NULL || now == NULL) return;
    ctx->state.now = *now;
    bs_hud_bar_sync(&ctx->views.hud, &ctx->state);
}

static ROE_S32 bs_product_init(const ui_app_args_t * args)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    bs_state_init(&s_ctx.state, args);

    lv_display_t * disp = lv_display_get_default();
    if(disp != NULL) {
        lv_theme_t * th = lv_theme_default_init(disp,
                                                lv_palette_main(LV_PALETTE_GREEN),
                                                lv_palette_main(LV_PALETTE_RED),
                                                true,
                                                LV_FONT_DEFAULT);
        lv_display_set_theme(disp, th);
    }

    bs_fonts_init(args != NULL ? args->fonts_path : NULL);

    lv_group_t * grp = ui_keypad_get_group();
    if(grp != NULL) {
        lv_group_set_editing(grp, false);
        lv_group_set_wrap(grp, true);
    }

    const char * explicit_lang = (args != NULL) ? args->lang_path : NULL;
    if(ui_i18n_init(bs_i18n_get_catalog(), explicit_lang, BS_DEFAULT_LANG_PATH) == 0) {
        int req_id = (args != NULL) ? args->language_index : 0;
        int idx = ui_i18n_find_by_lang_id(req_id);
        int count = ui_i18n_pack_count();
        if(idx < 0 || (count > 0 && idx >= count)) idx = 0;
        (void)ui_i18n_load_index(idx);
    }

    bs_ipc_bridge_init(&s_ctx);
#if defined(_WIN32) || defined(_WIN64)
    bs_video_underlay_set_animated(args != NULL && args->sim_host_port == 0);
#endif
    bs_views_init(&s_ctx.views, &s_ctx.state);

    bs_menu_nav_bind(&s_ctx);
    bs_image_isp_ctrl_bind(&s_ctx);
    bs_compass_badpixel_ctrl_bind(&s_ctx);
    bs_settings_ctrl_bind(&s_ctx);
    bs_reticle_ctrl_bind(&s_ctx);
    bs_playback_ctrl_bind(&s_ctx);
    bs_capture_bind(&s_ctx);

    (void)ui_i18n_add_listener(on_relocalize_observer, &s_ctx);
    ui_i18n_notify_listeners();

    ui_clock_timer_start(&s_ctx.clock_timer, 1000U, on_clock_tick, &s_ctx);
    return ROE_SUCCESS;
}

static void bs_product_on_ipc_ready(void)
{
    (void)ui_ipc_send_get_user_common_config();
    (void)ui_ipc_send_get_user_media_config();
    (void)ui_ipc_send_get_video_input_camera_parameters();
    (void)ui_ipc_send_get_camera_exposure_info();
    (void)ui_ipc_send_get_video_input_infrared_parameters();
    (void)ui_ipc_send_get_peripheral_infrared_module_parameters();
    (void)ui_ipc_send_get_peripheral_compass_parameters();
}

static void bs_product_deinit(void)
{
    ui_clock_timer_stop(&s_ctx.clock_timer);
    bs_ipc_bridge_deinit(&s_ctx);
    ui_i18n_deinit();
    bs_views_deinit(&s_ctx.views);
    bs_fonts_deinit();
}

static const ui_product_descriptor_t k_bs_product_desc = {
    .id                  = "bs7535",
    .display_name        = "BS7535",
    .default_width       = BS_SCREEN_W,
    .default_height      = BS_SCREEN_H,
    .default_language_id = 0,
    .keymap              = &k_bs_keymap,
    .init                = bs_product_init,
    .on_ipc_ready        = bs_product_on_ipc_ready,
    .deinit              = bs_product_deinit,
    .sim_hooks           = NULL,
};

const ui_product_descriptor_t * ui_product_get_descriptor(void)
{
    static ui_product_descriptor_t s_desc;
    static bool s_inited = false;
    if(!s_inited) {
        s_desc = k_bs_product_desc;
        s_desc.sim_hooks = bs_sim_get_hooks();
        s_inited = true;
    }
    return &s_desc;
}

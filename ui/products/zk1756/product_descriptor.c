#include "ui/app/product_descriptor.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/products/zk1756/features/menu_nav.h"
#include "ui/products/zk1756/features/playback_ctrl.h"
#include "ui/products/zk1756/features/reticle_ctrl.h"
#include "ui/products/zk1756/features/zk_features.h"
#include "ui/products/zk1756/ipc/zk_ipc_bridge.h"
#include "ui/products/zk1756/resources/font_table.h"
#include "ui/products/zk1756/resources/i18n_catalog.h"
#include "ui/products/zk1756/sim/zk_sim.h"
#include "ui/products/zk1756/views/layout_metrics.h"

#include <string.h>

#ifdef UI_SIMULATOR_LANG_PATH
#define ZK_DEFAULT_LANG_PATH UI_SIMULATOR_LANG_PATH
#else
#define ZK_DEFAULT_LANG_PATH "./assets/lang"
#endif

static zk_app_ctx_t s_ctx;

zk_app_ctx_t * zk_app_ctx(void)
{
    return &s_ctx;
}

static const ui_keypad_key_t k_zk_keys[] = {
    { .slot = 0U, .key = LV_KEY_UP,    .sim_label = "UP" },
    { .slot = 1U, .key = LV_KEY_ENTER, .sim_label = "ENTER" },
    { .slot = 2U, .key = LV_KEY_DOWN,  .sim_label = "DOWN" },
    { .slot = 3U, .key = LV_KEY_ESC,   .sim_label = "ESC" },
};

static const uint8_t k_zk_ipc_slots[] = {
    [0] = 0U,
    [1] = 2U,
    [2] = UI_KEYPAD_SLOT_NONE,
    [3] = UI_KEYPAD_SLOT_NONE,
    [4] = 1U,
};

static const ui_keypad_config_t k_zk_keymap = {
    .keys           = k_zk_keys,
    .key_count      = (uint8_t)(sizeof(k_zk_keys) / sizeof(k_zk_keys[0])),
    .ipc_slots      = k_zk_ipc_slots,
    .ipc_code_count = (uint8_t)(sizeof(k_zk_ipc_slots) / sizeof(k_zk_ipc_slots[0])),
};

static void on_relocalize_observer(void * user_data)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_data;
    if(ctx == NULL) return;
    zk_views_relocalize(&ctx->views, &ctx->state);
}

static void on_clock_tick(const ui_datetime_t * now, void * user_data)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_data;
    if(ctx == NULL || now == NULL) return;
    ctx->state.now = *now;
    zk_status_bar_set_datetime(&ctx->views.status_bar, now, ctx->state.osd_datetime_on);
}

static ROE_S32 zk_product_init(const ui_app_args_t * args)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    zk_state_init(&s_ctx.state, args);

    lv_display_t * disp = lv_display_get_default();
    if(disp != NULL) {
        lv_theme_t * th = lv_theme_default_init(disp,
                                                lv_palette_main(LV_PALETTE_BLUE),
                                                lv_palette_main(LV_PALETTE_RED),
                                                false,
                                                LV_FONT_DEFAULT);
        lv_display_set_theme(disp, th);
    }

    zk_fonts_init(args != NULL ? args->fonts_path : NULL);

    lv_group_t * grp = ui_keypad_get_group();
    if(grp != NULL) {
        lv_group_set_editing(grp, false);
        lv_group_set_wrap(grp, true);
    }

    const char * explicit_lang = (args != NULL) ? args->lang_path : NULL;
    if(ui_i18n_init(zk_i18n_get_catalog(), explicit_lang, ZK_DEFAULT_LANG_PATH) == 0) {
        int req_id = (args != NULL) ? args->language_index : 1;
        int idx = ui_i18n_find_by_lang_id(req_id);
        int count = ui_i18n_pack_count();
        if(idx < 0 || (count > 0 && idx >= count)) {
            idx = 0;
        }
        (void)ui_i18n_load_index(idx);
    }

    zk_ipc_bridge_init(&s_ctx);
    zk_views_init(&s_ctx.views, &s_ctx.state);

    zk_menu_nav_bind_top(&s_ctx);
    zk_video_ctrl_bind(&s_ctx);
    zk_settings_ctrl_bind(&s_ctx);
    zk_compass_badpixel_ctrl_bind(&s_ctx);
    zk_reticle_ctrl_bind(&s_ctx);
    zk_playback_ctrl_bind(&s_ctx);

    (void)ui_i18n_add_listener(on_relocalize_observer, &s_ctx);
    ui_i18n_notify_listeners();

    ui_clock_timer_start(&s_ctx.clock_timer, 1000U, on_clock_tick, &s_ctx);
    return ROE_SUCCESS;
}

static void zk_product_on_ipc_ready(void)
{
    (void)ui_ipc_send_get_user_common_config();
    (void)ui_ipc_send_get_user_media_config();
}

static void zk_product_deinit(void)
{
    ui_clock_timer_stop(&s_ctx.clock_timer);
    zk_ipc_bridge_deinit(&s_ctx);
    ui_i18n_deinit();
    zk_views_deinit(&s_ctx.views);
    zk_fonts_deinit();
}

static const ui_product_descriptor_t k_zk_product_desc = {
    .id                  = "zk1756",
    .display_name        = "ZK1756",
    .default_width       = ZK_SCREEN_W,
    .default_height      = ZK_SCREEN_H,
    .default_language_id = 1,
    .keymap              = &k_zk_keymap,
    .init                = zk_product_init,
    .on_ipc_ready        = zk_product_on_ipc_ready,
    .deinit              = zk_product_deinit,
    .sim_hooks           = NULL,
};

const ui_product_descriptor_t * ui_product_get_descriptor(void)
{
    static ui_product_descriptor_t s_desc;
    static bool s_inited = false;
    if(!s_inited) {
        s_desc = k_zk_product_desc;
        s_desc.sim_hooks = zk_sim_get_hooks();
        s_inited = true;
    }
    return &s_desc;
}

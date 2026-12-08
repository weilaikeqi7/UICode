/*
 * product_descriptor.c —— rg26c 产品接入点（ui/app 统一契约的唯一导出）
 *
 * 职责：定义 3 键键位映射（含 IPC 键码→slot 转换表）、持有 rg_app_ctx_t
 * 单例，并在 init 中按依赖顺序装配：状态 → 主题/字体 → 焦点组 → i18n →
 * IPC 接线 → 视图 → 控制器绑定 → 时钟。deinit 按依赖顺序回收资源。
 * 描述符在 ui_product_get_descriptor 中补挂 sim_hooks（其中的钩子回调仅在模拟器入口下被调用）。
 */
#include "ui/app/product_descriptor.h"
#include "ui/base/keypad_indev.h"
#include "ui/kit/i18n.h"
#include "ui/products/rg26c/features/menu_ctrl.h"
#include "ui/products/rg26c/features/playback_ctrl.h"
#include "ui/products/rg26c/features/rg_features.h"
#include "ui/products/rg26c/ipc/rg_ipc_bridge.h"
#include "ui/products/rg26c/resources/font_table.h"
#include "ui/products/rg26c/resources/i18n_catalog.h"
#include "ui/products/rg26c/sim/rg_sim.h"
#include "ui/products/rg26c/views/layout_metrics.h"

#include <string.h>

#ifdef UI_SIMULATOR_LANG_PATH
#define RG_DEFAULT_LANG_PATH UI_SIMULATOR_LANG_PATH
#else
#define RG_DEFAULT_LANG_PATH "./assets/lang"
#endif

static rg_app_ctx_t s_ctx;

rg_app_ctx_t * rg_app_ctx(void)
{
    return &s_ctx;
}

/* RG26C 3 键布局：slot 0=ENTER, slot 1=UP, slot 2=DOWN（无物理 ESC） */
static const ui_keypad_key_t k_rg_keys[] = {
    { .slot = 0U, .key = LV_KEY_ENTER },
    { .slot = 1U, .key = LV_KEY_UP },
    { .slot = 2U, .key = LV_KEY_DOWN },
};

/* IPC 按键码 0..4 -> slot：0=UP(1), 1=DOWN(2), 4=ENTER(0) */
static const uint8_t k_rg_ipc_slots[] = {
    [0] = 1U,
    [1] = 2U,
    [2] = UI_KEYPAD_SLOT_NONE,
    [3] = UI_KEYPAD_SLOT_NONE,
    [4] = 0U,
};

static const ui_keypad_config_t k_rg_keymap = {
    .keys           = k_rg_keys,
    .key_count      = (uint8_t)(sizeof(k_rg_keys) / sizeof(k_rg_keys[0])),
    .ipc_slots      = k_rg_ipc_slots,
    .ipc_code_count = (uint8_t)(sizeof(k_rg_ipc_slots) / sizeof(k_rg_ipc_slots[0])),
};

/* 语言切换监听：i18n 广播时统一刷新全部视图文案 */
static void on_relocalize_observer(void * user_data)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_data;
    if(ctx == NULL) return;
    rg_views_relocalize(&ctx->views, &ctx->state);
}

static void on_clock_tick(const ui_datetime_t * now, void * user_data)
{
    rg_app_ctx_t * ctx = (rg_app_ctx_t *)user_data;
    if(ctx == NULL || now == NULL) return;
    ctx->state.now = *now;
    rg_osd_set_datetime(&ctx->views.osd, now);
}

/* 产品装配（顺序敏感）：状态先于视图（视图读画布/形态），字体先于视图
 * （控件创建即引用字体指针）；IPC 回调只在 UI tick 派发，init 期间不会
 * 触发，故接线与建视图先后皆可，这里保持先接线后建视图的固定顺序；
 * 焦点组 wrap=true 允许 UP/DOWN 环形回绕，editing 由控制器按层管理 */
static ROE_S32 rg_product_init(const ui_app_args_t * args)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    rg_state_init(&s_ctx.state, args);

    lv_display_t * disp = lv_display_get_default();
    if(disp != NULL) {
        lv_theme_t * th = lv_theme_default_init(disp,
                                                lv_palette_main(LV_PALETTE_BLUE),
                                                lv_palette_main(LV_PALETTE_RED),
                                                false,
                                                LV_FONT_DEFAULT);
        lv_display_set_theme(disp, th);
    }

    rg_fonts_init(args != NULL ? args->fonts_path : NULL);

    lv_group_t * grp = ui_keypad_get_group();
    if(grp != NULL) {
        lv_group_set_editing(grp, false);
        lv_group_set_wrap(grp, true);
    }

    const char * explicit_lang = (args != NULL) ? args->lang_path : NULL;
    if(ui_i18n_init(rg_i18n_get_catalog(), explicit_lang, RG_DEFAULT_LANG_PATH) == 0) {
        int req_id = (args != NULL) ? args->language_index : 0;
        int idx = ui_i18n_find_by_lang_id(req_id);
        int count = ui_i18n_pack_count();
        /* 启动参数指定的语言 id 不在已安装语言包内时回退到第 0 个包 */
        if(idx < 0 || (count > 0 && idx >= count)) {
            idx = 0;
        }
        if(ui_i18n_load_index(idx) == 0) {
            int active = ui_i18n_current_index();
            int pack_id = ui_i18n_pack_lang_id(active);
            s_ctx.state.lang_idx = (pack_id >= 0) ? (uint8_t)pack_id : (uint8_t)active;
        }
    }

    rg_ipc_bridge_init(&s_ctx);
    rg_views_init(&s_ctx.views, &s_ctx.state);

    /* 控制器绑定要在视图建好之后（回调挂到具体对象上） */
    rg_menu_ctrl_bind(&s_ctx);
    rg_playback_ctrl_bind(&s_ctx);

    (void)ui_i18n_add_listener(on_relocalize_observer, &s_ctx);
    ui_i18n_notify_listeners();

    ui_clock_timer_start(&s_ctx.clock_timer, 1000U, on_clock_tick, &s_ctx);
    return ROE_SUCCESS;
}

/* 按依赖顺序回收资源：先停时钟/注销 IPC 回调（防销毁中再触发），再注销 i18n、拆视图与字体 */
static void rg_product_deinit(void)
{
    ui_clock_timer_stop(&s_ctx.clock_timer);
    rg_ipc_bridge_deinit(&s_ctx);
    ui_i18n_deinit();
    rg_views_deinit(&s_ctx.views);
    rg_fonts_deinit();
}

static const ui_product_descriptor_t k_rg_product_desc = {
    .id                  = "rg26c",
    .display_name        = "RG26C",
    .default_width       = RG_DEFAULT_W,
    .default_height      = RG_DEFAULT_H,
    .default_language_id = 0,
    .keymap              = &k_rg_keymap,
    .init                = rg_product_init,
    .on_ipc_ready        = NULL,
    .deinit              = rg_product_deinit,
    .sim_hooks           = NULL,
};

/* 统一导出入口：静态模板拷贝到可写副本后补挂 sim 钩子再返回
 * （const 模板不能直接改；懒初始化保证只拷贝一次） */
const ui_product_descriptor_t * ui_product_get_descriptor(void)
{
    static ui_product_descriptor_t s_desc;
    static bool s_inited = false;
    if(!s_inited) {
        s_desc = k_rg_product_desc;
        s_desc.sim_hooks = rg_sim_get_hooks();
        s_inited = true;
    }
    return &s_desc;
}

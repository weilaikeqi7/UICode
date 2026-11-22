/*
 * bs7535 产品描述符装配入口（Layer 4 产品层）。
 *
 * 职责：把本产品的状态(state)、视图(views)、业务控制(features)、IPC 桥(ipc)、
 * 资源(resources)与模拟器桩(sim)装配成 ui/app 宿主可多态调用的
 * ui_product_descriptor_t 契约（init / on_ipc_ready / deinit / keymap / sim_hooks）。
 * 宿主 ui/app 不含任何产品头文件，仅通过 ui_product_get_descriptor() 取到本文件
 * 提供的描述符来驱动整个产品生命周期。
 *
 * 数据流：IPC 桥收到 9341 协议响应/通知 -> 更新 s_ctx.state -> 调用 views 刷新；
 * 按键事件经 keymap 转成 LVGL 逻辑键 -> features 各 *_bind() 注册的控制器处理。
 */
#include "ui/app/product_descriptor.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/playback_ctrl.h"
#include "ui/products/bs7535/features/reticle_ctrl.h"
#include "ui/products/bs7535/features/bs_features.h"
#include "ui/products/bs7535/ipc/bs_ipc_bridge.h"
#include "ui/products/bs7535/resources/font_table.h"
#include "ui/products/bs7535/resources/i18n_catalog.h"
#include "ui/products/bs7535/sim/bs_sim.h"
#include "ui/products/bs7535/views/layout_metrics.h"

#include <string.h>

#ifdef UI_SIMULATOR_LANG_PATH
/* 模拟器构建由 CMake 注入语言包绝对路径；真机默认相对可执行文件的 assets/lang */
#define BS_DEFAULT_LANG_PATH UI_SIMULATOR_LANG_PATH
#else
#define BS_DEFAULT_LANG_PATH "./assets/lang"
#endif

/* 产品唯一全局上下文：state 为业务数据真源，views 为视图句柄集合 */
static bs_app_ctx_t s_ctx;

bs_app_ctx_t * bs_app_ctx(void)
{
    return &s_ctx;
}

/*
 * 4 个逻辑键槽 -> LVGL 逻辑键映射：0=UP, 1=ENTER, 2=DOWN, 3=ESC；
 * 模拟器按键条显示 sim_label。注意槽位 3（ESC）无物理 IPC keyCode，
 * 真机由主控经 on_main_menu_operate(action=0, option=0) 调用 ui_keypad_simulate_slot(3U) 注入。
 */
static const ui_keypad_key_t k_bs_keys[] = {
    { .slot = 0U, .key = LV_KEY_UP,    .sim_label = "UP" },
    { .slot = 1U, .key = LV_KEY_ENTER, .sim_label = "ENTER" },
    { .slot = 2U, .key = LV_KEY_DOWN,  .sim_label = "DOWN" },
    { .slot = 3U, .key = LV_KEY_ESC,   .sim_label = "ESC" },
};

/*
 * 9341 协议按键通知 keyCode(下标 0..4) -> 本地逻辑键槽映射（0=UP, 1=ENTER, 2=DOWN, 3=ESC）：
 * 协议码 0=上->槽0，1=下->槽2，4=确认->槽1；码 2/3 本产品无对应键（NONE）。
 * 槽位 3（ESC）不经本表映射，真机由主控下发 on_main_menu_operate(action=0, option=0) 后
 * 在 IPC 桥侧调用 ui_keypad_simulate_slot(3U) 注入。真机按键均经 IPC 通知注入，而非本地 GPIO。
 */
static const uint8_t k_bs_ipc_slots[] = {
    [0] = 0U,
    [1] = 2U,
    [2] = UI_KEYPAD_SLOT_NONE,
    [3] = UI_KEYPAD_SLOT_NONE,
    [4] = 1U,
};

static const ui_keypad_config_t k_bs_keymap = {
    .keys           = k_bs_keys,
    .key_count      = (uint8_t)(sizeof(k_bs_keys) / sizeof(k_bs_keys[0])),
    .ipc_slots      = k_bs_ipc_slots,
    .ipc_code_count = (uint8_t)(sizeof(k_bs_ipc_slots) / sizeof(k_bs_ipc_slots[0])),
};

/* i18n 语言包切换观察者：语言重载后让所有视图按新语言重新取词条 */
static void on_relocalize_observer(void * user_data)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_data;
    if(ctx == NULL) return;
    bs_views_relocalize(&ctx->views, &ctx->state);
}

/* 1 秒时钟回调：缓存当前时间到 state，并按 OSD 时间开关刷新状态栏 */
static void on_clock_tick(const ui_datetime_t * now, void * user_data)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)user_data;
    if(ctx == NULL || now == NULL) return;
    ctx->state.now = *now;
    bs_status_bar_set_datetime(&ctx->views.status_bar, now, ctx->state.osd_datetime_on);
}

/*
 * 产品初始化（宿主在 LVGL/显示/输入就绪后调用）。装配顺序有依赖：
 * state 默认值 -> 主题/字体 -> 键盘组 -> i18n -> IPC 桥(注册订阅表) ->
 * views 建树 -> 各 feature 控制器 bind(挂 LVGL 按键/焦点事件；IPC 回调已在上一步 ipc_bridge_init 注册) -> 语言观察者 -> 时钟。
 * feature bind 必须在 views_init 之后，因为控制器要引用已创建的视图句柄。
 */
static ROE_S32 bs_product_init(const ui_app_args_t * args)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    bs_state_init(&s_ctx.state, args);

    lv_display_t * disp = lv_display_get_default();
    if(disp != NULL) {
        lv_theme_t * th = lv_theme_default_init(disp,
                                                lv_palette_main(LV_PALETTE_BLUE),
                                                lv_palette_main(LV_PALETTE_RED),
                                                false,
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
        int req_id = (args != NULL) ? args->language_index : 1;
        int idx = ui_i18n_find_by_lang_id(req_id);
        int count = ui_i18n_pack_count();
        /* 启动参数指定的语言 id 不在已安装语言包内时回退到第 0 个包 */
        if(idx < 0 || (count > 0 && idx >= count)) {
            idx = 0;
        }
        (void)ui_i18n_load_index(idx);
    }

    bs_ipc_bridge_init(&s_ctx);
    bs_views_init(&s_ctx.views, &s_ctx.state);

    bs_menu_nav_bind_top(&s_ctx);
    bs_video_ctrl_bind(&s_ctx);
    bs_settings_ctrl_bind(&s_ctx);
    bs_compass_badpixel_ctrl_bind(&s_ctx);
    bs_reticle_ctrl_bind(&s_ctx);
    bs_playback_ctrl_bind(&s_ctx);

    (void)ui_i18n_add_listener(on_relocalize_observer, &s_ctx);
    ui_i18n_notify_listeners();

    ui_clock_timer_start(&s_ctx.clock_timer, 1000U, on_clock_tick, &s_ctx);
    return ROE_SUCCESS;
}

/* IPC 通道就绪回调：主动拉取用户通用/媒体配置，响应经桥回填 state 并刷视图 */
static void bs_product_on_ipc_ready(void)
{
    (void)ui_ipc_send_get_user_common_config();
    (void)ui_ipc_send_get_user_media_config();
}

/* 退出清理：顺序与 init 大致相反，先停定时器/IPC 再拆视图与字体，避免回调访问已销毁对象 */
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
    .default_language_id = 1,
    .keymap              = &k_bs_keymap,
    .init                = bs_product_init,
    .on_ipc_ready        = bs_product_on_ipc_ready,
    .deinit              = bs_product_deinit,
    .sim_hooks           = NULL,
};

/*
 * 宿主唯一取描述符入口。const 模板 k_bs_product_desc 的 sim_hooks 留空，
 * 首次调用时拷贝到静态实例再补挂 bs_sim_get_hooks()：sim 钩子只被模拟器
 * 宿主 sim_main 消费，真机宿主 linux_main 从不触碰，产品代码无需平台宏。
 */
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

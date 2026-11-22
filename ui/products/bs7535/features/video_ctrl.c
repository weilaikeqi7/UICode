/*
 * bs7535 视频/图像域业务控制器：顶层亮度/对比度/锐度调节、LRF 测距
 * 子菜单、图像模式（8 伪彩 + 返回）子菜单，以及 Extend/PIP/WiFi/蓝牙/
 * 倾斜仪/罗盘/状态栏七个开关行。
 * 开关分两类：WiFi/蓝牙及 LRF 总开关（lrf_switch）等主控通知回刷，UI 只发请求
 * 不做本地乐观翻转；LRF 连续测距（lrf_continuous）、Extend/PIP 及纯显示类
 * （倾斜仪/罗盘/状态栏）在本地立即翻转勾选态与状态。
 */
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/bs_features.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"

/* ---- 1. 亮度 / 对比度 / 锐度 表驱动共享逻辑 (0..10 循环, 发送 val*10) ---- */
typedef enum {
    BS_ADJ_BRIGHTNESS = 0,
    BS_ADJ_CONTRAST,
    BS_ADJ_SHARPNESS,
} bs_adjust_kind_t;

/*
 * 亮度/对比度/锐度三行共用回调（user_data=bs_adjust_kind_t）。
 * ENTER 进编辑态后 UP/DOWN 做 0..10 环形步进（非编辑态的 UP/DOWN 被
 * menu_nav 预处理拦截为翻页导航），本地乐观更新显示；
 * 协议值域是 0..100，故发送 val*10。锐度走图像增强请求的 strength 字段。
 */
static void top_adjust_event_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;

    bs_adjust_kind_t kind = (bs_adjust_kind_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_titles[3] = { "Brightness", "Contrast", "Sharpness" };
    if(code == LV_EVENT_FOCUSED) {
        bs_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src), k_titles[kind]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    int * val_ptr = (kind == BS_ADJ_BRIGHTNESS) ? &ctx->state.brightness
                  : (kind == BS_ADJ_CONTRAST)   ? &ctx->state.contrast
                                                : &ctx->state.sharpness;
    lv_obj_t * lbl = (kind == BS_ADJ_BRIGHTNESS) ? m->row_brightness.label
                   : (kind == BS_ADJ_CONTRAST)   ? m->row_contrast.label
                                                 : m->row_sharpness.label;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    switch(key) {
    case LV_KEY_UP:
    case LV_KEY_DOWN: {
        int v = *val_ptr + ((key == LV_KEY_UP) ? 1 : -1);
        if(v > 10) v = 0;
        if(v < 0) v = 10;
        *val_ptr = v;
        lv_label_set_text_fmt(lbl, "%d", v);
        uint8_t scaled = (uint8_t)(v * 10);
        if(kind == BS_ADJ_BRIGHTNESS) {
            UiRequestAdjustInfraredBrightness req = { .brightness = scaled };
            (void)ui_ipc_send_infrared_brightness(&req);
        } else if(kind == BS_ADJ_CONTRAST) {
            UiRequestAdjustInfraredContrast req = { .contrast = scaled };
            (void)ui_ipc_send_infrared_contrast(&req);
        } else {
            UiRequestInfraredEnhanceImage req = { .strength = scaled };
            (void)ui_ipc_send_infrared_enhance_image(&req);
        }
        break;
    }
    case LV_KEY_ENTER:
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        break;
    case LV_KEY_ESC:
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_top(ctx);
        break;
    default:
        break;
    }
}

/* ---- 2. 顶层 LRF 与 LRF 二级子菜单 ---- */
static void top_lrf_event_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * row = m->row_lrf.root;
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        bs_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src), "LRF");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER) {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        bs_menu_show_lrf_submenu(ctx);
    } else if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_top(ctx);
    }
}

/*
 * LRF 二级子菜单（user_data 0=开关 1=单次 2=连续 3=单位 4=返回）。
 * 单次/连续测距都要求测距仪已开（rangefinder_on），否则静默忽略。
 * 协议组合：单次 = freq 0 + duration 0 + rangeSwitch 1；
 * 连续开 = freq 1 + duration -1（9341 协议约定 -1 表示一直/不限时持续测距，并非“不修改”哨兵）+ rangeSwitch 1；
 * 连续关/总开关走 rangeSwitch/sw 翻转，仅 sw/rangeSwitch 字段的 -1 为“该字段不修改”哨兵。
 * 单位行编辑态 UP/DOWN 翻转 M/Y 并即时持久化到通用配置。
 */
static void lrf_sub_event_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_lrf_titles[5] = {
        "Switch", "Single Measure", "Continuous Measure", "Unit", "Return"
    };
    if(code == LV_EVENT_FOCUSED && idx < 5U) {
        bs_menu_view_set_title(m->lrf_title, m->lrf_title_src,
                               sizeof(m->lrf_title_src), k_lrf_titles[idx]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_UP && !lv_obj_has_state(row, LV_STATE_USER_1)) {
        (void)ui_focus_next();
        return;
    }
    if(key == LV_KEY_DOWN && !lv_obj_has_state(row, LV_STATE_USER_1)) {
        (void)ui_focus_prev();
        return;
    }
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_lrf_submenu(ctx);
        return;
    }

    /* Unit 行 (idx == 3) 在编辑态下按上下键切换 M/Y */
    if(idx == 3U && lv_obj_has_state(row, LV_STATE_USER_1) &&
       (key == LV_KEY_UP || key == LV_KEY_DOWN)) {
        ctx->state.distance_unit = (ctx->state.distance_unit == 0U) ? 1U : 0U;
        lv_label_set_text(m->lrf_unit.label, ctx->state.distance_unit == 0U ? "M" : "Y");
        UiRequestSetUserCommonConfig req = {
            .saveFlag = 1U,
            .showDateTime = -1,
            .standbyTimeout = -1,
            .shutdownTimeout = -1,
            .distanceUnit = (ROE_S8)ctx->state.distance_unit,
            .batteryLevel = -1,
        };
        (void)ui_ipc_send_set_user_common_config(&req);
        return;
    }

    if(key != LV_KEY_ENTER) return;

    switch(idx) {
    case 0U: { /* Switch：不改本地 UI，发 IPC 等通知回刷 */
        bool checked = bs_row_switch_is_checked(&m->lrf_switch);
        UiRequestRangeFinderOperate req = {
            .sw = checked ? 0 : 1,
            .rangeSwitch = -1,
        };
        (void)ui_ipc_send_range_finder_operate(&req);
        break;
    }
    case 1U: /* Single Measure */
        if(ctx->state.rangefinder_on) {
            UiRequestAdjustRangeFrequency freq = { .freq = 0 };
            UiRequestAdjustRangeDuration dur = { .duration = 0 };
            UiRequestRangeFinderOperate op = { .sw = -1, .rangeSwitch = 1 };
            (void)ui_ipc_send_range_frequency(&freq);
            (void)ui_ipc_send_adjust_range_duration(&dur);
            (void)ui_ipc_send_range_finder_operate(&op);
        }
        break;
    case 2U: /* Continuous Measure */
        if(ctx->state.rangefinder_on) {
            bool checked = bs_row_switch_is_checked(&m->lrf_continuous);
            if(checked) {
                bs_row_switch_set_checked(&m->lrf_continuous, false);
                ctx->state.range_continuous_on = false;
                UiRequestRangeFinderOperate op = { .sw = -1, .rangeSwitch = 0 };
                (void)ui_ipc_send_range_finder_operate(&op);
            } else {
                bs_row_switch_set_checked(&m->lrf_continuous, true);
                ctx->state.range_continuous_on = true;
                UiRequestAdjustRangeFrequency freq = { .freq = 1 };
                UiRequestAdjustRangeDuration dur = { .duration = -1 };
                UiRequestRangeFinderOperate op = { .sw = -1, .rangeSwitch = 1 };
                (void)ui_ipc_send_range_frequency(&freq);
                (void)ui_ipc_send_adjust_range_duration(&dur);
                (void)ui_ipc_send_range_finder_operate(&op);
            }
        }
        break;
    case 3U: /* Unit 进入/退出编辑态 */
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        break;
    case 4U: /* Return */
        bs_menu_hide_lrf_submenu(ctx);
        break;
    default:
        break;
    }
}

/* ---- 3. 顶层图像模式与 8+1 伪彩子菜单 ---- */
static void top_image_mode_event_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * row = m->row_image_mode.root;
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        bs_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src), "Image Mode");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER) {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        bs_menu_show_image_mode_submenu(ctx);
    } else if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_top(ctx);
    }
}

/*
 * 图像模式子菜单 9 行（0..7=伪彩模式，8=返回）：ENTER 先收起子菜单，
 * 伪彩行再发模式切换请求；实际生效以 pseudo_color 通知回刷为准。
 */
static void image_mode_item_event_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;

    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) {
        (void)ui_focus_next();
    } else if(key == LV_KEY_DOWN) {
        (void)ui_focus_prev();
    } else if(key == LV_KEY_ESC) {
        bs_menu_hide_image_mode_submenu(ctx);
    } else if(key == LV_KEY_ENTER) {
        bs_menu_hide_image_mode_submenu(ctx);
        if(idx < 8U) {
            UiRequestAdjustInfraredPseudoColor req = { .mode = (ROE_U8)idx };
            (void)ui_ipc_send_infrared_pseudo_color(&req);
        }
    }
}

/* ---- 4. 顶层开关项：Extend / PIP / Wi-Fi / Bluetooth / Tilt / Compass / Status Bar ---- */
/*
 * 七个顶层开关行共用回调（user_data=bs_top_row_id_t）：
 * Extend/PIP 本地翻转 + 发请求；WiFi/蓝牙只发请求等 device_status 通知
 * 回刷（硬件开关可能失败或被主控拒绝）；倾斜仪/罗盘/状态栏是纯 UI
 * 显隐开关，本地生效、不发 IPC。
 */
static void top_switch_event_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bs_top_row_id_t id = (bs_top_row_id_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        const char * title = "";
        switch(id) {
        case BS_TOP_EXTEND:     title = "Extend"; break;
        case BS_TOP_PIP:        title = "PIP"; break;
        case BS_TOP_WIFI:       title = "Wi-Fi"; break;
        case BS_TOP_BLUETOOTH:  title = "Bluetooth"; break;
        case BS_TOP_TILT:       title = "Tilt"; break;
        case BS_TOP_COMPASS:    title = "Compass"; break;
        case BS_TOP_STATUS_BAR: title = "Status Bar"; break;
        default: break;
        }
        bs_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src), title);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_top(ctx);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    switch(id) {
    case BS_TOP_EXTEND: {
        bool next = !bs_row_switch_is_checked(&m->row_extend);
        bs_row_switch_set_checked(&m->row_extend, next);
        ctx->state.extend_on = next;
        UiRequestAdjustExtendDisplaySwitch req = { .sw = next ? 1U : 0U };
        (void)ui_ipc_send_extend_display_switch(&req);
        break;
    }
    case BS_TOP_PIP: {
        bool next = !bs_row_switch_is_checked(&m->row_pip);
        bs_row_switch_set_checked(&m->row_pip, next);
        ctx->state.pip_on = next;
        UiRequestAdjustPipSwitch req = { .sw = next ? 1U : 0U };
        (void)ui_ipc_send_pip_switch(&req);
        break;
    }
    case BS_TOP_WIFI: {
        /* 不改本地 UI，等待通知回刷 */
        bool cur = bs_row_switch_is_checked(&m->row_wifi);
        UiRequestAdjustWifiSwitch req = { .sw = cur ? 0U : 1U };
        (void)ui_ipc_send_wifi_switch(&req);
        break;
    }
    case BS_TOP_BLUETOOTH: {
        /* 不改本地 UI，等待通知回刷 */
        bool cur = bs_row_switch_is_checked(&m->row_bluetooth);
        UiRequestAdjustBluetoothSwitch req = { .sw = cur ? 0U : 1U };
        (void)ui_ipc_send_bluetooth_switch(&req);
        break;
    }
    case BS_TOP_TILT: {
        bool next = !bs_row_switch_is_checked(&m->row_tilt);
        bs_row_switch_set_checked(&m->row_tilt, next);
        ctx->state.tilt_on = next;
        bs_attitude_set_tilt_visible(&ctx->views.attitude, next, bs_menu_view_is_top_open(m));
        break;
    }
    case BS_TOP_COMPASS: {
        bool next = !bs_row_switch_is_checked(&m->row_compass);
        bs_row_switch_set_checked(&m->row_compass, next);
        ctx->state.compass_on = next;
        bs_attitude_set_compass_visible(&ctx->views.attitude, next);
        break;
    }
    case BS_TOP_STATUS_BAR: {
        bool next = !bs_row_switch_is_checked(&m->row_status_bar);
        bs_row_switch_set_checked(&m->row_status_bar, next);
        ctx->state.status_bar_on = next;
        lv_obj_set_hidden(ctx->views.status_bar.bar, !next);
        break;
    }
    default:
        break;
    }
}

/* 绑定视频/图像域全部行回调；user_data 编码调节种类/行 id/子行下标 */
void bs_video_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;

    lv_obj_add_event_cb(m->row_lrf.root, top_lrf_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(m->row_image_mode.root, top_image_mode_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_add_event_cb(m->row_brightness.root, top_adjust_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_ADJ_BRIGHTNESS);
    lv_obj_add_event_cb(m->row_contrast.root, top_adjust_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_ADJ_CONTRAST);
    lv_obj_add_event_cb(m->row_sharpness.root, top_adjust_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_ADJ_SHARPNESS);

    lv_obj_add_event_cb(m->row_extend.root, top_switch_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_TOP_EXTEND);
    lv_obj_add_event_cb(m->row_pip.root, top_switch_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_TOP_PIP);
    lv_obj_add_event_cb(m->row_wifi.root, top_switch_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_TOP_WIFI);
    lv_obj_add_event_cb(m->row_bluetooth.root, top_switch_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_TOP_BLUETOOTH);
    lv_obj_add_event_cb(m->row_tilt.root, top_switch_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_TOP_TILT);
    lv_obj_add_event_cb(m->row_compass.root, top_switch_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_TOP_COMPASS);
    lv_obj_add_event_cb(m->row_status_bar.root, top_switch_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)BS_TOP_STATUS_BAR);

    /* LRF 二级 5 行 */
    lv_obj_add_event_cb(m->lrf_switch.root, lrf_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->lrf_single.root, lrf_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->lrf_continuous.root, lrf_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(m->lrf_unit.root, lrf_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);
    lv_obj_add_event_cb(m->lrf_return.root, lrf_sub_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)4U);

    /* Image Mode 二级 9 行 */
    for(uint32_t i = 0; i < 9U; i++) {
        lv_obj_add_event_cb(m->image_mode_rows[i].root, image_mode_item_event_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
}

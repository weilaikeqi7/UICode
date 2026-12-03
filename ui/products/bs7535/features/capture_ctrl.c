/*
 * capture_ctrl.c —— BS7535 05 拍照与录像（L2，无抽屉，操作项显示在底栏）。
 *
 * 页面行为：
 *  - 进入后隐藏左侧抽屉，底栏显示「拍照」「录像」两项，录像带开关（与菜单内其它开关同款）。
 *  - UP/DOWN 在两项间循环移动焦点，ENTER 触发：拍照发 0x03060000，录像发 0x03060001
 *    （recordSwitch 按当前录制状态取反），ESC 返回主菜单并恢复焦点行。
 *  - 图标显隐完全由主控通知驱动：0x02060000 action=1 显示拍照图标 / 0 隐藏；
 *    0x02060001 countUpTime>=0 显示录制指示 / <0 隐藏（bs_ipc_bridge.c）。
 */
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/products/bs7535/features/capture_ctrl.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/menu_schema.h"
#include "ui/products/bs7535/features/bs_features.h"
#include "ui/kit/focus_mgr.h"

#include <string.h>

static void refresh_bar(bs_app_ctx_t * ctx)
{
    bs_drawer_set_visible(&ctx->views.drawer, false);
    bs_sync_ui(ctx);
}

/* 进入页面：隐藏抽屉，焦点按 capture_focus 落到底栏两项之一。 */
void bs_capture_focus_enter(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_state_t * st = &ctx->state;
    bs_hud_bar_view_t * hud = &ctx->views.hud;
    lv_obj_t * objs[2] = { hud->cap_item_capture.root, hud->cap_item_record.root };
    if(st->capture_focus > 1U) st->capture_focus = 0U;
    refresh_bar(ctx);
    (void)ui_focus_set_list(objs, 2U, objs[st->capture_focus]);
}

/* 底栏两项共用的按键处理（按键经全局 lv_group 送到当前聚焦项）。 */
static void on_cap_item_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_state_t * st = &ctx->state;
    if(st->page != BS_PAGE_CAPTURE) return;

    uint32_t key = lv_event_get_key(e);
    if(key == LV_KEY_UP) {
        st->capture_focus = (st->capture_focus == 0U) ? 1U : 0U;
        refresh_bar(ctx);
        (void)ui_focus_obj(st->capture_focus == 0U ? ctx->views.hud.cap_item_capture.root
                                                   : ctx->views.hud.cap_item_record.root);
    } else if(key == LV_KEY_DOWN) {
        st->capture_focus = (st->capture_focus == 0U) ? 1U : 0U;
        refresh_bar(ctx);
        (void)ui_focus_obj(st->capture_focus == 0U ? ctx->views.hud.cap_item_capture.root
                                                   : ctx->views.hud.cap_item_record.root);
    } else if(key == LV_KEY_ENTER) {
        (void)bs_capture_exec(ctx, (uint16_t)st->capture_focus, false, 0);
    } else if(key == LV_KEY_ESC) {
        bs_menu_nav_go_back(ctx);
    }
}

void bs_capture_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    lv_obj_add_event_cb(ctx->views.hud.cap_item_capture.root, on_cap_item_key, LV_EVENT_KEY, ctx);
    lv_obj_add_event_cb(ctx->views.hud.cap_item_record.root, on_cap_item_key, LV_EVENT_KEY, ctx);
}

bool bs_capture_exec(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    if(ctx == NULL) return false;
    (void)is_step;
    (void)delta;
    bs_state_t * st = &ctx->state;

    if(cmd_id == 0U) {
        /* 9.1 拍照请求 0x03060000：无载荷，主控直驱拍照。 */
        (void)ui_ipc_send_capture_media_file();
    } else if(cmd_id == 1U) {
        /* 9.2 录制请求 0x03060001：recordSwitch 0关 1开。 */
        UiRequestRecordMediaFile req;
        req.recordSwitch = st->recording_visible ? 0U : 1U;
        (void)ui_ipc_send_record_media_file(&req);
    }
    return true;
}

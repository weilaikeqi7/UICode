/*
 * zk1756 IPC 回调桥（产品层 <-> 9341 协议 SDK 的适配层）。
 *
 * 职责：把纯协议 SDK 分发来的强类型通知/响应（Wire 结构体）翻译成本产品的
 * 业务动作——写 zk_state_t、直接刷新简单视图（状态栏/菜单行/弹窗）、或转发给
 * features/ 控制器（分划板 zk_reticle_on_*、回放 zk_playback_on_*、设置
 * zk_settings_apply_*）。桥本身不做业务决策，复杂状态机都在 features 内。
 *
 * 线程模型：所有回调由分发器在 LVGL 主循环线程泵出，可直接操作 LVGL 对象。
 * 订阅方式：zk_ipc_bridge_init() 填 ui_ipc_handlers_t 按需订阅表，未填的
 * 消息号被分发器直接丢弃（零产品分支的 SDK 设计）。
 */
#include "ui/products/zk1756/ipc/zk_ipc_bridge.h"
#include "ui/base/keypad_indev.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/ext_dialog.h"
#include "ui/ipc/dispatch/dispatcher.h"
#include "ui/kit/i18n.h"
#include "ui/products/zk1756/features/menu_nav.h"
#include "ui/products/zk1756/features/playback_ctrl.h"
#include "ui/products/zk1756/features/reticle_ctrl.h"

#include <stdio.h>
#include <string.h>

static void detach_self_test_popup(zk_app_ctx_t * ctx)
{
    ui_popup_stack_t * stack = &ctx->views.popup_stack;
    if(ui_popup_stack_top(stack) == &ctx->views.self_test.popup) {
        (void)ui_popup_stack_pop(stack);
    } else if(ui_popup_stack_contains(stack, &ctx->views.self_test.popup)) {
        (void)ui_popup_stack_remove(stack, &ctx->views.self_test.popup);
    }
}

/* 退出自检屏：清理自检定时器、隐藏确认标签并按 osd_all_on 切回主屏/纯净屏 */
static void dismiss_self_test_screen(zk_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    if(ctx->views.self_test.confirm_label != NULL) {
        lv_obj_set_hidden(ctx->views.self_test.confirm_label, true);
    }
    if(ctx->views.self_test.screen != NULL &&
       lv_screen_active() == ctx->views.self_test.screen) {
        lv_obj_t * target = ctx->state.osd_all_on ? ctx->views.main_screen : ctx->views.status_bar.osd_off_screen;
        if(target != NULL) {
            lv_screen_load(target);
        }
    }
}

/* 自检全项通过后延时 1 秒自动回主屏（给用户留出看到“全部通过”的时间） */
static void self_test_auto_pass_cb(lv_timer_t * timer)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)lv_timer_get_user_data(timer);
    if(ctx == NULL) return;
    ctx->self_test_timer = NULL;
    bool was_on_selftest = (ctx->views.self_test.screen != NULL &&
                            lv_screen_active() == ctx->views.self_test.screen);
    dismiss_self_test_screen(ctx);
    if(was_on_selftest && ui_popup_stack_depth(&ctx->views.popup_stack) == 0U) {
        (void)ui_ipc_send_exit_dialog_box();
    }
    lv_timer_delete(timer);
}

/* ---- 1. 系统与导航通知 ---- */
/* 开机语言包未就绪时，保留主控选择，待资源目录到达后应用。 */
static void on_device_init_config(void * user_ctx, const UiNotificationDeviceInitConfig * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    int previous = ui_i18n_current_index();
    int active = ui_i18n_select_by_lang_id((int)msg->language);
    if(active >= 0 && active != previous) {
        lv_label_set_text(ctx->views.menu.settings_language.label, ui_i18n_pack_lang_name(active));
        ui_i18n_notify_listeners();
    }
}

/* 主控下发资源根路径（语言包/媒体等）；translate 目录非空时重扫语言包并全量重译 */
static void on_resource_path(void * user_ctx, const ui_ipc_resource_paths_t * paths)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || paths == NULL) return;

    ctx->state.resources = *paths;
    if(paths->translate[0] != '\0') {
        if(ui_i18n_sync_ipc_dir(paths->translate) == 0) {
            lv_label_set_text(ctx->views.menu.settings_language.label,
                              ui_i18n_pack_lang_name(ui_i18n_current_index()));
            ui_i18n_notify_listeners();
        }
    }
}

/* 物理按键经主控 IPC 转发：仅 inMenu==1（菜单态）才注入 LVGL 键，
 * 非菜单态按键由主控自行处理（如拍照/录像），UI 不响应 */
static void on_key_event(void * user_ctx, const UiNotificationKeyEventInfo * msg)
{
    (void)user_ctx;
    if(msg == NULL || msg->inMenu != 1U) return;
    ui_keypad_inject_ipc_code(msg->keyCode);
}

/* 主控远程操纵菜单：action 0=关闭（option 0 模拟 ESC 逐级退，1 一键收起全部），
 * action 1=打开顶层菜单第 1 页 */
static void on_main_menu_operate(void * user_ctx, const UiNotificationMainMenuOperate * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    if(msg->action == UI_MENU_ACTION_EXIT) {
        if(msg->option == UI_MENU_EXIT_ONE_LEVEL) {
            ui_keypad_simulate_slot(3U); /* ESC */
        } else if(msg->option == UI_MENU_EXIT_ALL) {
            zk_menu_hide_all(ctx);
        }
    } else if(msg->action == UI_MENU_ACTION_OPEN) {
        zk_menu_show_top_page1(ctx);
    }
}

/*
 * 主控控制弹窗显隐：dialogType 0=关闭（option 0 弹栈顶一层，1 清空整个弹窗栈，
 * 均兜底退出未入栈的自检屏并删除自检定时器），1=正在关机（无按钮红框），
 * 2=关机确认（OK/Cancel），4=测距机未打开（单按钮 Confirm）。
 * 弹窗栈清空后须回发 exit_dialog_box 请求，通知主控 UI 已退出对话框态。
 */
static void on_dialog_box_display(void * user_ctx, const UiNotificationDialogBoxDisplay * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    ui_popup_stack_t * stack = &ctx->views.popup_stack;

    if(msg->dialogType == UI_DIALOG_TYPE_CLOSE) {
        /* 只关闭主控打开的外部层（power_off_popup / 自检），本地确认框保持不动。
         * option 0 关一层（外部弹窗优先），option 1 关全部外部层。 */
        bool ext = ui_popup_stack_contains(stack, &ctx->views.dialogs.power_off_popup);
        bool self_test = ui_popup_stack_contains(stack, &ctx->views.self_test.popup) ||
                         lv_screen_active() == ctx->views.self_test.screen ||
                         ctx->self_test_timer != NULL;
        ui_ext_dialog_close_plan_t plan = ui_ext_dialog_plan_close(ext, self_test, msg->option);
        if(plan.close_ext) {
            (void)ui_popup_stack_remove(stack, &ctx->views.dialogs.power_off_popup);
            ctx->state.active_ext_dialog = (uint8_t)ZK_EXT_DLG_NONE;
        }
        if(plan.close_self_test) {
            (void)ui_popup_stack_remove(stack, &ctx->views.self_test.popup);
            dismiss_self_test_screen(ctx);
        }
        if(plan.bad_option) UI_LOG_WARN("[ZK][DLG] unknown close option:%u", (unsigned)msg->option);
        if(plan.send_exit) (void)ui_ipc_send_exit_dialog_box();
    } else if(msg->dialogType == UI_DIALOG_TYPE_SHUTTING_DOWN || msg->dialogType == UI_DIALOG_TYPE_POWER_OFF || msg->dialogType == UI_DIALOG_TYPE_LRF_NOT_OPEN) {
        zk_ext_dialog_t kind = (zk_ext_dialog_t)msg->dialogType;
        ctx->state.active_ext_dialog = (uint8_t)kind;
        zk_dialogs_configure_ext_dialog(&ctx->views.dialogs, kind);
        if(!ui_popup_stack_contains(stack, &ctx->views.dialogs.power_off_popup)) {
            (void)ui_popup_stack_push(stack, &ctx->views.dialogs.power_off_popup);
        } else if(ui_popup_stack_top(stack) != &ctx->views.dialogs.power_off_popup) {
            (void)ui_popup_stack_remove(stack, &ctx->views.dialogs.power_off_popup);
            (void)ui_popup_stack_push(stack, &ctx->views.dialogs.power_off_popup);
        } else if(ctx->views.dialogs.power_off_popup.default_focus != NULL) {
            lv_group_focus_obj(ctx->views.dialogs.power_off_popup.default_focus);
        }
    }
}

/* ---- 2. 分划板与 OSD 通知 ---- */
/* 分划板总体配置（枪数/样式数/颜色数/开关等）转交 reticle_ctrl 状态机处理 */
static void on_reticle_overall(void * user_ctx, const UiNotificationReticleOverallInfo * msg)
{
    zk_reticle_on_notify_overall((zk_app_ctx_t *)user_ctx, msg);
}

/*
 * 分划板叠加图更新通知：主控已把整幅分划位图渲染好，UI 只负责按
 * (display_x/y + cutting_x/y) 把裁剪窗口摆到屏幕正确位置。
 * box 是裁剪视口（尺寸=cutting_w/h），img 在 box 内反向平移 -cutting_x/y，
 * 使整图中的裁剪区域恰好落在视口内。
 */
static void on_reticle_info_update(void * user_ctx, const ui_ipc_reticle_update_t * update)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || update == NULL) return;

    for(uint8_t i = 0; i < update->count && i < UI_MAX_DIVIDING_PLATES_NUM; i++) {
        const ui_ipc_reticle_entry_t * e = &update->entries[i];
        if(e->item_index >= UI_MAX_DIVIDING_PLATES_NUM) continue;

        lv_obj_t * box = ctx->views.status_bar.reticle_overlay_boxes[e->item_index];
        lv_obj_t * img = ctx->views.status_bar.reticle_overlay_images[e->item_index];
        if(box == NULL || img == NULL) continue;

        /* 协议约定 state < 0（如 -1）表示该槽位保持不变，禁止当成“显示”（同 BS7535）。 */
        if(e->state < 0) continue;

        ctx->state.reticle_overlay_state[e->item_index] = (e->state != 0) ? 1U : 0U;
        if(e->state == 0) {
            lv_obj_set_hidden(box, true);
            continue;
        }
        lv_obj_set_size(box, e->cutting_width, e->cutting_height);
        lv_obj_set_pos(box, e->display_x + e->cutting_x, e->display_y + e->cutting_y);
        lv_obj_set_pos(img, -e->cutting_x, -e->cutting_y);

        /* 主控每次写临时 bmp 文件；rename 到带递增序号的 /run/reticleUiN_seq.bmp，
         * 路径每次变化，避免 LVGL 按路径命中旧图缓存不重新解码
         * （本版 LVGL 无 lv_image_cache_drop 公开 API）。 */
        static uint8_t s_bmp_seq[UI_MAX_DIVIDING_PLATES_NUM];
        uint8_t bmp_seq = ++s_bmp_seq[e->item_index];
        char bmp_path[64];
        snprintf(bmp_path, sizeof(bmp_path), "/run/reticleUi%u_%u.bmp",
                 (unsigned)e->item_index, (unsigned)bmp_seq);
        if(e->name[0] != '\0') {
            (void)rename(e->name, bmp_path);
        }
        /* 主控临时文件尚未就绪/无权限时隐藏并清状态，不留空框（同 BS7535） */
        FILE * bmp_fp = fopen(bmp_path, "rb");
        if(bmp_fp == NULL) {
            ctx->state.reticle_overlay_state[e->item_index] = 0U;
            lv_obj_set_hidden(box, true);
            continue;
        }
        fclose(bmp_fp);
        if(!ctx->state.in_playback_page) {
            lv_obj_set_hidden(box, false);
        }
        char lv_src[80];
        /* "A:" 为 LVGL 文件系统驱动盘符前缀，指向 POSIX 路径 */
        snprintf(lv_src, sizeof(lv_src), "A:%s", bmp_path);
        lv_image_set_src(img, lv_src);
        lv_obj_update_layout(box);
        /* 删除上一序号的旧图文件，避免 /run 堆积（已解码内容在内存中） */
        char old_bmp_path[64];
        snprintf(old_bmp_path, sizeof(old_bmp_path), "/run/reticleUi%u_%u.bmp",
                 (unsigned)e->item_index, (unsigned)(uint8_t)(bmp_seq - 1U));
        (void)remove(old_bmp_path);
    }
}

/* OSD 总开关：all=0 时切到专用“纯净屏”（只留测距等最少元素），而非逐个隐藏控件 */
static void on_osd_show_switch(void * user_ctx, const UiNotificationOsdShowSwitch * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.osd_all_on = (msg->all == 1);
    ctx->state.osd_datetime_on = (msg->datetime == 1);

    /* 主控在停止播放时会先发 OSD all=1（恢复预览 HUD）、再发 MEDIA_FILE_PLAY_OPERATE(0)。
     * 停止播放的预期落点是回放列表（与 BS7535 exit_fullscreen_to_grid 一致），
     * 不是退出回放页：播放条收到 all=1 时先退回列表并重建焦点；OSD(0)（开始播放）
     * 只切纯观屏，不能把列表误退。 */
    zk_playback_view_t * pv = &ctx->views.playback;
    bool in_playback = ctx->state.in_playback_page ||
                       ctx->state.playback_page_active ||
                       (pv->screen != NULL && lv_screen_active() == pv->screen) ||
                       (pv->playbar_screen != NULL && lv_screen_active() == pv->playbar_screen);
    bool on_playbar = pv->playbar_screen != NULL && lv_screen_active() == pv->playbar_screen;

    if(msg->all == 1) {
        /* 播放结束：播放条退回回放列表；已在列表或主屏则保持不动 */
        if(on_playbar) {
            zk_playback_return_to_list(ctx);
        } else if(!in_playback) {
            lv_screen_load(ctx->views.main_screen);
        }
    } else if(msg->all == 0) {
        lv_screen_load(ctx->views.status_bar.osd_off_screen);
    }

    if(ctx->views.status_bar.date_item != NULL) {
        lv_obj_set_hidden(ctx->views.status_bar.date_item, !ctx->state.osd_datetime_on);
    }
    if(ctx->views.status_bar.time_item != NULL) {
        lv_obj_set_hidden(ctx->views.status_bar.time_item, !ctx->state.osd_datetime_on);
    }
}

/* 媒体播放操作通知（主控 playMedia/stopPlay 时下发）：与 BS7535 一致，
 * action=0 表示主控已停止播放，若 UI 还停在播放条就退回回放列表并重建焦点
 * （不退出回放页）；已在列表或主屏时忽略。 */
static void on_media_play_operate(void * user_ctx, const UiNotificationMediaFilePlayOperate * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL || msg->action != 0U) return;

    zk_playback_view_t * pv = &ctx->views.playback;
    if(ctx->state.in_playback_page && ctx->state.playback_page_active &&
       pv->playbar_screen != NULL && lv_screen_active() == pv->playbar_screen) {
        zk_playback_return_to_list(ctx);
    }
}

/* ---- 3. 视频 / 媒体 / 外设通知 ---- */
/* 变倍通知：precision 为小数位数，同步格式化更新分划校准缩放标签（无像素比例换算） */
static void on_video_zoom(void * user_ctx, const UiNotificationVideoZoomInfo * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.zoom_value = msg->zoomValue;
    ctx->state.zoom_precision = msg->precision;
    zk_status_bar_set_zoom(&ctx->views.status_bar, msg->zoomValue, msg->precision);
    zk_reticle_refresh_calib_zoom(ctx);
}

/* 画面冻结通知：校枪归零时主控会冻结画面，校准界面需同步冻结提示 */
static void on_video_freezing(void * user_ctx, const UiNotificationVideoOutputFreezing * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.freeze_on = (msg->state != 0U);
    zk_reticle_refresh_calib_freeze(ctx);
}

/* 红外伪彩（极性）模式切换：mode 合法域 0..8，同步菜单行文案与状态栏图标 */
static void on_infrared_pseudo_color(void * user_ctx, const UiNotificationInfraredPseudoColorMode * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL || msg->mode >= ZK_PSEUDO_COLOR_MAX) return;

    ctx->state.pseudo_color = msg->mode;
    zk_menu_view_set_top_item(&ctx->views.menu,
                              ZK_TOP_IMAGE_MODE,
                              zk_pseudo_color_key(msg->mode));
    zk_status_bar_set_polarity(&ctx->views.status_bar, msg->mode);
}

/* 红外参数响应：按主控回包动态限制伪彩与观测场景可选数量 */
static void on_rsp_get_ir_para(void * user_ctx, const UiResponseGetVideoInputInfraredParameters * res)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || res == NULL || res->result != 0U) return;
    if(res->pseudoColorCount >= 1U && res->pseudoColorCount <= ZK_PSEUDO_COLOR_MAX) {
        ctx->state.pseudo_color_count = res->pseudoColorCount;
        zk_menu_view_set_pseudo_color_count(&ctx->views.menu, ctx->state.pseudo_color_count);
    }
    if(res->observeSceneCount >= 1U && res->observeSceneCount <= ZK_IMAGE_SCENE_MAX) {
        ctx->state.ir_scenario_count = res->observeSceneCount;
        if(ctx->state.ir_scenario >= ctx->state.ir_scenario_count) {
            ctx->state.ir_scenario = 0U;
            zk_menu_view_set_top_item(&ctx->views.menu,
                                      ZK_TOP_IMAGE_SCENE,
                                      zk_image_scene_key(ctx->state.ir_scenario));
            zk_status_bar_set_image_scene(&ctx->views.status_bar, ctx->state.ir_scenario);
        }
    }
}

/* 拍照状态：action 1=拍照中显示快门图标，其余隐藏 */
static void on_capture_status(void * user_ctx, const UiNotificationCaptureStatus * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL || ctx->views.status_bar.snapshot_image == NULL) return;
    lv_obj_set_hidden(ctx->views.status_bar.snapshot_image, msg->action != 1U);
}

/* 录像状态：countUpTime 为已录秒数，协议约定 <0 表示未录像（隐藏指示器） */
static void on_record_status(void * user_ctx, const UiNotificationRecordStatus * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    zk_status_bar_view_t * sb = &ctx->views.status_bar;
    if(sb->record_indicator == NULL || sb->record_time_label == NULL) return;

    if(msg->countUpTime < 0) {
        lv_obj_set_hidden(sb->record_indicator, true);
        ctx->state.recording_visible = false;
        return;
    }

    int hours = msg->countUpTime / 3600;
    int mins = (msg->countUpTime % 3600) / 60;
    int secs = msg->countUpTime % 60;
    lv_label_set_text_fmt(sb->record_time_label, "%02d:%02d:%02d", hours, mins, secs);
    if(!ctx->state.recording_visible) {
        lv_obj_set_hidden(sb->record_indicator, false);
        ctx->state.recording_visible = true;
    }
}

/* WiFi/蓝牙开关状态：同步菜单开关行勾选态与状态栏 WiFi 图标 */
static void on_device_status(void * user_ctx, const UiNotificationDeviceStatus * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.wifi_on = (msg->wifi == 1U);
    ctx->state.bluetooth_on = (msg->bluetooth == 1U);
    zk_row_switch_set_checked(&ctx->views.menu.row_wifi, ctx->state.wifi_on);
    zk_row_switch_set_checked(&ctx->views.menu.row_bluetooth, ctx->state.bluetooth_on);
    zk_status_bar_set_wifi(&ctx->views.status_bar, ctx->state.wifi_on);
}

/*
 * 外设自检通知：selfItem[i] 每项 0/1/2（越界值兜底为 0），先缓存到 state
 * 以支持语言切换时重译。selfCheckState==1 表示自检流程结束：
 * 自检完成态下协议约定各项仅取 1(通过)/2(失败)。页面只展示 5 项
 * （红外/存储卡/WIFI/测距/罗盘），仅这 5 项全为 1 时视为全通过 -> 1 秒后自动回主屏；
 * 可见光与卫星定位仅缓存、不展示也不参与判定；否则弹自检结果屏 + 确认弹窗。
 */
static void on_self_test(void * user_ctx, const UiNotificationPeripheralSelfTestInfo * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    for(uint32_t i = 0; i < ZK_SELF_TEST_ITEMS; i++) {
        ctx->state.self_test_items[i] = (msg->selfItem[i] < 3U) ? msg->selfItem[i] : 0U;
    }
    zk_self_test_view_apply_states(&ctx->views.self_test, ctx->state.self_test_items);

    if(msg->selfCheckState != 1U) return;

    if(ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }

    bool all_pass = true;
    for(uint32_t i = 0; i < ZK_SELF_TEST_VISIBLE_ITEMS; i++) {
        if(ctx->state.self_test_items[zk_self_test_visible_idx[i]] != 1U) {
            all_pass = false;
            break;
        }
    }

    if(all_pass) {
        bool on_selftest = (ctx->views.self_test.screen != NULL &&
                            lv_screen_active() == ctx->views.self_test.screen) ||
                           ui_popup_stack_contains(&ctx->views.popup_stack, &ctx->views.self_test.popup);
        detach_self_test_popup(ctx);
        if(ctx->views.self_test.confirm_label != NULL) {
            lv_obj_set_hidden(ctx->views.self_test.confirm_label, true);
        }
        if(on_selftest) {
            ctx->self_test_timer = lv_timer_create(self_test_auto_pass_cb, 1000, ctx); lv_timer_set_repeat_count(ctx->self_test_timer, 1);
        }
    } else {
        lv_obj_set_hidden(ctx->views.self_test.confirm_label, false);
        if(ctx->views.self_test.screen != NULL &&
           lv_screen_active() != ctx->views.self_test.screen) {
            lv_screen_load(ctx->views.self_test.screen);
        }
        if(!ui_popup_stack_contains(&ctx->views.popup_stack, &ctx->views.self_test.popup)) {
            (void)ui_popup_stack_push(&ctx->views.popup_stack, &ctx->views.self_test.popup);
        }
    }

    /*
     * 自检下标 2（第 3 项，Memory Card）：通过(1)时以 LV_OPA_100 更新状态栏 SD 图标
     * （注意 sd_icon 未设自定义 recolor 色，沿用历史渲染逻辑）。
     */
    if(ctx->views.status_bar.sd_icon != NULL) {
        lv_obj_set_style_image_recolor_opa(ctx->views.status_bar.sd_icon,
                                           ctx->state.self_test_items[2] == 1U ? LV_OPA_100 : LV_OPA_0,
                                           LV_PART_MAIN);
    }
}

/* 外设实时信息：SD 剩余容量与电量百分比（充电态/电量显示模式两参本实现未消费，传 0） */
static void on_peripheral_realtime(void * user_ctx, const UiNotificationPeripheralRealTimeInfo * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    if(ctx->views.status_bar.sd_label != NULL) {
        lv_label_set_text_fmt(ctx->views.status_bar.sd_label, "%.1fG", (double)msg->sdAvailableGB);
    }
    zk_status_bar_set_battery(&ctx->views.status_bar, 0U, 0U, msg->batteryPercent);
}

/* 坏点检测阈值范围通知：min/default/max 供坏点校准界面做步进边界 */
static void on_bad_pixel_threshold(void * user_ctx, const UiNotificationInfraredBadPixelThreshold * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.bad_pixel_min = msg->minValue;
    ctx->state.bad_pixel_threshold = msg->defaultValue;
    ctx->state.bad_pixel_max = msg->maxValue;
    lv_label_set_text_fmt(ctx->views.menu.bp_threshold.value_label, "%u", (unsigned)msg->defaultValue);
}

/* 已标记坏点数量通知：缓存并刷新菜单行数值 */
static void on_bad_pixel_count(void * user_ctx, const UiNotificationInfraredBadPixelCount * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.bad_pixel_count = msg->badPixelCount;
    lv_label_set_text_fmt(ctx->views.menu.bp_count.value_label, "%u", (unsigned)msg->badPixelCount);
}

/* 热像素修正值通知：缓存并刷新菜单行数值 */
static void on_hot_pixel_correction(void * user_ctx, const UiNotificationInfraredHotPixelRepairCorrection * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    ctx->state.hot_pixel_correction = msg->value;
    lv_label_set_text_fmt(ctx->views.menu.hp_correction.value_label, "%u", (unsigned)msg->value);
}

/* 罗盘姿态实时数据（yaw/roll/pitch）：驱动姿态仪视图，不入 state（高频瞬态） */
static void on_compass_data(void * user_ctx, const UiNotificationCompassData * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    zk_attitude_update(&ctx->views.attitude, msg->yaw, msg->roll, msg->pitch);
}

/* 磁偏角初始值通知：作为“已提交值”写入六位编辑模型并同步弹窗数字 */
static void on_magnetic_declination(void * user_ctx, const UiNotificationInitialMagneticDeclination * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;

    zk_declination_from_deg(&ctx->state.declination, msg->magneticDeclination, true);
    zk_dialogs_sync_declination_digits(&ctx->views.dialogs, &ctx->state.declination);
}

/*
 * 激光测距仪开关状态：state 0=关（隐藏读数、菜单置 OFF），1=开（显示 "----"
 * 占位读数等待首次测距）。打开时同时显示主屏与 OSD 纯净屏两处读数框。
 */
static void on_range_finder_status(void * user_ctx, const UiNotificationRangeFinderStatus * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    zk_menu_view_t * m = &ctx->views.menu;
    zk_status_bar_view_t * sb = &ctx->views.status_bar;

    const char * suffix = (ctx->state.distance_unit == 0U) ? "M" : "Y";
    if(msg->state == 0U) {
        ctx->state.rangefinder_on = false;
        ctx->state.range_continuous_on = false;
        zk_row_switch_set_checked(&m->lrf_switch, false);
        zk_row_switch_set_checked(&m->lrf_continuous, false);
        zk_menu_view_set_top_item(m, ZK_TOP_LRF, "off");
        lv_obj_set_hidden(sb->range_readout, true);
        lv_obj_set_hidden(sb->osd_off_range_box, true);
    } else if(msg->state == 1U) {
        ctx->state.rangefinder_on = true;
        zk_row_switch_set_checked(&m->lrf_switch, true);
        zk_menu_view_set_top_item(m, ZK_TOP_LRF, "on");
        lv_label_set_text_fmt(sb->range_label, "----%s", suffix);
        lv_label_set_text_fmt(sb->osd_off_range_label, "----%s", suffix);
        lv_obj_set_hidden(sb->range_readout, false);
        lv_obj_set_hidden(sb->osd_off_range_box, false);
    }
}

/* 测距结果：targetCount==0 时视图显示 "----"，单位换算（米/码）在视图内完成 */
static void on_range_data(void * user_ctx, const UiNotificationRangeData * msg)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || msg == NULL) return;
    zk_status_bar_set_range(&ctx->views.status_bar,
                            msg->targetCount,
                            msg->firstDistance,
                            ctx->state.distance_unit);
}

/* ---- 4. 响应适配 ---- */
/*
 * 以下均为出站请求的响应适配器：与 ui/ipc/client 的 send API 一一对应。
 * 查询类（version/wifi/config）在这里过滤 result!=0 后交 settings_ctrl 回填；
 * 分划板/回放类直接转发给 features 控制器——它们的响应携带操作上下文
 * （pending_mark_op / pending_dist_op / save_pending 等），必须由控制器
 * 状态机结合在途操作解释成败，桥不做任何判断。
 */
static void on_rsp_get_app_version(void * user_ctx, const ui_ipc_version_info_t * info)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || info == NULL || info->result != 0U) return;
    zk_settings_show_app_version(ctx, info->version);
}

static void on_rsp_get_wifi_info(void * user_ctx, const ui_ipc_wifi_info_t * info)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || info == NULL || info->result != 0U) return;
    zk_settings_show_wifi_info(ctx, info);
}

static void on_rsp_get_user_common_config(void * user_ctx, const UiResponseGetUserCommonConfig * res)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || res == NULL || res->result != 0U) return;
    zk_settings_apply_user_common(ctx, res);
}

static void on_rsp_get_user_media_config(void * user_ctx, const UiResponseGetUserMediaConfig * res)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || res == NULL || res->result != 0U) return;
    zk_settings_apply_user_media(ctx, res);
}

static void on_rsp_set_user_media_config(void * user_ctx, const UiResponseSetUserMediaConfig * res)
{
    zk_app_ctx_t * ctx = (zk_app_ctx_t *)user_ctx;
    if(ctx == NULL || res == NULL || res->result != 0U) return;
    zk_settings_apply_set_user_media(ctx, res);
}

static void on_rsp_set_reticle_common_config(void * user_ctx, const UiResponseSetReticleCommonConfig * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_common_config(res);
}

static void on_rsp_weapon_set_reticle_style(void * user_ctx, const UiResponseWeaponSetReticleStyle * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_style(res);
}

static void on_rsp_weapon_set_reticle_color(void * user_ctx, const UiResponseWeaponSetReticleColor * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_color(res);
}

static void on_rsp_weapon_set_reticle_brightness(void * user_ctx, const UiResponseWeaponSetReticleBrightness * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_brightness(res);
}

static void on_rsp_weapon_save_config(void * user_ctx, const UiResponseWeaponSaveConfig * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_save_config(res);
}

static void on_rsp_weapon_mark_config_operate(void * user_ctx, const UiResponseWeaponMarkConfigOperate * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_mark_config_operate(res);
}

static void on_rsp_weapon_set_default_shoot_distance(void * user_ctx, const UiResponseWeaponSetDefaultShootDistance * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_default_distance(res);
}

static void on_rsp_weapon_operate_shoot_distance(void * user_ctx, const UiResponseWeaponOperateShootDistance * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_operate_distance(res);
}

static void on_rsp_weapon_set_shoot_position(void * user_ctx, const UiResponseWeaponSetShootPosition * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_shoot_position(res);
}

static void on_rsp_weapon_set_shoot_zero(void * user_ctx, const UiResponseWeaponSetShootZero * res)
{
    (void)user_ctx;
    (void)zk_reticle_on_rsp_set_shoot_zero(res);
}

static void on_rsp_get_media_list(void * user_ctx, const ui_ipc_media_list_t * list)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_file_list(list);
}

static void on_rsp_delete_media(void * user_ctx, const UiResponseDeleteMediaFile * res)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_delete(res);
}

static void on_rsp_play_media(void * user_ctx, const UiResponsePlayMediaFile * res)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_play(res);
}

static void on_rsp_stop_media_play(void * user_ctx, const UiResponseStopMediaFilePlay * res)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_stop(res);
}

static void on_rsp_play_adjacent_media(void * user_ctx, const UiResponsePlayAdjacentMediaFile * res)
{
    (void)user_ctx;
    (void)zk_playback_on_rsp_adjacent(res);
}

/*
 * 注册本产品订阅表：只填关心的通知/响应槽位，其余保持 NULL（分发器跳过）。
 * user_ctx 统一传 zk_app_ctx_t*，所有回调据此访问 state 与 views。
 */
void zk_ipc_bridge_init(zk_app_ctx_t * ctx)
{
    ui_ipc_handlers_t h;
    memset(&h, 0, sizeof(h));

    h.notify.on_device_init_config    = on_device_init_config;
    h.notify.on_resource_path         = on_resource_path;
    h.notify.on_key_event             = on_key_event;
    h.notify.on_main_menu_operate     = on_main_menu_operate;
    h.notify.on_dialog_box_display    = on_dialog_box_display;
    h.notify.on_reticle_overall       = on_reticle_overall;
    h.notify.on_reticle_info_update   = on_reticle_info_update;
    h.notify.on_osd_show_switch       = on_osd_show_switch;
    h.notify.on_video_zoom            = on_video_zoom;
    h.notify.on_video_freezing        = on_video_freezing;
    h.notify.on_infrared_pseudo_color = on_infrared_pseudo_color;
    h.notify.on_capture_status        = on_capture_status;
    h.notify.on_record_status         = on_record_status;
    h.notify.on_media_play_operate    = on_media_play_operate;
    h.notify.on_device_status         = on_device_status;
    h.notify.on_self_test             = on_self_test;
    h.notify.on_peripheral_realtime   = on_peripheral_realtime;
    h.notify.on_bad_pixel_threshold   = on_bad_pixel_threshold;
    h.notify.on_bad_pixel_count       = on_bad_pixel_count;
    h.notify.on_hot_pixel_correction  = on_hot_pixel_correction;
    h.notify.on_compass_data          = on_compass_data;
    h.notify.on_magnetic_declination  = on_magnetic_declination;
    h.notify.on_range_finder_status   = on_range_finder_status;
    h.notify.on_range_data            = on_range_data;

    h.response.on_get_app_version                   = on_rsp_get_app_version;
    h.response.on_get_wifi_info                     = on_rsp_get_wifi_info;
    h.response.on_get_infrared_para                 = on_rsp_get_ir_para;
    h.response.on_get_user_common_config            = on_rsp_get_user_common_config;
    h.response.on_get_user_media_config             = on_rsp_get_user_media_config;
    h.response.on_set_user_media_config             = on_rsp_set_user_media_config;
    h.response.on_set_reticle_common_config         = on_rsp_set_reticle_common_config;
    h.response.on_weapon_set_reticle_style          = on_rsp_weapon_set_reticle_style;
    h.response.on_weapon_set_reticle_color          = on_rsp_weapon_set_reticle_color;
    h.response.on_weapon_set_reticle_brightness     = on_rsp_weapon_set_reticle_brightness;
    h.response.on_weapon_save_config                = on_rsp_weapon_save_config;
    h.response.on_weapon_mark_config_operate        = on_rsp_weapon_mark_config_operate;
    h.response.on_weapon_set_default_shoot_distance = on_rsp_weapon_set_default_shoot_distance;
    h.response.on_weapon_operate_shoot_distance     = on_rsp_weapon_operate_shoot_distance;
    h.response.on_weapon_set_shoot_position         = on_rsp_weapon_set_shoot_position;
    h.response.on_weapon_set_shoot_zero             = on_rsp_weapon_set_shoot_zero;
    h.response.on_get_media_list                    = on_rsp_get_media_list;
    h.response.on_delete_media                      = on_rsp_delete_media;
    h.response.on_play_media                        = on_rsp_play_media;
    h.response.on_play_adjacent_media               = on_rsp_play_adjacent_media;
    h.response.on_stop_media_play                   = on_rsp_stop_media_play;

    ui_ipc_register_handlers(&h, ctx);
}

/* 注销订阅并清理桥内定时器，防止退出后回调访问已销毁视图 */
void zk_ipc_bridge_deinit(zk_app_ctx_t * ctx)
{
    if(ctx != NULL && ctx->self_test_timer != NULL) {
        lv_timer_delete(ctx->self_test_timer);
        ctx->self_test_timer = NULL;
    }
    ui_ipc_register_handlers(NULL, NULL);
}

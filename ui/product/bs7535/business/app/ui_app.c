//
// 应用级 UI 装配（实现）
//
// 见 ui_app.h 说明：把原先散落在生成代码（ui/generated/core/ui.c 与生成屏幕）
// 里的「业务装配」收拢到这里。
//

#include "ui_app.h"
#include "ui_keymap.h"
#include "ui.h"
#include "ui/core/app_state.h"
#include "ui/core/language_manager.h"
#include <string.h>

#include "business/reticle/reticle_distance_mgr.h"
#include "business/reticle/reticle_feature.h"
#include "business/menu/navigation/event_registry.h"
#include "business/menu/builder/builder.h"
#include "business/menu/model/subpages.h"
#include "business/playback/playback_page.h"
#include "business/playback/playback_handlers.h"
#include "business/playback/playback_bridge.h"
#include "ui/ipc/media_response_port.h"
#include "ui/ipc/reticle_response_port.h"
#include "business/ipc/reticle_response_adapter.h"
#include "business/menu/navigation/visibility.h"
#include "menu/menu_view_port.h"

/* SquareLine 惯用的空动作对象（保留以兼容既有引用）。 */
lv_obj_t * ui_initial_actions;

/* 弹窗栈 + 弹窗描述符（原定义在生成文件中）。 */
popup_stack_t g_popup_stack;
popup_desc_t g_popup_poweroff;
popup_desc_t g_popup_self;
static char * s_info_values[4];
static bool s_info_wifi;

static void ui_app_refresh_info(void)
{
    if(ui_dialog_info_label == NULL) return;
    if(s_info_wifi) {
        lv_label_set_text_fmt(ui_dialog_info_label, "%s : %s\n%s : %s\n%s : %s\n%s : %s",
                              LanguageManager_TranslateUi("Device name"), s_info_values[0],
                              LanguageManager_TranslateUi("Password"), s_info_values[1],
                              LanguageManager_TranslateUi("Video URL"), s_info_values[2],
                              LanguageManager_TranslateUi("Version"), s_info_values[3] ? s_info_values[3] : "");
    } else if(s_info_values[3] != NULL) {
        lv_label_set_text(ui_dialog_info_label, s_info_values[3]);
    }
    lv_obj_set_style_base_dir(ui_dialog_info_label, LV_BASE_DIR_LTR, LV_PART_MAIN);
    lv_label_set_long_mode(ui_dialog_info_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_height(ui_dialog_info_label, LV_SIZE_CONTENT);
}

void ui_show_wifi_info_dialog(const char * ssid, const char * password, const char * video_url)
{
    if(ui_dialog_info_label == NULL) return;
    const char * values[] = { ssid, password, video_url };
    for(size_t index = 0; index < 3; index++) {
        char * copy = lv_strdup(values[index] ? values[index] : "");
        if(copy == NULL) return;
        lv_free(s_info_values[index]);
        s_info_values[index] = copy;
    }
    s_info_wifi = true;
    ui_app_refresh_info();
    menu_show_info_dialog();
}

void ui_show_app_version(const char * version)
{
    if(ui_dialog_info_label == NULL || version == NULL) return;
    char * copy = lv_strdup(version);
    if(copy == NULL) return;
    lv_free(s_info_values[3]);
    s_info_values[3] = copy;
    s_info_wifi = false;
    ui_app_refresh_info();
}

void ui_app_link_popups(void)
{    if(ui_dialog_power_off != NULL) {
        lv_group_t * group = lv_group_create();
        lv_group_add_obj(group, ui_comp_get_child(ui_dialog_power_off, UI_COMP_DIALOGEG_DIALOGOK));
        lv_group_add_obj(group, ui_comp_get_child(ui_dialog_power_off, UI_COMP_DIALOGEG_DIALOGCANCEL));
        g_popup_poweroff.root = ui_dialog_power_off;
        g_popup_poweroff.group = group;
        g_popup_poweroff.default_focus = ui_comp_get_child(ui_dialog_power_off, UI_COMP_DIALOGEG_DIALOGCANCEL);
    }

    if(ui_self_check_page != NULL) {
        lv_group_t * group = lv_group_create();
        lv_group_add_obj(group, ui_self_check_confirm_label);
        g_popup_self.root = ui_self_check_page;
        g_popup_self.group = group;
        g_popup_self.default_focus = ui_self_check_confirm_label;
    }
}

/* 少数控件初值依赖业务数据，由业务层在构建后填充。 */
static void ui_app_apply_initial_state(void)
{
    if(ui_bad_pixel_threshold_row != NULL) {
        lv_label_set_text_fmt(ui_comp_get_child(ui_bad_pixel_threshold_row, UI_COMP_MCITEM_MCP2P1L2),
                              "%u",
                              g_app.bad_point.threshold);
    }
}

/*--------------------------------------------------------------------------
 * 多语言
 *------------------------------------------------------------------------*/

/* 业务层统一入口：写文字（调用方已按语义选好 TranslateUi / TranslateLiteral）。 */
void ui_app_apply_label_text(lv_obj_t * label, const char * text)
{
    if(label == NULL || text == NULL) return;
    lv_label_set_text(label, text);
    bool is_english = LanguageManager_IsSourceLanguage() != 0;
    lv_obj_t * dialogs[] = { ui_dialog_save_reticle, ui_dialog_save_changes, ui_dialog_power_off,
                            ui_dialog_compass_calib, ui_dialog_pixel_clear, ui_dialog_format_sd,
                            s_dlg_zero };
    for(size_t i = 0; i < sizeof(dialogs) / sizeof(dialogs[0]); i++) {
        if(dialogs[i] != NULL && label == ui_comp_get_child(dialogs[i], UI_COMP_DIALOGEG_DIALOGTEXT_LABEL)) {
            lv_obj_set_width(label, is_english ? LV_SIZE_CONTENT : lv_pct(100));
            lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
            return;
        }
    }
    if(ui_dialog_factory_reset_label != NULL && label == ui_dialog_factory_reset_label) {
        lv_obj_set_width(label, is_english ? LV_SIZE_CONTENT : lv_pct(100));
        lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

/*
 * 对话框与静态面板文字：界面代码写死的原文（含手工换行）。源语言（英文）下必须原样显示，
 * 其它语言才按语言包翻译，因此用 TranslateLiteral 而不是 TranslateUi。
 * 值拷贝保存 source 副本，避免动态字符串指针失效；容量预留 80 槽位。
 */
static struct {
    lv_obj_t * label;
    char source[128];
} s_dialog_text[80];
static size_t s_dialog_text_count;

void ui_app_set_text(lv_obj_t * label, const char * source)
{
    size_t index;

    if(label == NULL || source == NULL) return;
    for(index = 0; index < s_dialog_text_count; index++) {
        if(s_dialog_text[index].label == label) break;
    }
    if(index == s_dialog_text_count) {
        if(index == sizeof(s_dialog_text) / sizeof(s_dialog_text[0])) {
            LV_LOG_WARN("[LANG] s_dialog_text capacity (%u) reached, dropping '%s'",
                        (unsigned)(sizeof(s_dialog_text) / sizeof(s_dialog_text[0])), source);
            return;
        }
        s_dialog_text_count++;
        s_dialog_text[index].label = label;
    }
    lv_snprintf(s_dialog_text[index].source, sizeof(s_dialog_text[index].source), "%s", source);
    ui_app_apply_label_text(label, LanguageManager_TranslateLiteral(source));
}

static void ui_app_relocalize_dialogs(void)
{
    for(size_t index = 0; index < s_dialog_text_count; index++) {
        ui_app_apply_label_text(s_dialog_text[index].label,
                                LanguageManager_TranslateLiteral(s_dialog_text[index].source));
    }
}

/* 开关文字是生成代码写死的 OFF/ON：源语言下原样显示，其它语言按语言包翻译。 */
void ui_app_refresh_switch(lv_obj_t * row)
{
    lv_obj_t * control = ui_comp_get_child(row, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    lv_obj_t * label = ui_comp_get_child(row, UI_COMP_ROWSWITCH_CONTPILL_SWITCHLABEL);
    if(control == NULL || label == NULL) return;
    bool checked = lv_obj_has_state(control, LV_STATE_CHECKED);
    lv_label_set_text(label, LanguageManager_TranslateLiteral(checked ? "ON" : "OFF"));
}

static void ui_app_switch_changed(lv_event_t * event)
{
    ui_app_refresh_switch(lv_event_get_user_data(event));
}

void ui_app_bind_switch(lv_obj_t * row)
{
    lv_obj_t * control = ui_comp_get_child(row, UI_COMP_ROWSWITCH_CONTPILL_SWITCH);
    if(control == NULL) return;
    lv_obj_add_event_cb(control, ui_app_switch_changed, LV_EVENT_VALUE_CHANGED, row);
    ui_app_refresh_switch(row);
}

static void ui_app_bind_dialogs(void)
{
    lv_obj_t * dialogs[] = { ui_dialog_save_reticle, ui_dialog_save_changes, ui_dialog_power_off,
                            ui_dialog_compass_calib, ui_dialog_pixel_clear, ui_dialog_format_sd };
    const char * messages[] = {
        "Save all changes related to \ndividing lines?",
        "Detected changes, do you \nwant to save them?",
        "Is the device powered off?",
        "Rotate 360° around the three \naxes(X, Y, Z) for three times each.",
        "When performing hot pixel \nrepair, please close the \nobjective lens cover",
        "Confirm formatting the SD card?"
    };
    for(size_t index = 0; index < sizeof(dialogs) / sizeof(dialogs[0]); index++) {
        ui_app_set_text(ui_comp_get_child(dialogs[index], UI_COMP_DIALOGEG_DIALOGTEXT_LABEL), messages[index]);
        ui_app_set_text(ui_comp_get_child(dialogs[index], UI_COMP_DIALOGEG_DIALOGOK_LABEL),
                        index == 3 ? "Start" : "OK");
        ui_app_set_text(ui_comp_get_child(dialogs[index], UI_COMP_DIALOGEG_DIALOGCANCEL_LABEL), "Cancel");
    }
    ui_app_set_text(ui_dialog_factory_reset_label, "Are you sure you want to restore\nfactory settings ?");
    ui_app_set_text(ui_comp_get_child(ui_dialog_factory_reset_ok, UI_COMP_ROWITEM_LABEL), "OK");
    ui_app_set_text(ui_comp_get_child(ui_dialog_factory_reset_cancel, UI_COMP_ROWITEM_LABEL), "Cancel");
    ui_app_set_text(ui_comp_get_child(ui_dialog_info_ok, UI_COMP_ROWITEM_LABEL), "Confirm");
    ui_app_set_text(ui_comp_get_child(ui_date_editor_confirm, UI_COMP_ROWITEM_LABEL), "Confirm");
    ui_app_set_text(ui_comp_get_child(ui_time_editor_confirm, UI_COMP_ROWITEM_LABEL), "Confirm");
    ui_app_set_text(ui_self_check_confirm_label, "Confirm");
    ui_app_set_text(ui_comp_get_child(ui_number_input_ok, UI_COMP_ROWITEM_LABEL), "Save");
    ui_app_set_text(ui_comp_get_child(ui_number_input_cancel, UI_COMP_ROWITEM_LABEL), "Cancel");
    ui_app_set_text(ui_comp_get_child(ui_bad_pixel_repair_row, UI_COMP_ROWITEM_LABEL), "Bad Pixel Repair");
    ui_app_set_text(ui_comp_get_child(ui_hot_pixel_repair_row, UI_COMP_ROWITEM_LABEL), "Hot Pixel Repair");
    ui_app_set_text(ui_comp_get_child(ui_bad_pixel_menu_return, UI_COMP_ROWITEM_LABEL), "Return");
    ui_app_set_text(ui_comp_get_child(ui_bad_pixel_count_row, UI_COMP_MCITEM_MCP2P1L1), "Number");
    ui_app_set_text(ui_comp_get_child(ui_bad_pixel_threshold_row, UI_COMP_MCITEM_MCP2P1L1), "Threshold");
    ui_app_set_text(ui_comp_get_child(ui_bad_pixel_clear_row, UI_COMP_MCITEM_MCP2P1L1), "Clear");
    ui_app_set_text(ui_comp_get_child(ui_bad_pixel_restore_row, UI_COMP_MCITEM_MCP2P1L1), "Restore");
    ui_app_set_text(ui_comp_get_child(ui_bad_pixel_save_row, UI_COMP_MCITEM_MCP2P1L1), "Save");
    ui_app_set_text(ui_comp_get_child(ui_bad_pixel_return_row, UI_COMP_MCITEM_MCP2P1L1), "return");
    ui_app_set_text(ui_comp_get_child(ui_hot_pixel_correction_row, UI_COMP_MCITEM_MCP2P1L1), "Correction");
    ui_app_set_text(ui_comp_get_child(ui_hot_pixel_clear_row, UI_COMP_MCITEM_MCP2P1L1), "Clear");
    ui_app_set_text(ui_comp_get_child(ui_hot_pixel_restore_row, UI_COMP_MCITEM_MCP2P1L1), "Restore");
    ui_app_set_text(ui_comp_get_child(ui_hot_pixel_save_row, UI_COMP_MCITEM_MCP2P1L1), "Save");
    ui_app_set_text(ui_comp_get_child(ui_hot_pixel_return_row, UI_COMP_MCITEM_MCP2P1L1), "return");
    ui_app_set_text(ui_self_check_title, "Information");
    {
        static const char * const self_items[SELF_ITEM_NUM] = {
            "Visible Light", "Infrared", "Memory Card", "WIFI",
            "Range Finder", "Electronic Compass", "Satellite Positioning"
        };
        for(size_t i = 0; i < SELF_ITEM_NUM; i++) {
            if(ui_self_check_item_rows[i] != NULL) {
                ui_app_set_text(lv_obj_get_child(ui_self_check_item_rows[i], 1), self_items[i]);
            }
            if(ui_self_check_item_labels[i] != NULL) {
                ui_app_set_text(ui_self_check_item_labels[i], "Self-check in progress");
            }
        }
    }
}

static struct {
    lv_obj_t ** label;
    char source[64];
} s_titles[] = {
    { &ui_menu_page1_title, "" },
    { &ui_menu_page2_title, "" },
    { &ui_menu_settings_title, "" },
    { &ui_menu_reticle_title, "" },
    { &ui_menu_distance_title, "" },
    { &ui_menu_calibration_title, "" },
};

/*
 * 页面标题：业务处理函数写的是英文原文，标题沿用语言包词条（如 Date → Date and Time、
 * Setting → Settings），再按当前语言排版。语言包缺失词条时 TranslateUi 原样返回。
 */
void ui_app_set_title(lv_obj_t * title, const char * source)
{
    if(title == NULL || source == NULL || source[0] == '\0') return;
    for(size_t index = 0; index < sizeof(s_titles) / sizeof(s_titles[0]); index++) {
        if(*s_titles[index].label == title) {
            lv_snprintf(s_titles[index].source, sizeof(s_titles[index].source), "%s", source);
            ui_app_apply_label_text(title, LanguageManager_TranslateUi(s_titles[index].source));
            return;
        }
    }
}

static void ui_relocalize_ui(void)
{
    ui_app_relocalize_dialogs();
    ui_app_refresh_info();
    for(size_t index = 0; index < sizeof(s_titles) / sizeof(s_titles[0]); index++) {
        lv_obj_t * title = *s_titles[index].label;
        if(title == NULL || s_titles[index].source[0] == '\0') continue;
        ui_app_apply_label_text(title, LanguageManager_TranslateUi(s_titles[index].source));
    }

    menu_top_relocalize();
    menu_sub_relocalize();
    playback_page_relocalize();
}

void ui_init(void)
{
    LV_EVENT_GET_COMP_CHILD = lv_event_register_id();
    /* IPC 事件 → 产品界面。必须在任何共享 IPC 处理之前注册。 */
    ui_ipc_adapter_init();

    lv_disp_t * dispp = lv_display_get_default();
    lv_theme_t * theme = lv_theme_default_init(
        dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), false, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);
    ui_font_init();
    ui_keypad_config(ui_keymap_get());
    lv_port_indev_init();
    if(keypad_group != NULL) {
        lv_group_set_editing(keypad_group, false);
    }
    popup_stack_init(&g_popup_stack, indev_keypad);
    /* The self-check page is also used as a notification-driven popup after
     * normal startup, so it must exist regardless of the boot argument. */
    ui_self_check_page_screen_init();
    ui_main_page_screen_init();
    ui_app_bind_dialogs();
    for(size_t index = 0; index < sizeof(s_titles) / sizeof(s_titles[0]); index++) {
        lv_obj_t * title = *s_titles[index].label;
        if(title != NULL) ui_app_set_title(title, lv_label_get_text(title));
    }

    /* 多语言：扫描语言包目录（-L/--langpath 优先），载入 -l 指定的语言。
     * 语言包缺失或无效时保持英文原文，不影响启动。 */
    if(LanguageManager_Init(app_args.lang_path) == 0) {
        int lang_index = LanguageManager_FindById(app_args.language_index);
        int lang_count = g_app.ui.language_item.count;

        /* -l 指定越界时回落到第一项，避免后续按 index 取语言名时越界。 */
        if(lang_index < 0 || (lang_count > 0 && lang_index >= lang_count)) {
            lang_index = 0;
        }
        g_app.ui.language_item.index = lang_index;
        (void)LanguageManager_Load(g_app.ui.language_item.index);
    }

    /* 顶层菜单由数据表构建（三页=同一列表的三个窗口）。 */
    menu_top_build();
    /* 子菜单行统一构建（必须在 add_event_of_menu 之前：分划板距离条目要排在
     * reticlerow8 之后，且业务初始化会引用这些行控件）。 */
    menu_sub_build_all();
    /* 语言切换后的重译回调（设置菜单切换语言时由 LanguageManager 触发）。 */
    LanguageManager_SetRelocalize(ui_relocalize_ui);
    LanguageManager_Relocalize();
    /* 弹窗焦点组/描述符（原先写在生成屏幕创建函数里）。 */
    ui_app_link_popups();
    /* 依赖业务数据的控件初值（原先写在生成代码里）。 */
    ui_app_apply_initial_state();
    ui_attitude_scale_init();
    playback_page_init();
    /* 共享菜单层（ui/menu/）取控件、切焦点都经这份端口表，必须先于菜单事件生效。 */
    menu_view_port_register(menu_view_port_default());
    /* 媒体文件响应交给本产品的播放列表桥接层（共享层不再直接依赖它）。 */
    ui_ipc_media_response_register(playback_bridge_media_ops());
    /* 分划板 / 武器配置响应同样属于产品业务，注册给共享派发层。 */
    {
        ROE_SIZE reticle_count = 0U;
        const ui_ipc_reticle_response_fn * reticle_ops = reticle_response_adapter_ops(&reticle_count);
        ui_ipc_reticle_response_register(reticle_ops, reticle_count);
    }
    ui_play_bar_page_screen_init();
    pb_playbar_bind_events();
    ui_temp_page_screen_init();
    timer_init();
    add_event_of_menu();
    ui_initial_actions = lv_obj_create(NULL);
    if(app_args.self_pass_index == 1) {
        lv_disp_load_scr(ui_self_check_page);
    } else {
        lv_disp_load_scr(ui_main_page);
    }
#if defined(_WIN32) || defined(_WIN64)
    lv_obj_set_style_bg_color(lv_layer_bottom(), lv_color_hex(0x323232), LV_PART_MAIN);
#else
    lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, LV_PART_MAIN);
#endif
}

void ui_destroy(void)
{
    timer_deinit();
    LanguageManager_Deinit();
    s_dialog_text_count = 0;
    for(size_t index = 0; index < sizeof(s_info_values) / sizeof(s_info_values[0]); index++) {
        lv_free(s_info_values[index]);
        s_info_values[index] = NULL;
    }
    s_info_wifi = false;
    popup_stack_deinit(&g_popup_stack);

    /* Groups own no widgets, but widgets keep group links. Delete the groups
     * before their generated screen trees disappear. */
    if(g_popup_poweroff.group != NULL) {
        lv_group_delete(g_popup_poweroff.group);
        g_popup_poweroff.group = NULL;
    }
    if(g_popup_self.group != NULL) {
        lv_group_delete(g_popup_self.group);
        g_popup_self.group = NULL;
    }

    reticle_distance_mgr_clear_all();
    lv_port_indev_deinit();

    ui_self_check_page_screen_destroy();
    ui_main_page_screen_destroy();
    playback_page_destroy();
    ui_play_bar_page_screen_destroy();
    ui_temp_page_screen_destroy();
    ui_font_deinit();

    g_popup_poweroff.root = NULL;
    g_popup_poweroff.default_focus = NULL;
    g_popup_self.root = NULL;
    g_popup_self.default_focus = NULL;
}

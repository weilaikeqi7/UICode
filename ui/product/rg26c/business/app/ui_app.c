//
// RG26C 应用级 UI 装配（实现）
//
// 迁入自老工程 rg26cUi/ui/ui.c，改动只有三处：
//   1) 运行参数从共享 AppArgs 转成老接口 thread_args（屏幕代码读 args.*）；
//   2) 字体目录走 app_args.fonts_path（共享 main.c 解析 --fontpath）；
//   3) 不再自己起 IPC 线程，改为把语义分发注册到共享事件处理链。
//

#include "ui_app.h"
#include "ui_ipc_adapter.h"
#include "ui_keymap.h"
#include "ui.h"

#include "ui/core/types.h"
#include "ui_MenuContent.h"
#include "platform/font.h"
#include "lv_port_indev.h"

#include <stdio.h>

/* 老接口全局：屏幕与业务代码都读 args.*。 */
thread_args args;

extern SetMenu setMenu;

static void rg26c_args_from_app_args(void)
{
    args.sendKey = app_args.send_key;
    args.recvKey = app_args.recv_key;
    args.self_pass_index = (uint8_t)app_args.self_pass_index;
    args.language_index = (uint8_t)app_args.language_index;
    args.set_w_res = (uint32_t)app_args.set_w_res;
    args.set_h_res = (uint32_t)app_args.set_h_res;
    args.get_w_res = (uint32_t)lv_display_get_horizontal_resolution(lv_display_get_default());
    args.get_h_res = (uint32_t)lv_display_get_vertical_resolution(lv_display_get_default());
    /* 只有 960x720 这一种画布才走「带外部硬件按键」的接法（左右竖边 +
     * 底部 48px 按键条，内容区让出 48）。其它分辨率一律按默认全屏处理，
     * 不再因为 set != get 就误入带边条分支。 */
    args.res_is_same = (args.set_w_res == UI_FRAMED_CANVAS_W && args.set_h_res == UI_FRAMED_CANVAS_H) ? 0U : 1U;

    if(app_args.fonts_path != NULL) {
        snprintf(args.path, sizeof(args.path), "%s", app_args.fonts_path);
        ui_fonts_set_path(args.path);
    }
}

static void rg26c_locale_init(void)
{
    lv_i18n_init(lv_i18n_language_pack);
    if(args.language_index == 0) {
        lv_i18n_set_locale("zh");
    } else if(args.language_index == 1) {
        lv_i18n_set_locale("en");
    } else if(args.language_index == 2) {
        lv_i18n_set_locale("ru");
    } else if(args.language_index == 3) {
        lv_i18n_set_locale("ar");
    }
}

void ui_init(void)
{
    LV_EVENT_GET_COMP_CHILD = lv_event_register_id();
    rg26c_args_from_app_args();

    lv_display_t * disp = lv_display_get_default();
    lv_theme_t * theme = lv_theme_default_init(disp,
                                               lv_palette_main(LV_PALETTE_BLUE),
                                               lv_palette_main(LV_PALETTE_RED),
                                               false,
                                               LV_FONT_DEFAULT);
    lv_display_set_theme(disp, theme);

    rg26c_locale_init();
    setMenu.language.index = args.language_index;

    ui_fonts_init();
    ui_keypad_config(ui_keymap_get());
    lv_port_indev_init();

    ui_self_screen_init();
    ui_Initial_interface_screen_init();
    ui_Playback_list_screen_init();
    ui_Video_playback_screen_init();

    ui_self_screen_relocalize();
    ui_Initial_interface_screen_relocalize();
    ui_Playback_list_screen_relocalize();
    ui_Video_playback_screen_relocalize();

    if(args.res_is_same != 1U) {
        ui_top_button_init();
    }

    if(args.self_pass_index) {
        lv_screen_load(ui_self_root);
        dialogboxlayle |= 1 << 0;
    } else {
        lv_screen_load(ui_Initial_interface_root);
    }

#if defined(_WIN32) || defined(_WIN64)
    lv_obj_set_style_bg_color(lv_layer_bottom(), lv_color_hex(0x323232), LV_PART_MAIN);
#else
    lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, LV_PART_MAIN);
#endif

    /* 产品事件端口：共享 IPC 层解析完报文后回调到 ui_ipc_adapter.c。
     * 必须在任何报文到达之前注册（main.c 里先 ui_init 再进 runtime）。 */
    ui_ipc_adapter_init();
}

void ui_destroy(void)
{
    ui_Initial_interface_screen_destroy();
    ui_Playback_list_screen_destroy();
    ui_Video_playback_screen_destroy();
    ui_fonts_deinit();
    lv_port_indev_deinit();
}

void ui_relocalize(void)
{
    ui_Initial_interface_screen_relocalize();
    ui_Playback_list_screen_relocalize();
    ui_Video_playback_screen_relocalize();
    ui_self_screen_relocalize();
}

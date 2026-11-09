//
// 应用级 UI 装配（业务层）
//
// 原先 u i_init() / ui_destroy() 以及 popup 描述符的定义都写在生成的
// ui/generated/core/ui.c 与生成的屏幕文件里（属于「业务装配」混进生成代码）。
// 这里统一收拢到业务层，生成目录只保留纯控件创建代码。
//
// 职责：
//   - 整体初始化/销毁顺序（主题、字体、输入、各屏幕、菜单构建、事件注册）
//   - popup 描述符（poweroff / self）的定义与 wiring
//   - 少量依赖业务数据的控件初值
//

#ifndef UI_APP_H
#define UI_APP_H

#include "lvgl.h"
#include "ui/core/popup_stack.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 弹窗描述符：poweroff（顶层面板）与 self（自检页复用为通知弹窗）。 */
extern popup_desc_t g_popup_poweroff;
extern popup_desc_t g_popup_self;

/* 整体 UI 生命周期。等价于原 ui/generated/core/ui.c 里的同名函数。 */
void ui_init(void);
void ui_destroy(void);
void ui_app_set_title(lv_obj_t * title, const char * source);
/* 写文字（排版沿用生成代码给出的值，调用方已按语义选好 TranslateUi / TranslateLiteral）。 */
void ui_app_apply_label_text(lv_obj_t * label, const char * text);
void ui_app_set_text(lv_obj_t * label, const char * source);
void ui_app_refresh_switch(lv_obj_t * row);
void ui_app_bind_switch(lv_obj_t * row);

/*
 * 把已创建的 poweroff/self 弹窗挂上焦点组并写入描述符。
 * 必须在 ui_main_page_screen_init() / ui_self_check_page_screen_init() 之后调用。
 * 原先生成代码把这段写在屏幕创建函数里，现由本模块在 ui_init() 内统一调用。
 */
void ui_app_link_popups(void);

/* IPC 事件的产品入口：由 ui_init() 注册到共享 ipc/product_port。 */
void ui_ipc_adapter_init(void);

/* 把协议内容渲染到产品界面（具体控件由产品决定）。 */
void ui_show_wifi_info_dialog(const char * ssid, const char * password, const char * video_url);
void ui_show_app_version(const char * version);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_APP_H */

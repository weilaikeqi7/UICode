//
// 事件自注册（模块自注册）
//
// 各业务模块在 ui_init() 中构建完自己的控件后，由本模块的 *_bind_events()
// 把事件回调绑到自己的控件上。导航层不再直接引用其它模块的控件。
//
// 约定：
//   - 每个 *_bind_events() 只操作本模块拥有的控件；
//   - 控件为 NULL 时安全跳过，便于裁剪功能；
//   - 与控件创建顺序无关，可重复调用（LVGL 允许同一回调重复绑定，
//     但调用方应保证只绑一次）。
//

#ifndef ZKSL_75_6LC_MENU_EVENT_BIND_H
#define ZKSL_75_6LC_MENU_EVENT_BIND_H

#include "ui/generated/core/ui.h"

/* 数字输入面板：digit1~6（组件内 PANELNUM）+ 确定/取消 */
void number_input_bind_events(void);

/* 日期 / 时间编辑器 */
void datetime_bind_events(void);

/* 通用弹框：恢复出厂、系统信息、格式化 SD、关机、坏点清除、罗盘校准 */
void menu_dialogs_bind_events(void);

/* 坏点修复面板 */
void bad_pixel_bind_events(void);

/* 自检页确认按钮 */
void self_check_bind_events(void);

#endif /* ZKSL_75_6LC_MENU_EVENT_BIND_H */

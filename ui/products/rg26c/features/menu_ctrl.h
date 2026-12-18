/*
 * RG26C 产品层——菜单控制器对外接口。
 * 菜单控制器负责 L1 环形顶层菜单 / L2 子菜单 / L3 坏点面板 / 各类弹窗的
 * 按键导航状态机与 IPC 请求发送；rg_menu_on_* 系列由 ipc/rg_ipc_bridge.c
 * 在收到对应通知/响应时回调，驱动弹窗内容更新（请求-响应对应关系见 .c）。
 */
#ifndef RG26C_FEATURES_MENU_CTRL_H
#define RG26C_FEATURES_MENU_CTRL_H

#include "ui/ipc/codec/decoded_types.h"
#include "ui/ipc/protocol/wire_notifications.h"
#include "ui/ipc/protocol/wire_responses.h"
#include "ui/products/rg26c/features/rg_features.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 一次性挂接全部菜单相关 LVGL 事件回调（视图创建完成后调用） */
void rg_menu_ctrl_bind(rg_app_ctx_t * ctx);

/* 重建 L1 焦点组：被过滤域图标仍显示但不可聚焦（不入组），
 * 焦点落到 target_slot 并刷新环形窗口位置与左侧名称提示框。 */
void bind_top_focus_group(rg_app_ctx_t * ctx, uint8_t target_slot, bool from_image_mode_ret);

void rg_menu_open_top(rg_app_ctx_t * ctx);
/* 关闭全部菜单层级；send_exit_req=true 时向主控发退出菜单请求（恢复硬件按键图标模式） */
void rg_menu_close_all(rg_app_ctx_t * ctx, bool send_exit_req);
/* 响应主控 MAIN_MENU_OPERATE(action=0, option=0) 逐级退出一层菜单/回放；最顶层则关闭并回发 EXIT_MENU_MODE */
void rg_menu_go_back_one_level(rg_app_ctx_t * ctx);
/* 从 L2 返回 L1 并聚焦 domain 对应槽位；domain 决定可见光/红外域是否重新过滤 */
void rg_menu_return_to_top(rg_app_ctx_t * ctx, rg_menu_domain_t domain);

/* 以下回调与 IPC 消息一一对应：
 * calibration_score ← 罗盘校准得分通知（>100 表示仍在采样）
 * wifi_info / version_info ← 查询响应
 * restore_factory_rsp / format_disk_rsp ← 执行结果响应（0=成功）
 * pseudocolor_rsp ← 伪彩切换响应（非 0 回滚到 pseudo_pre_idx）
 * dialog_display ← 主控弹窗通知（2=关机确认 4=测距提示 0+option1=撤销） */
void rg_menu_on_calibration_score(rg_app_ctx_t * ctx, const UiNotificationCompassCalibrationScore * score);
void rg_menu_on_wifi_info(rg_app_ctx_t * ctx, const ui_ipc_wifi_info_t * wifi);
void rg_menu_on_version_info(rg_app_ctx_t * ctx, const char * version);
void rg_menu_on_restore_factory_rsp(rg_app_ctx_t * ctx, uint8_t result);
void rg_menu_on_format_disk_rsp(rg_app_ctx_t * ctx, uint8_t result);
void rg_menu_on_pseudocolor_rsp(rg_app_ctx_t * ctx, uint8_t result);
void rg_menu_on_dialog_display(rg_app_ctx_t * ctx, const UiNotificationDialogBoxDisplay * dlg);
/* 外设能力变化后重建顶层域与图标；若菜单已打开则恢复当前 L1/L2 图标高亮与焦点 */
void rg_menu_on_device_ability(rg_app_ctx_t * ctx);
/* 退出自检屏回到主屏（确认键或定时器超时触发），并清理自检弹窗层位 */
void rg_menu_exit_self_test(rg_app_ctx_t * ctx);
void rg_menu_sync_dialog_focus(rg_app_ctx_t * ctx);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_FEATURES_MENU_CTRL_H */

/*
 * self_test_view.h —— ZK1756 开机外设自检结果屏。
 *
 * 呈现内容：独立透明屏上的居中面板，5 项外设（红外/SD/WiFi/测距/罗盘）
 *           逐行显示名称与自检状态，底部 Confirm 确认行。可见光与卫星定位仅缓存不展示。
 * 交互关系：IPC 自检通知经 ipc/zk_ipc_bridge.c 调 apply_states 刷新；
 *           自检结束且有异常项时 bridge 显示 Confirm 并把 popup 压入
 *           popup_stack，确认按键由 settings_ctrl 的事件回调处理。
 * 生命周期：zk_views_init 创建（self_pass_index==1 时开机即加载本屏）；
 *           zk_views_deinit 删除独立屏与焦点组。
 */
#ifndef ZK1756_SELF_TEST_VIEW_H
#define ZK1756_SELF_TEST_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/zk1756/state/zk_state.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *      screen;
    lv_obj_t *      panel;
    lv_obj_t *      title;
    lv_obj_t *      items_box;
    lv_obj_t *      rows[ZK_SELF_TEST_VISIBLE_ITEMS];
    lv_obj_t *      name_labels[ZK_SELF_TEST_VISIBLE_ITEMS];
    lv_obj_t *      state_labels[ZK_SELF_TEST_VISIBLE_ITEMS];
    lv_obj_t *      confirm_label;
    /* 弹窗描述符：供 popup_stack 压栈/弹栈，焦点组内仅 Confirm 一个对象；
     * popup.root 绑定独立 screen，弹栈后调用方需显式 lv_screen_load(main_screen) 切回主屏 */
    ui_popup_desc_t popup;
} zk_self_test_view_t;

void zk_self_test_view_init(zk_self_test_view_t * v);
void zk_self_test_view_deinit(zk_self_test_view_t * v);
/* 刷新 5 项展示状态文字与颜色（按映射取 7 项中的 5 项）：0 进行中 / 1 正常 / 2 异常（红色），越界兜底 0 */
void zk_self_test_view_apply_states(zk_self_test_view_t * v, const uint8_t states[ZK_SELF_TEST_ITEMS]);
/* 语言切换重译：名称/标题/Confirm 重翻，状态从 st->self_test_items 恢复 */
void zk_self_test_view_relocalize(zk_self_test_view_t * v, const zk_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_SELF_TEST_VIEW_H */

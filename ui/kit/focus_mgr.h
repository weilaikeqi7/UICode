/*
 * focus_mgr —— 键盘焦点组事务重建器（Layer 3 公共 UI 工具包）。
 *
 * 职责：对 ui/base/keypad_indev 提供的全局键盘 lv_group 做一层薄封装，
 * 让产品层用「声明式列表」管理按键焦点，而不直接操作 LVGL group API。
 *
 * 焦点转移规则：
 *   - 组内对象按加入顺序构成环形链表，ui_focus_next/prev 沿环移动
 *     （到末尾自动回绕到首个，由 LVGL group 语义保证）；
 *   - ui_focus_set_list 是「事务式重建」：清空旧列表 -> 逐个加入新列表 ->
 *     聚焦 focus_target，用于视图切换时一次性替换整套可聚焦控件；
 *   - ui_focus_add 幂等去重，同一控件不会入组两次（否则按键循环会重复经过它）。
 *
 * 对外 API：clear / add / set_list / obj / next / prev / get_focused。
 *
 * 产品层用法：各 view 在创建/刷新时调用 ui_focus_set_list(objs, n, 默认焦点)；
 * 按键事件里用 ui_focus_next/prev 移动焦点（如回放列表 UP/DOWN 键）。
 * 注意：模态弹窗期间应改用 popup_stack 切换到弹窗独立 group，避免焦点穿透。
 *
 * 线程约束：LVGL 非线程安全，本模块所有函数只能在 UI 线程调用。
 * 返回 bool 的函数失败仅表示 group 未初始化或对象无效，不抛错。
 */
#ifndef UI_KIT_FOCUS_MGR_H
#define UI_KIT_FOCUS_MGR_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 以下所有接口均须在 ui_keypad_init() 之后调用（否则全局焦点组为 NULL）。 */
void ui_focus_clear(void);                     /* 清空键盘组全部对象（不删除对象本身） */
bool ui_focus_add(lv_obj_t * obj);             /* 幂等入组：已在组内直接返回 true */
/* 事务式重建焦点列表；objs==NULL 或 count==0 等价清空，数组中 NULL 项跳过且不影响返回 true；
 * focus_target 可为 NULL（聚焦组内首个，非 NULL 时须已加入当前焦点组）。objs 由调用方持有。 */
bool ui_focus_set_list(lv_obj_t * const * objs, uint32_t count, lv_obj_t * focus_target);
bool ui_focus_obj(lv_obj_t * obj);             /* 直接聚焦某对象（目标须已加入当前焦点组；LVGL 9 中 lv_group_focus_obj 对不在任何组内的对象会直接静默忽略，不会隐式 add） */
bool ui_focus_next(void);                      /* 环形后移 */
bool ui_focus_prev(void);                      /* 环形前移 */
lv_obj_t * ui_focus_get_focused(void);         /* 当前焦点对象，group 未初始化返回 NULL */

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_FOCUS_MGR_H */

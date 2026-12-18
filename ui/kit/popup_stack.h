/*
 * popup_stack —— 模态弹窗焦点栈（Layer 3 公共 UI 工具包）。
 *
 * 职责：管理多层模态弹窗的「显示/隐藏 + 输入焦点现场保存与恢复」。
 * 每个弹窗自带独立 lv_group；push 时把键盘 indev 切到弹窗组并冻结下层组
 * （按键不再穿透到底层界面），pop 时恢复入栈前的组、焦点对象与编辑态。
 *
 * 入栈/出栈与层级关系：
 *   - layers[0..top-1] 为栈，top 是已入栈层数（0=空），栈顶即当前活动弹窗；
 *   - 每层记录 push 时刻的 prev_group / prev_focused / prev_editing 三元现场，
 *     pop 逐层还原，因此嵌套弹窗（如 关机确认 之上再弹 自检）也能正确回焦；
 *   - remove 支持摘除中间层：把被摘层的 prev_* 现场转交给其上一层，
 *     保证后续 pop 仍恢复到正确的底层焦点；
 *   - 同一 popup 不允许重复入栈；栈深上限 UI_POPUP_STACK_MAX（可编译期覆盖）。
 *
 * 对外 API：init/deinit、depth/top/contains 查询、push/pop/remove/pop_all。
 *
 * 产品层用法：视图结构内嵌 ui_popup_desc_t（root/group/default_focus 由产品
 * 创建并持有），ipc_bridge 收到主控通知（如关机、自检）时 push，用户确认后 pop。
 * 所有权：本模块只 hide/show 弹窗 root，绝不创建/删除 LVGL 对象；
 * desc 与 group 生命周期完全归产品视图层。
 *
 * 线程约束：LVGL 非线程安全，所有函数只能在 UI 线程调用
 * （IPC 线程须先经事件队列转投 UI 线程再操作本栈）。
 */
#ifndef UI_KIT_POPUP_STACK_H
#define UI_KIT_POPUP_STACK_H

#include "lvgl/lvgl.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef UI_POPUP_STACK_MAX
#define UI_POPUP_STACK_MAX 8U
#endif

typedef struct {
    lv_obj_t *   root;          /* 弹窗根对象 */
    lv_group_t * group;         /* 弹窗独立输入组 */
    lv_obj_t *   default_focus; /* 弹出时默认聚焦控件，可为 NULL（非 NULL 时须已在 popup->group 内） */
} ui_popup_desc_t;

typedef struct {
    lv_group_t *      prev_group;   /* push 时刻 indev 绑定的组（可能是底层界面组或下层弹窗组） */
    lv_obj_t *        prev_focused; /* push 时刻该组的焦点对象，pop 时回焦 */
    bool              prev_editing; /* push 时刻该组的编辑态（如数值编辑中），pop 时还原 */
    ui_popup_desc_t * popup;
    bool              froze_prev;   /* 该层是否曾冻结过下层组（push 时 popup->group!=NULL 且切换了组）；pop/remove 时仅冻结过才解冻 */
} ui_popup_layer_t;

typedef struct {
    lv_indev_t *     indev;                      /* 被托管的键盘输入设备（通常为 keypad_indev） */
    ui_popup_layer_t layers[UI_POPUP_STACK_MAX];
    uint16_t         top;                        /* 已入栈层数，layers[top-1] 为栈顶 */
} ui_popup_stack_t;

/* 初始化弹窗栈（内部清零）；重复 init 前须先调用 deinit 或 pop_all 以免遗漏恢复现场。 */
void ui_popup_stack_init(ui_popup_stack_t * stack, lv_indev_t * indev);
void ui_popup_stack_deinit(ui_popup_stack_t * stack);

uint16_t ui_popup_stack_depth(const ui_popup_stack_t * stack);
ui_popup_desc_t * ui_popup_stack_top(const ui_popup_stack_t * stack);
bool ui_popup_stack_contains(const ui_popup_stack_t * stack, const ui_popup_desc_t * popup);

/* 保存现场->显示弹窗->切换 indev 到弹窗组->聚焦默认控件；仅借用 popup 指针（出栈前须保持存活）。 */
bool ui_popup_stack_push(ui_popup_stack_t * stack, ui_popup_desc_t * popup);
bool ui_popup_stack_pop(ui_popup_stack_t * stack);                           /* 隐藏栈顶弹窗并恢复其保存的下层现场 */
/* 摘除任意层（弹窗被外部关闭时用），中间层会拼接现场，但不解冻被摘层自身 group。 */
bool ui_popup_stack_remove(ui_popup_stack_t * stack, const ui_popup_desc_t * popup);
void ui_popup_stack_pop_all(ui_popup_stack_t * stack);                       /* 逐层弹出直至清空（视图销毁/deinit 前调用） */

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_POPUP_STACK_H */

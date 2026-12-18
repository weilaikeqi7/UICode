/*
 * RG26C 产品层——菜单视图（被动渲染层）。
 * 只负责创建/填充 LVGL 对象与样式，不含任何按键逻辑（导航状态机在
 * features/menu_ctrl.c）。所有行/图标均预分配成池（12 顶层图标、8 子菜单行、
 * 6 坏点行），运行期只做显示/隐藏与文本填充，避免动态分配。
 * 菜单内面板挂 main_page（随主屏）；全局关机弹窗与轻提示条挂 lv_layer_top()，
 * 可覆盖回放/自检等任何屏幕。
 */
#ifndef RG26C_VIEWS_MENU_VIEW_H
#define RG26C_VIEWS_MENU_VIEW_H

#include "lvgl/lvgl.h"
#include "ui/kit/popup_stack.h"
#include "ui/products/rg26c/state/rg_state.h"
#include "ui/products/rg26c/views/components.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t * main_page;

    /* 1. 右侧 7 槽位环形主菜单 */
    lv_obj_t * menu_box;
    lv_obj_t * up_btn;
    lv_obj_t * slots_box;
    lv_obj_t * down_btn;
    lv_obj_t * top_icons[RG_MAX_TOP_ICONS];
    bool       top_icon_hot[RG_MAX_TOP_ICONS];
    lv_obj_t * tooltip_box;
    lv_obj_t * tooltip_label;

    /* 2. 二级子菜单容器 (预分配 8 行池) */
    lv_obj_t *  submenu_box;
    lv_obj_t *  submenu_title_box;
    lv_obj_t *  submenu_title_label;
    lv_obj_t *  submenu_rows_box;
    rg_mc_row_t submenu_rows[RG_MAX_SUBMENU_ROWS];

    /* 3. 三级坏点子菜单容器 (预分配 6 行池) */
    lv_obj_t *  badpixel_box;
    rg_mc_row_t badpixel_rows[RG_BADPIXEL_ROWS];

    /* 4. 菜单通用确认/信息弹窗（window_box，对应原工程 ui_window） */
    lv_obj_t * window_box;
    lv_obj_t * window_text;
    lv_obj_t * window_ok;
    lv_obj_t * window_cancel;

    /* 5. 日期时间设置弹窗（date_box，对应原工程 ui_Setdate） */
    lv_obj_t *     date_box;
    rg_date_spin_t date_spins[6]; /* 年/月/日/时/分/秒 */
    lv_obj_t *     date_ok;
    lv_obj_t *     date_cancel;

    /* 6. 全局关机确认弹窗（lv_layer_top() 上的 dialog_box，对应原工程 ui_DialogBox） */
    lv_obj_t * dialog_box;
    lv_obj_t * dialog_text;
    lv_obj_t * dialog_ok;
    lv_obj_t * dialog_cancel;
    ui_popup_desc_t dialog_popup;  /* 关机/测距/关机中 弹窗的 popup 描述符 */

    /* 7. 全局顶部轻提示条（lv_layer_top() 上的 hint_box，对应原工程 ui_Hint） */
    lv_obj_t * hint_box;
    lv_obj_t * hint_icon;
    lv_obj_t * hint_label;
    ui_popup_desc_t hint_popup;    /* 测距提示/关机中提示 的 popup 描述符 */

    /* 8. 菜单内确认/信息弹窗（window_box，对应原工程 ui_window） */
    ui_popup_desc_t window_popup;  /* 校准/恢复出厂/格式化/WiFi/版本 等弹窗的 popup 描述符 */
} rg_menu_view_t;

void rg_menu_view_init(rg_menu_view_t * v, lv_obj_t * main_page, const rg_state_t * st);
/* 仅删除 lv_layer_top() 上的 dialog_box/hint_box，须先于 osd_view 销毁（main_page 子树随 OSD 主屏释放） */
void rg_menu_view_deinit(rg_menu_view_t * v);
void rg_menu_view_relocalize(rg_menu_view_t * v, const rg_state_t * st);

/* 功能域 → 中文标题 / 常态(*-1.png) / 高亮(*-2.png) 图标查表。
 * 中文标题同时是 i18n 源语言键，经 ui_i18n_tr 翻译成当前语言。 */
const char * rg_menu_domain_title_zh(rg_menu_domain_t domain);
/* 功能域 → 稳定 i18n key（直接用于 ui_i18n_text） */
const char * rg_menu_domain_title_key(rg_menu_domain_t domain);
const char * rg_menu_domain_icon_normal(rg_menu_domain_t domain);
const char * rg_menu_domain_icon_focused(rg_menu_domain_t domain);

/* 外设能力变化后按 top_domains 重排图标池（多余槽位隐藏） */
void rg_menu_view_rebuild_top_icons(rg_menu_view_t * v, const rg_state_t * st);
/* 环形窗口重排：当前槽置顶，其后 6 槽顺排，其余隐藏 */
void rg_menu_view_update_ring_positions(rg_menu_view_t * v, const rg_state_t * st);
void rg_menu_view_set_top_icon_hot(rg_menu_view_t * v, const rg_state_t * st, uint8_t slot, bool hot);
/* 查找功能域在 top_domains 中的槽位下标；未命中（或 st 为 NULL）返回 -1 */
int  rg_menu_view_find_domain_slot(const rg_state_t * st, rg_menu_domain_t domain);

/* 按功能域填充 L2 行池（先全部隐藏再逐行配置；若填充当前域且处于 SELECT 态则自动保留青色选中高亮） */
void rg_menu_view_populate_submenu(rg_menu_view_t * v, const rg_state_t * st, rg_menu_domain_t domain);
void rg_menu_view_populate_badpixel(rg_menu_view_t * v, const rg_state_t * st);
void rg_menu_view_sync_date_spins(rg_menu_view_t * v, const ui_datetime_t * dt);

/* 显示菜单通用弹窗：offset_x 为相对 submenu_box 左外缘（LV_ALIGN_OUT_LEFT_MID）的水平偏移 */
void rg_menu_view_show_window(rg_menu_view_t * v,
                              const char * text,
                              bool show_ok,
                              bool show_cancel,
                              int32_t offset_x);
void rg_menu_view_hide_window(rg_menu_view_t * v);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_MENU_VIEW_H */

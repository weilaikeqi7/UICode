#ifndef RG26C_VIEWS_MENU_VIEW_H
#define RG26C_VIEWS_MENU_VIEW_H

#include "lvgl/lvgl.h"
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

    /* 4. 菜单通用确认/信息弹窗 (ui_window) */
    lv_obj_t * window_box;
    lv_obj_t * window_text;
    lv_obj_t * window_ok;
    lv_obj_t * window_cancel;

    /* 5. 日期时间设置弹窗 (ui_Setdate) */
    lv_obj_t *     date_box;
    rg_date_spin_t date_spins[6]; /* 年/月/日/时/分/秒 */
    lv_obj_t *     date_ok;
    lv_obj_t *     date_cancel;

    /* 6. 全局关机确认弹窗 (lv_layer_top() 上的 ui_DialogBox) */
    lv_obj_t * dialog_box;
    lv_obj_t * dialog_text;
    lv_obj_t * dialog_ok;
    lv_obj_t * dialog_cancel;

    /* 7. 全局顶部轻提示条 (lv_layer_top() 上的 ui_Hint) */
    lv_obj_t * hint_box;
    lv_obj_t * hint_icon;
    lv_obj_t * hint_label;
} rg_menu_view_t;

void rg_menu_view_init(rg_menu_view_t * v, lv_obj_t * main_page, const rg_state_t * st);
void rg_menu_view_deinit(rg_menu_view_t * v);
void rg_menu_view_relocalize(rg_menu_view_t * v, const rg_state_t * st);

const char * rg_menu_domain_title_zh(rg_menu_domain_t domain);
const char * rg_menu_domain_icon_normal(rg_menu_domain_t domain);
const char * rg_menu_domain_icon_focused(rg_menu_domain_t domain);

void rg_menu_view_rebuild_top_icons(rg_menu_view_t * v, const rg_state_t * st);
void rg_menu_view_update_ring_positions(rg_menu_view_t * v, const rg_state_t * st);
void rg_menu_view_set_top_icon_hot(rg_menu_view_t * v, const rg_state_t * st, uint8_t slot, bool hot);
int  rg_menu_view_find_domain_slot(const rg_state_t * st, rg_menu_domain_t domain);

void rg_menu_view_populate_submenu(rg_menu_view_t * v, const rg_state_t * st, rg_menu_domain_t domain);
void rg_menu_view_populate_badpixel(rg_menu_view_t * v, const rg_state_t * st);
void rg_menu_view_sync_date_spins(rg_menu_view_t * v, const ui_datetime_t * dt);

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
